#include "debugging.h"

#include <math.h>
#include <stdbool.h>

#include "PCF8563.h"

#include "light.h"
#include "deque.h"

#include "store.h"
#include "testdata.h"
#include "curve.h"
#include "app_cfg.h"
#include "test.h"

typedef struct {
    float force;
    float position;
    int tick;
} TestData;

TensileTestParameter tensile_parameter;
CompressTestParameter compress_parameter;
BendTestParameter bend_parameter;
PeelTestParameter peel_parameter;
CreepTestParameter creep_parameter;

static float deformation_offset;
float realtime_deformation;

static bool
judge_break(Deque datapoints, float drop, float preload)
{
    TestData *td_r;
    int i;
    float front, back;

    front = 0;
    back = 0;

    for (i = 0; i < TESTDATA_ANALYSIS_STORAGE / 2; ++i) {
        RENAME(*nth_of_deque(datapoints, i), td_r);
        front += td_r->force;
    }

    for (i = TESTDATA_ANALYSIS_STORAGE / 2; i < TESTDATA_ANALYSIS_STORAGE;
         ++i) {
        RENAME(*nth_of_deque(datapoints, i), td_r);
        back += td_r->force;
    }

    front /= TESTDATA_ANALYSIS_STORAGE / 2;
    back /= TESTDATA_ANALYSIS_STORAGE - TESTDATA_ANALYSIS_STORAGE / 2;

    if (front < preload) {
        return false;
    }
    front = fabs(front);
    back = fabs(back);

    return (front - back) / front > drop / 100;
}

static void
determine_realtime_deformation(Deque datapoints, float preload)
{
    static bool enable_refresh = false;
    TestData *td_r;

    RENAME(last_value_of_deque(datapoints), td_r);
    if (td_r->tick == 0) {
        enable_refresh = true;
    }
    if (td_r->force < preload && enable_refresh) {
        deformation_offset = td_r->position;
    }
    if (td_r->force >= preload) {
        enable_refresh = false;
    }

    realtime_deformation = td_r->position - deformation_offset;
}

static void
judge_common_stop(
    TestState *ts_r, StopConditionParameter *stop_condition_r, Deque datapoints
)
{
    TestData *td_r;

    RENAME(last_value_of_deque(datapoints), td_r);
    if (stop_condition_r->displacement != 0
        && td_r->position > stop_condition_r->displacement) {
        *ts_r = TEST_STATE_STOPPED_DISPLACEMENT;
    }
    if (stop_condition_r->deformation != 0
        && realtime_deformation > stop_condition_r->deformation) {
        *ts_r = TEST_STATE_STOPPED_DEFORMATION;
    }
    if (stop_condition_r->force != 0
        && td_r->force > stop_condition_r->force) {
        *ts_r = TEST_STATE_STOPPED_FORCE;
    }
}

float
cross_sectional_area(TestReport *rep_r)
{
    float csa = 0; /* cross sectional area */
    switch (rep_r->type) {
    case TensileTest:
        do {
            TensileTestParameter *para_r = &rep_r->parameter.tensile;
            switch (para_r->specimen_type) {
            case TensileSpecimenPlate:
                csa = para_r->size.plate.thickness * para_r->size.plate.width;
                break;
            case TensileSpecimenBar:
                csa = powf(para_r->size.bar.diameter / 2, 2) * M_PI;
                break;
            case TensileSpecimenPipe:
                csa = (powf(para_r->size.pipe.outer_diameter / 2, 2)
                       - powf(para_r->size.pipe.inner_diameter / 2, 2))
                      * M_PI;
                break;
            }
        } while (0);
        break;
    case CompressTest:
        do {
            CompressTestParameter *para_r = &rep_r->parameter.compress;
            switch (para_r->specimen_type) {
            case CompressSpecimenPlate:
                csa = para_r->size.plate.thickness * para_r->size.plate.width;
                break;
            case CompressSpecimenBar:
                csa = powf(para_r->size.bar.diameter / 2, 2) * M_PI;
                break;
            case CompressSpecimenPipe:
                csa = (powf(para_r->size.pipe.outer_diameter / 2, 2)
                       - powf(para_r->size.pipe.inner_diameter / 2, 2))
                      * M_PI;
                break;
            }
        } while (0);
        break;
    default:
    }
    return csa;
}

SENTENCE
analysis_for_tensile_test(TestReport *rep_r, Deque datapoints, TestState *ts_r)
{
    int i;
    TestData *td_r;
    TensileTestParameter *para_r = &rep_r->parameter.tensile;
    TensileTestResult *res_r = &rep_r->result.tensile;

    determine_realtime_deformation(datapoints, para_r->motion.preload);
    res_r->dfm = realtime_deformation;

    do { /* judge state */
        *ts_r = TEST_STATE_RUNNING;

        judge_common_stop(ts_r, &para_r->stop_condition, datapoints);

        if (length_of_deque(datapoints) != TESTDATA_ANALYSIS_STORAGE) {
            return;
        }

        if (judge_break(
                datapoints,
                para_r->stop_condition.force_drop_percentage,
                para_r->motion.preload
            )) {
            *ts_r = TEST_STATE_STOPPED_BREAK;
	    res_r->A = res_r->dfm * 100 /para_r->gauge;
        }
    } while (0);

    do { /* Fm */
        RENAME(*nth_of_deque(datapoints, 0), td_r);
        if (td_r->tick == 0) {
            for (i = 0; i < TESTDATA_ANALYSIS_STORAGE; ++i) {
                RENAME(*nth_of_deque(datapoints, i), td_r);
                if (td_r->force > res_r->Fm) {
                    res_r->Fm = td_r->force;
                }
            }
        } else {
            RENAME(last_value_of_deque(datapoints), td_r);
            if (td_r->force > res_r->Fm) {
                res_r->Fm = td_r->force;
            }
        }
    } while (0);

    do { /* Re */
	static bool found;

	RENAME(*nth_of_deque(datapoints, 0), td_r);
	if (td_r->tick == 0) {
	    found = false;
	}
	if (!found && realtime_deformation > 0) {
	    for (i = 1; i < TESTDATA_ANALYSIS_STORAGE-1; ++i) {
		TestData *td1_r, *td2_r, *td3_r;
		RENAME(*nth_of_deque(datapoints, i-1), td1_r);
		RENAME(*nth_of_deque(datapoints, i), td2_r);
		RENAME(*nth_of_deque(datapoints, i+1), td3_r);
		if (td1_r->force <= td2_r->force && td3_r->force <= td2_r->force) {
		    float csa;

		    csa = cross_sectional_area(rep_r);
		    if (csa != 0) {
			res_r->Re = td2_r->force / csa;
		    }
		    found = true;
		    break;
		}
	    }
	}
    } while (0);

    do { /* Compute Rm */
        float csa;

        csa = cross_sectional_area(rep_r);
        if (csa != 0) {
            res_r->Rm = res_r->Fm / csa;
        }
    } while (0);
}

SENTENCE
analysis_for_compress_test(
    TestReport *rep_r, Deque datapoints, TestState *ts_r
)
{
    int i;
    TestData *td_r;
    CompressTestParameter *para_r = &rep_r->parameter.compress;
    CompressTestResult *res_r = &rep_r->result.compress;

    determine_realtime_deformation(datapoints, para_r->motion.preload);
    res_r->dfm = realtime_deformation;

    do { /* judge state */
        *ts_r = TEST_STATE_RUNNING;

        judge_common_stop(ts_r, &para_r->stop_condition, datapoints);

        if (length_of_deque(datapoints) != TESTDATA_ANALYSIS_STORAGE) {
            return;
        }

        if (judge_break(
                datapoints,
                para_r->stop_condition.force_drop_percentage,
                para_r->motion.preload
            )) {
            *ts_r = TEST_STATE_STOPPED_BREAK;
	    res_r->Epsilon_cB = res_r->dfm * 100 / para_r->gauge;
        }
    } while (0);

    do { /* Fm */
        RENAME(*nth_of_deque(datapoints, 0), td_r);
        if (td_r->tick == 0) {
            for (i = 0; i < TESTDATA_ANALYSIS_STORAGE; ++i) {
                RENAME(*nth_of_deque(datapoints, i), td_r);
                if (td_r->force > res_r->Fm) {
                    res_r->Fm = td_r->force;
                }
            }
        } else {
            RENAME(last_value_of_deque(datapoints), td_r);
            if (td_r->force > res_r->Fm) {
                res_r->Fm = td_r->force;
            }
        }
    } while (0);

    do { /* Sigma_M */
        float csa;

        csa = cross_sectional_area(rep_r);
        if (csa != 0) {
            res_r->Sigma_M = res_r->Fm / csa;
        }
    } while (0);
}

static inline float
flexural_stress(BendTestParameter *para_r, float force)
{
    return 3 * force * para_r->span
           / (2 * para_r->size.plate.width
              * powf(para_r->size.plate.thickness, 2));
}

static inline float
flexural_strain(BendTestParameter *para_r, float dfm)
{
    return 600 * dfm * para_r->size.plate.thickness / powf(para_r->span, 2);
}

SENTENCE
analysis_for_bend_test(TestReport *rep_r, Deque datapoints, TestState *ts_r)
{
    TestData *td_r;
    BendTestParameter *para_r = &rep_r->parameter.bend;
    BendTestResult *res_r = &rep_r->result.bend;

    determine_realtime_deformation(datapoints, para_r->motion.preload);
    res_r->dfl = realtime_deformation;

    do { /* judge state */
        *ts_r = TEST_STATE_RUNNING;

        judge_common_stop(ts_r, &para_r->stop_condition, datapoints);

        if (length_of_deque(datapoints) != TESTDATA_ANALYSIS_STORAGE) {
            return;
        }

        if (judge_break( /* Sigma_fB Epsilon_fB */
                        datapoints,
                        para_r->stop_condition.force_drop_percentage,
                        para_r->motion.preload
            )) {
            *ts_r = TEST_STATE_STOPPED_BREAK;
            if (para_r->specimen_type == BendSpecimenPlate) {
                res_r->Epsilon_fB = flexural_strain(
                    para_r, res_r->dfl
                );
            }
        }
    } while (0);

    do { /* Fm Sigma_fM */
        int i;
        RENAME(*nth_of_deque(datapoints, 0), td_r);
        if (td_r->tick == 0) {
            for (i = 0; i < TESTDATA_ANALYSIS_STORAGE; ++i) {
                RENAME(*nth_of_deque(datapoints, i), td_r);
                if (td_r->force > res_r->Fm) {
                    res_r->Fm = td_r->force;
                }
            }
        } else {
            RENAME(last_value_of_deque(datapoints), td_r);
            if (td_r->force > res_r->Fm) {
                res_r->Fm = td_r->force;
            }
        }
        res_r->Sigma_fM = flexural_stress(para_r, res_r->Fm);
    } while (0);

    do { /* Ef */
	static float f1, f2;
	float sta;

	RENAME(last_value_of_deque(datapoints), td_r);
	sta = flexural_strain(para_r, res_r->dfl);

	if (sta <= 0.05) {
	    f1 = td_r->force;
	}
	if (sta <= 0.25) {
	    f2 = td_r->force;
	}
	if (sta > 0.25 && res_r->Ef == 0) {
	    res_r->Ef = (flexural_stress(para_r, f2) - flexural_stress(para_r, f1)) * 500;
	}
    } while (0);
}

SENTENCE
analysis_for_peel_test(TestReport *rep_r, Deque datapoints, TestState *ts_r)
{
    TestData *td_r;
    PeelTestParameter *para_r = &rep_r->parameter.peel;
    PeelTestResult *res_r = &rep_r->result.peel;

    determine_realtime_deformation(datapoints, para_r->motion.preload);

    do {
        static bool start_recording;

        RENAME(last_value_of_deque(datapoints), td_r);

        if (td_r->tick == 0) {
            start_recording = false;
        }

        if (realtime_deformation >= para_r->start
            && realtime_deformation <= para_r->end) {
	    *ts_r  =TEST_STATE_ANALYZING;
            if (td_r->force > res_r->Fmax || !start_recording) {
                res_r->Fmax = td_r->force;
            }
            if (td_r->force < res_r->Fmin || !start_recording) {
                res_r->Fmin = td_r->force;
            }

            static int counted;
            if (!start_recording) {
                res_r->Favg = td_r->force;
                counted = 1;
            } else {
                res_r->Favg = res_r->Favg * ((float)counted / (counted + 1))
                              + td_r->force / (counted + 1);
                ++counted;
            }

            start_recording = true;
        }
    } while (0);

    do { /* judge state */
        judge_common_stop(ts_r, &para_r->stop_condition, datapoints);

        if (length_of_deque(datapoints) != TESTDATA_ANALYSIS_STORAGE) {
            return;
        }
        if (judge_break(
                datapoints,
                para_r->stop_condition.force_drop_percentage,
                para_r->motion.preload
            )) {
            *ts_r = TEST_STATE_STOPPED_BREAK;
        }
    } while (0);

    do { /* Rp */
	if (para_r->width != 0) {
	    res_r->Rp = res_r->Favg / para_r->width;
	}
    } while (0);
}

SENTENCE
analysis_for_creep_test(TestReport *rep_r, Deque datapoints, TestState *ts_r)
{
    int i;
    TestData *td_r;
    CreepTestParameter *para_r = &rep_r->parameter.creep;
    CreepTestResult *res_r = &rep_r->result.creep;

    determine_realtime_deformation(datapoints, para_r->motion.preload);

    do { /* judge state */
        *ts_r = TEST_STATE_RUNNING;

        RENAME(last_value_of_deque(datapoints), td_r);
        if (para_r->stop_time != 0 && res_r->seconds >= para_r->stop_time) {
            *ts_r = TEST_STATE_STOPPED_TIME;
        }
        if (length_of_deque(datapoints) != TESTDATA_ANALYSIS_STORAGE) {
            return;
        }
        if (judge_break(
                datapoints,
                para_r->force_drop_percentage,
                para_r->motion.preload
            )) {
            *ts_r = TEST_STATE_STOPPED_BREAK;
        }
    } while (0);

    do { /* abtain l and seconds */
        static bool is_holding;
        static float dfm_start;
        static int tick_start;

	if (*ts_r != TEST_STATE_RUNNING) {
	    break;
	}

        RENAME(*nth_of_deque(datapoints, 0), td_r);
        if (td_r->tick == 0) {
            dfm_start = 0;
            is_holding = false;
        }

        if (is_holding) {
            RENAME(last_value_of_deque(datapoints), td_r);
            res_r->l = realtime_deformation - dfm_start;
            res_r->seconds =
                (float)(td_r->tick - tick_start) / OS_CFG_TICK_RATE_HZ;
	    *ts_r = TEST_STATE_HOLDING;
            break;
        }

        if (!is_holding) {
            int i;
            float avg;
            float variance;

            avg = 0;
            for (i = 0; i < TESTDATA_ANALYSIS_STORAGE; ++i) {
                RENAME(*nth_of_deque(datapoints, i), td_r);
                avg += td_r->force;
            }
            avg /= TESTDATA_ANALYSIS_STORAGE;

            if (fabs(avg - rep_r->parameter.creep.motion.degree.load)
                    / rep_r->parameter.creep.motion.degree.load
                > 0.01) {
                break;
            }

            variance = 0;
            for (i = 0; i < TESTDATA_ANALYSIS_STORAGE; ++i) {
                RENAME(*nth_of_deque(datapoints, i), td_r);
                variance += (td_r->force / avg - 1) * (td_r->force / avg - 1);
            }
            if (variance < 0.01) {
                is_holding = true;
                RENAME(*nth_of_deque(datapoints, 0), td_r);
                dfm_start = realtime_deformation;
                tick_start = td_r->tick;
            }
        }
    } while (0);

    do { /* Compute Fm */
        RENAME(*nth_of_deque(datapoints, 0), td_r);
        if (td_r->tick == 0) {
            for (i = 0; i < TESTDATA_ANALYSIS_STORAGE; ++i) {
                RENAME(*nth_of_deque(datapoints, i), td_r);
                if (td_r->force > res_r->Fm) {
                    res_r->Fm = td_r->force;
                }
            }
        } else {
            RENAME(last_value_of_deque(datapoints), td_r);
            if (td_r->force > res_r->Fm) {
                res_r->Fm = td_r->force;
            }
        }
    } while (0);
}

DimensionParameter *
dimen_parameter_of(TestReport *rep_r)
{
    DimensionParameter *para_r = NULL;
    switch (rep_r->type) {
    case TensileTest:
        para_r = &rep_r->parameter.tensile.dimen;
        break;
    case CompressTest:
        para_r = &rep_r->parameter.compress.dimen;
        break;
    case BendTest:
        para_r = &rep_r->parameter.bend.dimen;
        break;
    case PeelTest:
        para_r = &rep_r->parameter.peel.dimen;
        break;
    case CreepTest:
        para_r = &rep_r->parameter.creep.dimen;
        break;
    default:
    }
    return para_r;
}

ForceUnit
force_unit_of(TestReport *rep_r)
{
    return dimen_parameter_of(rep_r)->force_unit;
}

SizeUnit
size_unit_of(TestReport *rep_r)
{
    return dimen_parameter_of(rep_r)->size_unit;
}

void
init_tensile_test_parameter()
{
    tensile_parameter.dimen.take_negative = false;
    tensile_parameter.dimen.force_unit = N;
    tensile_parameter.dimen.size_unit = mm;
    tensile_parameter.motion.direction = 0;
    tensile_parameter.motion.preload = 0.5;
    tensile_parameter.motion.mode = ConstVelocity;
    tensile_parameter.motion.degree.speed = 2;
    tensile_parameter.motion.reposition = true;
    tensile_parameter.stop_condition.displacement = 0;
    tensile_parameter.stop_condition.deformation = 0;
    tensile_parameter.stop_condition.force = 0;
    tensile_parameter.stop_condition.force_drop_percentage = 50;
    tensile_parameter.specimen_type = TensileSpecimenPlate;
    tensile_parameter.size.plate.thickness = 3;
    tensile_parameter.size.plate.width = 10;
    tensile_parameter.gauge = 50;
    tensile_parameter.material = MaterialPlastic;
    store_single(OF_TensileTestParam);
}

void
init_compress_test_parameter()
{
    compress_parameter.dimen.take_negative = true;
    compress_parameter.dimen.force_unit = N;
    compress_parameter.dimen.size_unit = mm;
    compress_parameter.motion.direction = 1;
    compress_parameter.motion.preload = 0.5;
    compress_parameter.motion.mode = ConstVelocity;
    compress_parameter.motion.degree.speed = 2;
    compress_parameter.motion.reposition = true;
    compress_parameter.stop_condition.displacement = 0;
    compress_parameter.stop_condition.deformation = 0;
    compress_parameter.stop_condition.force = 0;
    compress_parameter.stop_condition.force_drop_percentage = 50;
    compress_parameter.specimen_type = CompressSpecimenBar;
    compress_parameter.size.bar.diameter = 10;
    compress_parameter.gauge = 10;
    compress_parameter.material = MaterialPlastic;
    store_single(OF_CompressTestParam);
}

void
init_bend_test_parameter()
{
    bend_parameter.dimen.take_negative = true;
    bend_parameter.dimen.force_unit = N;
    bend_parameter.dimen.size_unit = mm;
    bend_parameter.motion.direction = 1;
    bend_parameter.motion.preload = 0.5;
    bend_parameter.motion.mode = ConstVelocity;
    bend_parameter.motion.degree.speed = 2;
    bend_parameter.motion.reposition = true;
    bend_parameter.stop_condition.displacement = 0;
    bend_parameter.stop_condition.deformation = 0;
    bend_parameter.stop_condition.force = 0;
    bend_parameter.stop_condition.force_drop_percentage = 50;
    bend_parameter.specimen_type = BendSpecimenPlate;
    bend_parameter.size.plate.thickness = 4;
    bend_parameter.size.plate.width = 10;
    bend_parameter.span = 64;
    bend_parameter.material = MaterialPlastic;
    store_single(OF_BendTestParam);
}

void
init_peel_test_parameter()
{
    peel_parameter.dimen.take_negative = false;
    peel_parameter.dimen.force_unit = N;
    peel_parameter.dimen.size_unit = mm;
    peel_parameter.motion.direction = 0;
    peel_parameter.motion.preload = 0.5;
    peel_parameter.motion.mode = ConstVelocity;
    peel_parameter.motion.degree.speed = 50;
    peel_parameter.motion.reposition = true;
    peel_parameter.stop_condition.displacement = 0;
    peel_parameter.stop_condition.deformation = 0;
    peel_parameter.stop_condition.force = 0;
    peel_parameter.stop_condition.force_drop_percentage = 50;
    peel_parameter.width = 25;
    peel_parameter.length = 150;
    peel_parameter.start = 30;
    peel_parameter.end = 120;
    store_single(OF_PeelTestParam);
}

void
init_creep_test_parameter()
{
    creep_parameter.dimen.take_negative = false;
    creep_parameter.dimen.force_unit = N;
    creep_parameter.dimen.size_unit = mm;
    creep_parameter.motion.direction = 0;
    creep_parameter.motion.preload = 0.5;
    creep_parameter.motion.mode = ConstForce;
    creep_parameter.motion.degree.load = 2;
    creep_parameter.motion.reposition = true;
    creep_parameter.stop_time = 120;
    creep_parameter.force_drop_percentage = 50;
    creep_parameter.material = MaterialPlastic;
    store_single(OF_CreepTestParam);
}

void
init_test_report()
{
}

void
init_test()
{
    load_single(OF_TensileTestParam);
    load_single(OF_CompressTestParam);
    load_single(OF_BendTestParam);
    load_single(OF_PeelTestParam);
    load_single(OF_CreepTestParam);
    creep_parameter.motion.mode = ConstForce;
}

void
new_test_report(TestType tt, TestReport *rep_r)
{
    ZEROFY_SINGLE(rep_r);

    rep_r->type = tt;
    readRTC(&rep_r->time);

    switch (tt) {
    case TensileTest:
        COPY(&tensile_parameter, &rep_r->parameter);
        rep_r->result.tensile.Fm = 0;
        rep_r->result.tensile.Rm = 0;
        rep_r->result.tensile.dfm = 0;
        rep_r->result.tensile.A = 0;
        break;
    case CompressTest:
        COPY(&compress_parameter, &rep_r->parameter);
        rep_r->result.compress.Fm = 0;
        rep_r->result.compress.Sigma_M = 0;
        rep_r->result.compress.dfm = 0;
        rep_r->result.compress.Epsilon_cB = 0;
        break;
    case BendTest:
        COPY(&bend_parameter, &rep_r->parameter);
        rep_r->result.bend.Fm = 0;
        rep_r->result.bend.Sigma_fM = 0;
        rep_r->result.bend.dfl = 0;
        rep_r->result.bend.Epsilon_fB = 0;
        break;
    case PeelTest:
        COPY(&peel_parameter, &rep_r->parameter);
        rep_r->result.peel.Favg = 0;
        rep_r->result.peel.Fmax = 0;
        rep_r->result.peel.Fmin = 0;
        break;
    case CreepTest:
        COPY(&creep_parameter, &rep_r->parameter);
        rep_r->result.creep.seconds = 0;
        rep_r->result.creep.l = 0;
        rep_r->result.creep.Fm = 0;
        break;
    default:
        break;
    }
}

char *
test_type_name(TestType tt, Language l)
{
    static Word mapping[NUMBER_OF_TEST_TYPE] = {
        [TensileTest] = WORD_TENSILE_TEST,
        [CompressTest] = WORD_COMPRESS_TEST,
        [BendTest] = WORD_BEND_TEST,
        [PeelTest] = WORD_PEEL_TEST,
        [CreepTest] = WORD_CREEP_TEST,
    };
    return get_text(l, mapping[tt]);
}

TestState
process_new_point(TestReport *rep_r, float force, float pos, OS_TICK tick)
{
    static Deque datapoints = NULL;
    TestData td = {force, pos, tick}, *td_r;

    if (tick == 0) {
        if (datapoints == NULL) {
            datapoints = new_deque();
        } else {
            while (!is_empty_deque(datapoints)) {
                RENAME(pop_front(datapoints), td_r);
                FREE(td_r);
            }
        }
    }

    if (length_of_deque(datapoints) == TESTDATA_ANALYSIS_STORAGE) {
        RENAME(pop_front(datapoints), td_r);
        FREE(td_r);
    }

    MOVE(&td, td_r);
    push_back(datapoints, td_r);

    TestState ts = TEST_STATE_RUNNING;
    switch (rep_r->type) {
    case TensileTest:
        analysis_for_tensile_test(rep_r, datapoints, &ts);
        break;
    case CompressTest:
        analysis_for_compress_test(rep_r, datapoints, &ts);
        break;
    case BendTest:
        analysis_for_bend_test(rep_r, datapoints, &ts);
        break;
    case PeelTest:
        analysis_for_peel_test(rep_r, datapoints, &ts);
        break;
    case CreepTest:
        analysis_for_creep_test(rep_r, datapoints, &ts);
        break;
    default:
        break;
    }
    return ts;
}
