#include "debugging.h"

#include <stdio.h>
#include <math.h>
#include <sys/param.h>

#include <os.h>

#include "light.h"

#include "app_cfg.h"
#include "gettext.h"
#include "screen.h"
#include "machine.h"
#include "testdata.h"
#include "curve.h"
#include "test.h"
#include "show_dimen.h"
#include "store.h"
#include "widget.h"
#include "fs_report.h"
#include "summary.h"
#include "tasks.h"
#include "ui.h"
#include "UartPrinter.h"
#include "UartPrintTest.h"
#include "PCF8563.h"

static char widget_buffer[50];

static struct {
    PageID previous_page;
    PageID current_page;
    Language language;
    DateTime time;
    bool is_consistent[PAGE_TOTAL_NUMBER];
    struct {
        TestType chosen_test_type;
        enum {
            TEST_PAGE_TESTING,
            TEST_PAGE_READY,
            TEST_PAGE_STOP,
            TEST_PAGE_MANUAL,
            TEST_PAGE_EMERGENCY,
            TEST_PAGE_STORAGE_FULL,
        } state;
        Word stop_reason;
        Word test_state;
        bool manual_stopping;
        uint8_t last_report_index;
        TestReport test_report;
        OS_TICK test_passed_tick;
        float force_zero_offset;
        float position_zero_offset;
        CurveType current_curve_type;
        float start_position;
        bool cleaning_storage;
        int current_speed_index;
    } test_page_state;
    struct {
        uint8_t current_report_index;
        bool checking_summary;
    } query_page_state;
    struct {
        uint32_t password;
    } calibration_password_page_state;
    struct {
        int current_speed_index;
    } calibration_page_state;
    struct {
        uint32_t password;
        bool USB_test;
    } admin_password_page_state;

} ui_state;

static MotionParameter *
current_motion_parameter()
{
    MotionParameter *para_r;
    switch (ui_state.test_page_state.chosen_test_type) {
    case TensileTest:
        para_r = &tensile_parameter.motion;
        break;
    case CompressTest:
        para_r = &compress_parameter.motion;
        break;
    case BendTest:
        para_r = &bend_parameter.motion;
        break;
    case PeelTest:
        para_r = &peel_parameter.motion;
        break;
    case CreepTest:
        para_r = &creep_parameter.motion;
        break;
    default:
        para_r = NULL;
        break;
    }
    return para_r;
}

static DimensionParameter *
current_dimen_parameter()
{
    DimensionParameter *para_r;
    switch (ui_state.test_page_state.chosen_test_type) {
    case TensileTest:
        para_r = &tensile_parameter.dimen;
        break;
    case CompressTest:
        para_r = &compress_parameter.dimen;
        break;
    case BendTest:
        para_r = &bend_parameter.dimen;
        break;
    case PeelTest:
        para_r = &peel_parameter.dimen;
        break;
    case CreepTest:
        para_r = &creep_parameter.dimen;
        break;
    default:
        para_r = NULL;
        break;
    }
    return para_r;
}

static ForceUnit
current_force_unit()
{
    DimensionParameter *para_r;
    para_r = current_dimen_parameter();
    if (para_r == NULL) {
        return N;
    }
    return para_r->force_unit;
}

static SizeUnit
current_size_unit()
{
    DimensionParameter *para_r;
    para_r = current_dimen_parameter();
    if (para_r == NULL) {
        return mm;
    }
    return para_r->size_unit;
}

static SpecimenMaterial
current_material()
{
    SpecimenMaterial m;
    switch (ui_state.test_page_state.chosen_test_type) {
    case TensileTest:
        m = tensile_parameter.material;
        break;
    case CompressTest:
        m = compress_parameter.material;
        break;
    case BendTest:
        m = bend_parameter.material;
        break;
    case CreepTest:
        m = creep_parameter.material;
        break;
    default:
        m = MaterialRubber;
        break;
    }
    return m;
}

static inline float
real_force()
{
    return to_force(machine_state.force);
}

static inline float
real_position()
{
    return to_position(real_force(), machine_state.pulses);
}

static inline float
displayed_force()
{
    DimensionParameter *para_r = current_dimen_parameter();
    if (para_r == NULL) {
        return 0;
    }
    return (para_r->take_negative ? -1.0 : 1.0)
           * (real_force() - ui_state.test_page_state.force_zero_offset);
}

static inline float
displayed_position()
{
    MotionParameter *para_r = current_motion_parameter();
    if (para_r == NULL) {
        return 0;
    }
    return (para_r->direction == 0 ? -1.0 : 1.0)
           * (real_position() - ui_state.test_page_state.position_zero_offset);
}

static inline int
current_decimal_place_number__force()
{
    return decimal_place_number__force_unit(current_force_unit());
}

static inline int
current_decimal_place_number__size()
{
    return decimal_place_number__size_unit(current_size_unit());
}

#define PRESET_SPEED_NUMBER 10
static float preset_speeds[PRESET_SPEED_NUMBER] = {
    1.0, 2.0, 5.0, 10.0, 20.0, 50.0, 100.0, 200.0, 500.0, 500.0  /* mm/min */
};

static inline float
get_preset_speed(int i)
{
    return preset_speeds[abs(i) - 1];
}

static void
set_preset_speed(int i)
{
    OS_ERR err;

    if (i != 0) {
        control_command.command = CONTROL_COMMAND_RUN;
        control_command.mode = CONSTANT_RATE;
        control_command.direction =
            SIGN(i) < 0 ? DIRECTION_DOWN : DIRECTION_UP;
        control_command.degree.rate = to_pulses(get_preset_speed(i) / 60);
        ui_state.test_page_state.state = TEST_PAGE_MANUAL;
    } else {
        control_command.command = CONTROL_COMMAND_STOP;
        ui_state.test_page_state.state = TEST_PAGE_READY;
    }
    switch (ui_state.current_page) {
    case PAGE_TEST:
        update_label(LABEL_TEST_TEST_STATUS);
        update_label(LABEL_TEST_AUXILIARY_INFO);
        break;
    case PAGE_CALIBRATION:
        update_label(LABEL_CALIBRATION_SPEED);
        break;
    default:
    }

    OSTaskSemPost(app_task_tcb_of(TASK_CONTROL_ID), OS_OPT_POST_NONE, &err);
}

static inline int
test_page_speed_index(int i)
{
    int s = SIGN(i);
    i *= s;
    return s * (3 * i - 2);
}

static inline bool
safe_to_switch_out_test_page()
{
    return (ui_state.test_page_state.state == TEST_PAGE_READY
            || ui_state.test_page_state.state == TEST_PAGE_STORAGE_FULL)
           && ui_state.test_page_state.current_speed_index == 0;
}

static inline void
switch_to(PageID page)
{
    ui_state.previous_page = ui_state.current_page;
    ui_state.current_page = page;
    switch (page) {
    case PAGE_TEST:
        ui_state.test_page_state.last_report_index =
            current_report(ui_state.test_page_state.chosen_test_type);
        break;
    case PAGE_QUERY:
        ui_state.query_page_state.checking_summary = true;
        ui_state.query_page_state.current_report_index =
            current_report(ui_state.test_page_state.chosen_test_type);
        break;
    case PAGE_TENSILE_TEST_PARAMETERS:
        if (tensile_parameter.specimen_type == TensileSpecimenPlate
            || tensile_parameter.specimen_type == TensileSpecimenPipe) {
            show_input(INPUT_TENSILE_TEST_PARAMETERS_FIELD1);
        } else {
            hide_input(INPUT_TENSILE_TEST_PARAMETERS_FIELD1);
        }
        break;
    case PAGE_COMPRESS_TEST_PARAMETERS:
        if (compress_parameter.specimen_type == CompressSpecimenPlate
            || compress_parameter.specimen_type == CompressSpecimenPipe) {
            show_input(INPUT_COMPRESS_TEST_PARAMETERS_FIELD1);
        } else {
            hide_input(INPUT_COMPRESS_TEST_PARAMETERS_FIELD1);
        }
        break;
    case PAGE_BEND_TEST_PARAMETERS:
        if (bend_parameter.specimen_type == BendSpecimenPlate) {
            show_input(INPUT_BEND_TEST_PARAMETERS_FIELD1);
        } else {
            hide_input(INPUT_BEND_TEST_PARAMETERS_FIELD1);
        }
        break;
    default:
        break;
    }
    ui_state.is_consistent[page] = false;
}

static void
handle_machine_exceptions()
{
    switch (machine_state.limiter) {
    case LIMITER_NOT_TRIGGERED:
        break;
    case LIMITER_UPPER_TRIGGERED:
        ui_state.test_page_state.state = TEST_PAGE_EMERGENCY;
        ui_state.test_page_state.stop_reason = WORD_UPPER_LIMITER;
        break;
    case LIMITER_LOWER_TRIGGERED:
        ui_state.test_page_state.state = TEST_PAGE_EMERGENCY;
        ui_state.test_page_state.stop_reason = WORD_LOWER_LIMITER;
        break;
    }
    if (fabs(real_force()) > force_sensor.range * ALLOWED_OVERLOAD) {
        ui_state.test_page_state.state = TEST_PAGE_EMERGENCY;
        ui_state.test_page_state.stop_reason = WORD_OVERLOAD;
        ++machine_param.overload_times;
        store_single(OF_MachineParam);
    }
}

static void
go_back()
{
    OS_ERR err;

    control_command.command = CONTROL_COMMAND_RUN;
    control_command.mode = CONSTANT_RATE;
    control_command.direction = !control_command.direction;
    if (control_command.direction == DIRECTION_UP) {
        control_command.degree.rate = to_pulses(200.0 / 60);
    } else {
        switch (current_material()) {
        case MaterialPlastic:
            control_command.degree.rate = to_pulses(50.0 / 60);
            break;
        case MaterialRubber:
            control_command.degree.rate = to_pulses(200.0 / 60);
            break;
        case MaterialMetal:
            control_command.degree.rate = to_pulses(20.0 / 60);
            break;
        }
    }
    OSTaskSemPost(app_task_tcb_of(TASK_CONTROL_ID), OS_OPT_POST_NONE, &err);
}

static void
stop_machine()
{
    OS_ERR err;

    ui_state.test_page_state.current_speed_index = 0;
    control_command.command = CONTROL_COMMAND_STOP;
    OSTaskSemPost(app_task_tcb_of(TASK_CONTROL_ID), OS_OPT_POST_NONE, &err);
}

static void
stop_test()
{
    ui_state.test_page_state.last_report_index =
        new_report(&ui_state.test_page_state.test_report);
    ui_state.test_page_state.test_report.type = NUMBER_OF_TEST_TYPE;
    update_label(LABEL_TEST_SPECIMEN_NUMBER);
    update_label(LABEL_TEST_AUXILIARY_INFO);
    update_table(TABLE_TEST_TEST_INFO);
    stop_machine();
}

SENTENCE
analyze_new_data(OS_TICK tick)
{
    static OS_TICK start_tick;
    TestState ts;

    if (passed_time() == 0) {
        start_tick = tick;
        realtime_deformation = 0;
        new_data_point(
            displayed_force(), realtime_deformation
        ); /* test data at 0s */
        ui_state.test_page_state.start_position = displayed_position();
    }

    ui_state.test_page_state.test_passed_tick = tick - start_tick;

    ts = process_new_point(
        &ui_state.test_page_state.test_report,
        displayed_force(),
        displayed_position(),
        ui_state.test_page_state.test_passed_tick
    );

    switch (ts) {
    case TEST_STATE_RUNNING:
        if (ui_state.test_page_state.test_state != WORD_NUMBER) {
            ui_state.test_page_state.test_state = WORD_NUMBER;
            update_label(LABEL_TEST_AUXILIARY_INFO);
        }
        break;
    case TEST_STATE_HOLDING:
        if (ui_state.test_page_state.test_state != WORD_HOLDING) {
            ui_state.test_page_state.test_state = WORD_HOLDING;
            update_label(LABEL_TEST_AUXILIARY_INFO);
        }
        break;
    case TEST_STATE_ANALYZING:
        if (ui_state.test_page_state.test_state != WORD_ANALYZING) {
            ui_state.test_page_state.test_state = WORD_ANALYZING;
            update_label(LABEL_TEST_AUXILIARY_INFO);
        }
        break;
    case TEST_STATE_STOPPED_BREAK:
        ui_state.test_page_state.state = TEST_PAGE_STOP;
        ui_state.test_page_state.stop_reason = WORD_SPECIMEN_BREAK;
        break;
    case TEST_STATE_STOPPED_FORCE:
        ui_state.test_page_state.state = TEST_PAGE_STOP;
        ui_state.test_page_state.stop_reason = WORD_REACHED_FORCE;
        break;
    case TEST_STATE_STOPPED_DEFORMATION:
        ui_state.test_page_state.state = TEST_PAGE_STOP;
        ui_state.test_page_state.stop_reason = WORD_REACHED_DEFORMATION;
        break;
    case TEST_STATE_STOPPED_DISPLACEMENT:
        ui_state.test_page_state.state = TEST_PAGE_STOP;
        ui_state.test_page_state.stop_reason = WORD_REACHED_DISPLACEMENT;
        break;
    case TEST_STATE_STOPPED_TIME:
        ui_state.test_page_state.state = TEST_PAGE_STOP;
        ui_state.test_page_state.stop_reason = WORD_REACHED_TIME;
        break;
    }
}

void
init_ui()
{
    init_machine();
    init_test();
    load_fs();
    init_test_data();
    init_curve();
    initPrinter();

#ifndef NDEBUG
    /* init_fs(); */
    /* init_force_sensor(); */
    /* init_tensile_test_parameter(); */
    /* init_compress_test_parameter(); */
    /* init_bend_test_parameter(); */
    /* init_peel_test_parameter(); */
    /* init_creep_test_parameter(); */
#endif

    ui_state.current_page = PAGE_TEST_CHOOSING;
    ui_state.language = machine_param.language;
    ZEROFY(ui_state.is_consistent, PAGE_TOTAL_NUMBER);

    ui_state.test_page_state.current_speed_index = 0;
    ui_state.test_page_state.state = TEST_PAGE_READY;
    ui_state.test_page_state.manual_stopping = false;
    ui_state.test_page_state.last_report_index = 0;
    ui_state.test_page_state.test_report.type = NUMBER_OF_TEST_TYPE;
    ui_state.test_page_state.test_passed_tick = 0;
    ui_state.test_page_state.force_zero_offset = 0;
    ui_state.test_page_state.position_zero_offset = 0;

    switch_to(PAGE_TEST_CHOOSING);
}

void
update_view()
{
    OS_ERR err;
    OS_TICK tick;
    static OS_TICK last_tick_curve_updated = 0;

    tick = OSTimeGet(&err);

    if (!ui_state.is_consistent[ui_state.current_page]) {
        update_page(ui_state.current_page);
        switch_page(ui_state.current_page, ui_state.language);
        ui_state.is_consistent[ui_state.current_page] = true;
    }

    MotionParameter *para_r = current_motion_parameter();

    switch (ui_state.current_page) {
    case PAGE_TEST:
        update_table(TABLE_TEST_REALTIME_INFOMATION);

        switch (ui_state.test_page_state.state) {
        case TEST_PAGE_TESTING:
            if ((tick - last_tick_curve_updated) / OS_CFG_TICK_RATE_HZ > 0) {
                new_data_point(
                    force_to(displayed_force(), current_force_unit()),
                    size_to(realtime_deformation, current_size_unit())
                );
                show_curve(ui_state.test_page_state.current_curve_type);
                last_tick_curve_updated = tick;
            }
            do {
                handle_machine_exceptions();
                if (ui_state.test_page_state.state == TEST_PAGE_TESTING) {
                    analyze_new_data(tick);
                }
                if (ui_state.test_page_state.manual_stopping) {
                    ui_state.test_page_state.state = TEST_PAGE_STOP;
                    ui_state.test_page_state.stop_reason =
                        WORD_MANUALLY_STOPPED;
                    ui_state.test_page_state.manual_stopping = false;
                }
                if (ui_state.test_page_state.state != TEST_PAGE_TESTING) {
                    update_label(LABEL_TEST_TEST_STATUS);
                    stop_test();
                }
            } while (0);
            break;
        case TEST_PAGE_READY:
            last_tick_curve_updated = tick;
            if (fs_full()) {
                ui_state.test_page_state.state = TEST_PAGE_STORAGE_FULL;
                update_label(LABEL_TEST_TEST_STATUS);
            }
            break;
        case TEST_PAGE_STOP:
            if (para_r->reposition) {
                static int last_position_sign;
                float relative_position =
                    displayed_position()
                    - ui_state.test_page_state.start_position;

                if (control_command.command == CONTROL_COMMAND_STOP) {
                    last_position_sign = SIGN(relative_position);
                }

                if (relative_position * last_position_sign > 0) {
                    if (control_command.command == CONTROL_COMMAND_STOP) {
                        go_back();
                    }
                    last_position_sign = SIGN(relative_position);
                    break;
                }
            }
            stop_machine();

            ui_state.test_page_state.state = TEST_PAGE_READY;
            break;
        case TEST_PAGE_EMERGENCY:
            if (ui_state.test_page_state.stop_reason == WORD_OVERLOAD
                && fabs(real_force())
                       > force_sensor.range * ALLOWED_OVERLOAD) {
                if (control_command.command == CONTROL_COMMAND_STOP) {
                    go_back();
                }
                break;
            }
            if (ui_state.test_page_state.stop_reason == WORD_UPPER_LIMITER
                && machine_state.limiter == LIMITER_UPPER_TRIGGERED) {
                if (control_command.command == CONTROL_COMMAND_STOP) {
                    go_back();
                }
                break;
            }
            if (ui_state.test_page_state.stop_reason == WORD_LOWER_LIMITER
                && machine_state.limiter == LIMITER_LOWER_TRIGGERED) {
                if (control_command.command == CONTROL_COMMAND_STOP) {
                    go_back();
                }
                break;
            }
            stop_machine();

            ui_state.test_page_state.state = TEST_PAGE_READY;
            break;
        case TEST_PAGE_MANUAL:
            handle_machine_exceptions();
            if (ui_state.test_page_state.state != TEST_PAGE_MANUAL) {
                update_label(LABEL_TEST_TEST_STATUS);
                stop_machine();
            }
            break;
        case TEST_PAGE_STORAGE_FULL:
            if (!fs_full()) {
                ui_state.test_page_state.state = TEST_PAGE_READY;
                update_label(LABEL_TEST_TEST_STATUS);
            }
            break;
        default:
            break;
        }
        break;
    case PAGE_CALIBRATION:
        update_label(LABEL_CALIBRATION_ADC);
        update_label(LABEL_CALIBRATION_FORCE);
        break;
    default:
        break;
    }
}

void
handle_user_input(uint8_t *f_r)
{
    uint8_t cmd;
    cmd = get_cmd(f_r);

    if (cmd != CMD_READ_REG) {
        return;
    }

    uint16_t addr;
    addr = get_reg_addr(f_r);

    switch (addr) {
    case REG_ADDR_ACK:
        return;
    }

    handle_input(f_r);
}

/* test choosing page */

void
button_test_choosing_choose_tensile_test_handler()
{
    ui_state.test_page_state.chosen_test_type = TensileTest;
    switch_to(PAGE_TEST);
}

void
button_test_choosing_choose_compress_test_handler()
{
    ui_state.test_page_state.chosen_test_type = CompressTest;
    switch_to(PAGE_TEST);
}

void
button_test_choosing_choose_bend_test_handler()
{
    ui_state.test_page_state.chosen_test_type = BendTest;
    switch_to(PAGE_TEST);
}

void
button_test_choosing_choose_peel_test_handler()
{
    ui_state.test_page_state.chosen_test_type = PeelTest;
    switch_to(PAGE_TEST);
}

void
button_test_choosing_choose_creep_test_handler()
{
    ui_state.test_page_state.chosen_test_type = CreepTest;
    switch_to(PAGE_TEST);
}

void
button_test_choosing_choose_language_handler(void)
{
    if (ui_state.language == LANGUAGE_ENGLISH) {
        ui_state.language = LANGUAGE_CHINESE;

    } else {
        ui_state.language = LANGUAGE_ENGLISH;
    }
    machine_param.language = ui_state.language;
    store_single(OF_MachineParam);

    switch_to(PAGE_TEST_CHOOSING);
}

const char *
label_test_choosing_version_number_updater()
{
    sprintf(widget_buffer, "%d.%02d", APP_VERSION / 100, APP_VERSION % 100);
    return widget_buffer;
}

/* test page */

void
button_test_return_handler(void)
{
    if (!safe_to_switch_out_test_page()) {
        return;
    }
    switch_to(PAGE_TEST_CHOOSING);
}

void
button_test_settings_handler()
{
    if (!safe_to_switch_out_test_page()) {
        return;
    }
    switch (ui_state.test_page_state.chosen_test_type) {
    case TensileTest:
        switch_to(PAGE_TENSILE_TEST_PARAMETERS);
        break;
    case BendTest:
        switch_to(PAGE_BEND_TEST_PARAMETERS);
        break;
    case PeelTest:
        switch_to(PAGE_PEEL_TEST_PARAMETERS);
        break;
    case CreepTest:
        switch_to(PAGE_CREEP_TEST_PARAMETERS);
        break;
    case CompressTest:
        switch_to(PAGE_COMPRESS_TEST_PARAMETERS);
        break;
    default:
        break;
    }
}

void
button_test_print_handler()
{
    if (ui_state.test_page_state.last_report_index) {
        switch (ui_state.test_page_state.chosen_test_type) {
        case TensileTest:
            PrintTensileSummaryResult(
                ui_state.language, ui_state.test_page_state.last_report_index
            );
            break;

        case CompressTest:
            PrintCompressSummaryResult(
                ui_state.language, ui_state.test_page_state.last_report_index
            );

            break;

        case BendTest:
            PrintBendSummaryResult(
                ui_state.language, ui_state.test_page_state.last_report_index
            );
            break;

        case PeelTest:
            PrintPeelSummaryResult(
                ui_state.language, ui_state.test_page_state.last_report_index
            );
            break;
        case CreepTest:
            PrintCreepSummaryResult(
                ui_state.language, ui_state.test_page_state.last_report_index
            );
            break;

        default:
            break;
        }
    }
}

void
button_test_query_handler()
{
    if (!safe_to_switch_out_test_page()) {
        return;
    }
    switch_to(PAGE_QUERY);
}

void
button_test_up_handler()
{
    switch (ui_state.test_page_state.state) {
    case TEST_PAGE_READY:
    case TEST_PAGE_STORAGE_FULL:
    case TEST_PAGE_MANUAL:
        if (test_page_speed_index(
                ui_state.test_page_state.current_speed_index + 1
            )
            <= PRESET_SPEED_NUMBER) {
            ++ui_state.test_page_state.current_speed_index;
            set_preset_speed(test_page_speed_index(
                ui_state.test_page_state.current_speed_index
            ));
        }
        break;
    default:
        break;
    }
}

void
button_test_down_handler()
{
    switch (ui_state.test_page_state.state) {
    case TEST_PAGE_READY:
    case TEST_PAGE_STORAGE_FULL:
    case TEST_PAGE_MANUAL:
        if (test_page_speed_index(
                ui_state.test_page_state.current_speed_index - 1
            )
            >= -PRESET_SPEED_NUMBER) {
            --ui_state.test_page_state.current_speed_index;
            set_preset_speed(test_page_speed_index(
                ui_state.test_page_state.current_speed_index
            ));
        }
        break;
    default:
        break;
    }
}

#define PID_METAL_K (1)
#define PID_PLASTIC_K (10)
#define PID_RUBBER_K (200)
#define PID_STANDARD_GAUGE (74.0)
#define PID_STANDARD_AREA (27.0)
#define PID_STANDARD_BEND_THICKNESS (10.0)
#define PID_STANDARD_BEND_WIDTH (4.0)
#define PID_STANDARD_BEND_SPAN (64.0)
#define PID_STANDARD_BEND_DIAMETER (7.0)

SENTENCE
set_pid_parameter(TestReport *rep_r)
{
    float k = 1;

    pid_parameter.p = 1;
    pid_parameter.i = 0.005;
    pid_parameter.d = 0;
    pid_parameter.max = to_pulses(0.2);
    pid_parameter.min = -to_pulses(0.2);

    switch (ui_state.test_page_state.chosen_test_type) {
    case TensileTest:
        do {
            float csa = cross_sectional_area(rep_r);
            if (csa != 0) {
                k *= PID_STANDARD_AREA / csa;
            }
            if (rep_r->parameter.tensile.gauge != 0) {
                k *= rep_r->parameter.tensile.gauge / PID_STANDARD_GAUGE;
            }
            switch (rep_r->parameter.tensile.material) {
            case MaterialPlastic:
                k *= PID_PLASTIC_K;
                break;
            case MaterialRubber:
                k *= PID_RUBBER_K;
                break;
            default:
            }
        } while (0);
        break;
    case CompressTest:
        do {
            float csa = cross_sectional_area(rep_r);
            if (csa != 0) {
                k *= PID_STANDARD_AREA / csa;
            }
            if (rep_r->parameter.compress.gauge != 0) {
                k *= rep_r->parameter.compress.gauge / PID_STANDARD_GAUGE;
            }
            switch (rep_r->parameter.compress.material) {
            case MaterialPlastic:
                k *= PID_PLASTIC_K;
                break;
            case MaterialRubber:
                k *= PID_RUBBER_K;
                break;
            default:
            }
        } while (0);
        break;
    case BendTest:
        switch (rep_r->parameter.bend.material) {
        case MaterialPlastic:
            k *= PID_PLASTIC_K;
            break;
        case MaterialRubber:
            k *= PID_RUBBER_K;
            break;
        default:
        }
        if (rep_r->parameter.bend.span > 0) {
            k *= rep_r->parameter.bend.span / PID_STANDARD_BEND_SPAN;
        }
        switch (rep_r->parameter.bend.specimen_type) {
        case BendSpecimenPlate:
            if (rep_r->parameter.bend.size.plate.thickness > 0) {
                k /= powf(
                    rep_r->parameter.bend.size.plate.thickness
                        / PID_STANDARD_BEND_THICKNESS,
                    2
                );
            }
            if (rep_r->parameter.bend.size.plate.width > 0) {
                k /= rep_r->parameter.bend.size.plate.width
                     / PID_STANDARD_BEND_WIDTH;
            }
            break;
        case BendSpecimenBar:
            if (rep_r->parameter.bend.size.bar.diameter > 0) {
                k /= powf(
                    rep_r->parameter.bend.size.bar.diameter
                        / PID_STANDARD_BEND_THICKNESS,
                    3
                );
            }
            break;
        }
        break;
    case CreepTest:
        switch (rep_r->parameter.creep.material) {
        case MaterialPlastic:
            k *= PID_PLASTIC_K;
            break;
        case MaterialRubber:
            k *= PID_RUBBER_K;
            break;
        default:
        }
        break;
    default:
        break;
    }
    pid_parameter.p *= k;
    pid_parameter.i *= k;
    pid_parameter.d *= k;
    pid_parameter.max *= k;
    pid_parameter.min *= k;

    if (pid_parameter.max > to_pulses(2)) {
        pid_parameter.max = to_pulses(2);
    }
    if (pid_parameter.min < -to_pulses(2)) {
        pid_parameter.min = -to_pulses(2);
    }
}

void
button_test_start_handler()
{
    if (ui_state.test_page_state.state != TEST_PAGE_READY
        && ui_state.test_page_state.state != TEST_PAGE_STORAGE_FULL) {
        return;
    }

    if (ui_state.test_page_state.state == TEST_PAGE_STORAGE_FULL) {
        ui_state.test_page_state.cleaning_storage = true;
        update_label(LABEL_TEST_TEST_STATUS);
        init_fs();
        ui_state.test_page_state.cleaning_storage = false;
        ui_state.test_page_state.last_report_index = 0;
        ui_state.test_page_state.state = TEST_PAGE_READY;
        ui_state.is_consistent[PAGE_TEST] = false;
        return;
    }

    clear_test_data();
    new_test_report(
        ui_state.test_page_state.chosen_test_type,
        &ui_state.test_page_state.test_report
    );

    ui_state.test_page_state.state = TEST_PAGE_TESTING;
    update_label(LABEL_TEST_TEST_STATUS);

    do { /* send control command */
        OS_ERR err;
        MotionParameter *para_r = current_motion_parameter();
        DimensionParameter *dpara_r = current_dimen_parameter();
        control_command.command = CONTROL_COMMAND_RUN;
        control_command.mode = para_r->mode;
        control_command.direction = para_r->direction;
        switch (control_command.mode) {
        case CONSTANT_RATE:
            control_command.degree.rate = to_pulses(para_r->degree.speed / 60);
            break;
        case CONSTANT_FORCE_RATE:
            control_command.degree.rate_adc = interval_to_adc(
                (dpara_r->take_negative ? -1.0 : 1.0) * para_r->degree.speed
            );
            set_pid_parameter(&ui_state.test_page_state.test_report);
            break;
        case CONSTANT_FORCE:
            control_command.degree.load = to_adc(
                (dpara_r->take_negative ? -1.0 : 1.0) * para_r->degree.load
                + ui_state.test_page_state.force_zero_offset
            );
            pid_parameter.preload = to_adc(
                (dpara_r->take_negative ? -1.0 : 1.0)
                    * (para_r->degree.load / 10)
                + ui_state.test_page_state.force_zero_offset
            );
            set_pid_parameter(&ui_state.test_page_state.test_report);
            pid_parameter.preload_spd = MAX(to_pulses(0.2), pid_parameter.max);
            break;
        }
        OSTaskSemPost(
            app_task_tcb_of(TASK_CONTROL_ID), OS_OPT_POST_NONE, &err
        );
    } while (0);
}

void
button_test_stop_handler()
{
    switch (ui_state.test_page_state.state) {
    case TEST_PAGE_STOP:
    case TEST_PAGE_MANUAL:
        ui_state.test_page_state.current_speed_index = 0;
        set_preset_speed(0);
        break;
    case TEST_PAGE_TESTING:
        ui_state.test_page_state.manual_stopping = true;
        break;
    default:
        break;
    }
}

void
button_test_reset_handler()
{
    switch (ui_state.test_page_state.state) {
    case TEST_PAGE_STORAGE_FULL:
    case TEST_PAGE_READY:
        ui_state.test_page_state.force_zero_offset = real_force();
        ui_state.test_page_state.position_zero_offset = real_position();
        break;
    default:
        break;
    }
}

const char *
label_test_test_type_updater()
{
    return test_type_name(
        ui_state.test_page_state.chosen_test_type, ui_state.language
    );
}

const char *
label_test_specimen_number_updater()
{
    int n = report_number_of(ui_state.test_page_state.last_report_index);
    sprintf(widget_buffer, "%02d", n + 1);
    return widget_buffer;
}

const char *
label_test_test_status_updater()
{
    switch (ui_state.test_page_state.state) {
    case TEST_PAGE_TESTING:
        sprintf(
            widget_buffer, "%s", get_text(ui_state.language, WORD_TESTING)
        );
        break;
    case TEST_PAGE_READY:
        widget_buffer[0] = '\0';
        break;
    case TEST_PAGE_EMERGENCY:
    case TEST_PAGE_STOP:
        sprintf(
            widget_buffer,
            "%s",
            get_text(ui_state.language, ui_state.test_page_state.stop_reason)
        );
        break;
    case TEST_PAGE_MANUAL:
        sprintf(
            widget_buffer,
            "%s %d",
            get_text(
                ui_state.language,
                ui_state.test_page_state.current_speed_index > 0 ? WORD_UP :
                                                                   WORD_DOWN
            ),
            abs(ui_state.test_page_state.current_speed_index)
        );
        break;
    case TEST_PAGE_STORAGE_FULL:
        if (ui_state.test_page_state.cleaning_storage) {
            sprintf(
                widget_buffer, "%s", get_text(ui_state.language, WORD_CLEANING)
            );
        } else {
            sprintf(
                widget_buffer,
                "%s",
                get_text(ui_state.language, WORD_STORAGE_FULL)
            );
        }
        break;
    }
    return widget_buffer;
}

const char *
table_test_realtime_infomation_updater(int row, int col)
{
    switch (col) {
    case 0:
        print_force(
            widget_buffer, displayed_force(), current_dimen_parameter()
        );
        break;
    case 1:
        print_size(
            widget_buffer, displayed_position(), current_dimen_parameter()
        );
        break;
    case 2:
        print_size(
            widget_buffer, realtime_deformation, current_dimen_parameter()
        );
        break;
    case 3:
        print_period(widget_buffer, ui_state.test_page_state.test_passed_tick);
        break;
    }
    return widget_buffer;
}

static inline void
print_nth_coordinate_label_to_widget_buffer(int n, bool is_x)
{
    float interval;
    int offset;

    interval = is_x ? curve_interval__x() : curve_interval__y();
    offset = is_x ? 1 : curve_offset__y();

    float value = fabs(interval * (n + offset));
    if (value >= 10000) {
        int level, head;
        level = 0;
        while (value >= 10) {
            value /= 10;
            ++level;
        }
        head = value + 0.5;
        sprintf(widget_buffer, "%dE%d", head * (n + offset), level);
    } else if (value < 1) {
        sprintf(widget_buffer, ".%03d", (int)(value * 1000 + 0.5));
    } else if (value < 10) {
        sprintf(widget_buffer, "%.2f", value);
    } else {
        sprintf(widget_buffer, "%.0f", value);
    }
}

const char *
table_test_x_coordinate_updater(int row, int col)
{
    print_nth_coordinate_label_to_widget_buffer(row, true);
    return widget_buffer;
}

const char *
table_test_y_coordinate_updater(int row, int col)
{
    print_nth_coordinate_label_to_widget_buffer(row, false);
    return widget_buffer;
}

const char *
label_test_force_updater(void)
{
    sprintf(widget_buffer, display_name_of__force_unit(current_force_unit()));
    return widget_buffer;
}

const char *
label_test_x_axis_unit_updater(void)
{
    switch (ui_state.test_page_state.current_curve_type) {
    case FORCE_DEFORMATION:
        sprintf(
            widget_buffer, display_name_of__size_unit(current_size_unit())
        );
        break;
    case FORCE_TIME:
        sprintf(widget_buffer, "s");
        break;
    }
    return widget_buffer;
}

extern void
button_test_switch_x_axis_unit_handler(void)
{
    switch (ui_state.test_page_state.current_curve_type) {
    case FORCE_TIME:
        ui_state.test_page_state.current_curve_type = FORCE_DEFORMATION;
        break;
    case FORCE_DEFORMATION:
        ui_state.test_page_state.current_curve_type = FORCE_TIME;
        break;
    }
    show_curve(ui_state.test_page_state.current_curve_type);
}

const char *
table_test_test_info_updater(int row, int col)
{
    static TestReport rep;
    int n = report_number_of(ui_state.test_page_state.last_report_index);

    widget_buffer[0] = '\0';
    if (row > n) {
        return widget_buffer;
    }

    if (row == 0) {
        if (col == 0) {
            sprintf(widget_buffer, "No.");
            return widget_buffer;
        }
        switch (ui_state.test_page_state.chosen_test_type) {
        case TensileTest:
            switch (col) {
            case 1:
                return get_text(ui_state.language, WORD_FM);
            case 2:
                return get_text(ui_state.language, WORD_RM);
            case 3:
                return get_text(ui_state.language, WORD_A);
            default:
            }
            break;
        case CompressTest:
            switch (col) {
            case 1:
                return get_text(ui_state.language, WORD_FM);
            case 2:
                return get_text(ui_state.language, WORD_C_STRENGTH);
            case 3:
                return get_text(ui_state.language, WORD_RU_STRAIN);
            default:
            }
            break;
        case BendTest:
            switch (col) {
            case 1:
                return get_text(ui_state.language, WORD_FM);
            case 2:
                return get_text(ui_state.language, WORD_F_STRENGTH);
            case 3:
                return get_text(ui_state.language, WORD_BR_STRAIN);
            default:
            }
            break;
        case PeelTest:
            switch (col) {
            case 1:
                return get_text(ui_state.language, WORD_MAX_FORCE);
            case 2:
                return get_text(ui_state.language, WORD_MIN_FORCE);
            case 3:
                return get_text(ui_state.language, WORD_AVG_FORCE);
            default:
            }
            break;
        case CreepTest:
            switch (col) {
            case 1:
                return get_text(ui_state.language, WORD_FM);
            case 2:
                return get_text(ui_state.language, WORD_CREEP);
            case 3:
                return get_text(ui_state.language, WORD_SECONDS);
            default:
            }
            break;
        default:
            break;
        }
    }

    int offset;
    if (n > 6) {
        offset = 6 - row;
    } else {
        offset = n - row;
    }

    if (col == 0) {
        sprintf(widget_buffer, "%d", n - offset);

        uint8_t idx = ui_state.test_page_state.last_report_index;
        while (offset != 0) {
            idx = previous_report(idx);
            --offset;
        }
        get_report(idx, &rep);
    }

    switch (ui_state.test_page_state.chosen_test_type) {
    case TensileTest:
        switch (col) {
        case 1:
            print_force(
                widget_buffer, rep.result.tensile.Fm, dimen_parameter_of(&rep)
            );
            break;
        case 2:
            print_stress(widget_buffer, rep.result.tensile.Rm);
            break;
        case 3:
            print_percentage(widget_buffer, rep.result.tensile.A);
            break;
        default:
        }
        break;
    case CompressTest:
        switch (col) {
        case 1:
            print_force(
                widget_buffer, rep.result.compress.Fm, dimen_parameter_of(&rep)
            );
            break;
        case 2:
            print_stress(widget_buffer, rep.result.compress.Sigma_M);
            break;
        case 3:
            print_percentage(widget_buffer, rep.result.compress.Epsilon_cB);
            break;
        default:
        }
        break;
    case BendTest:
        switch (col) {
        case 1:
            print_force(
                widget_buffer, rep.result.bend.Fm, dimen_parameter_of(&rep)
            );
            break;
        case 2:
            print_stress(widget_buffer, rep.result.bend.Sigma_fM);
            break;
        case 3:
            print_percentage(widget_buffer, rep.result.bend.Epsilon_fB);
            break;
        default:
        }
        break;
    case PeelTest:
        switch (col) {
        case 1:
            print_force(
                widget_buffer, rep.result.peel.Fmax, dimen_parameter_of(&rep)
            );
            break;
        case 2:
            print_force(
                widget_buffer, rep.result.peel.Fmin, dimen_parameter_of(&rep)
            );
            break;
        case 3:
            print_force(
                widget_buffer, rep.result.peel.Favg, dimen_parameter_of(&rep)
            );
            break;
        default:
        }
        break;
    case CreepTest:
        switch (col) {
        case 1:
            print_force(
                widget_buffer, rep.result.creep.Fm, dimen_parameter_of(&rep)
            );
            break;
        case 2:
            print_size(
                widget_buffer, rep.result.creep.l, dimen_parameter_of(&rep)
            );
            break;
        case 3:
            print_seconds(widget_buffer, rep.result.creep.seconds);
            break;
        default:
        }
        break;
    default:
        break;
    }

    return widget_buffer;
}

void
button_test_force_reset_handler(void)
{
    ui_state.test_page_state.force_zero_offset = real_force();
}

void
button_test_displacement_reset_handler(void)
{
    ui_state.test_page_state.position_zero_offset = real_position();
}

const char *
label_test_auxiliary_info_updater()
{
    widget_buffer[0] = '\0';
    switch (ui_state.test_page_state.state) {
    case TEST_PAGE_TESTING:
        if (ui_state.test_page_state.test_state != WORD_NUMBER) {
            return get_text(
                ui_state.language, ui_state.test_page_state.test_state
            );
        }
        break;
    case TEST_PAGE_MANUAL:
        sprintf(
            widget_buffer,
            "%.0f mm/min",
            get_preset_speed(test_page_speed_index(
                ui_state.test_page_state.current_speed_index
            ))
        );
        break;
    default:
        break;
    }
    return widget_buffer;
}

/************************ Tensile Test Parameters ************************/
void
button_tensile_test_parameters_return_handler(void)
{
    store_single(OF_TensileTestParam);
    switch_to(PAGE_TEST);
}

void
input_tensile_test_parameters_force_unit_handler(int ipt)
{
    tensile_parameter.dimen.force_unit = ipt;
    ui_state.is_consistent[PAGE_TENSILE_TEST_PARAMETERS] = false;
}

uint16_t
input_tensile_test_parameters_force_unit_updater(void)
{
    return tensile_parameter.dimen.force_unit;
}

void
input_tensile_test_parameters_take_the_negative_handler(uint16_t ipt)
{
    tensile_parameter.dimen.take_negative = ipt;
}

uint16_t
input_tensile_test_parameters_take_the_negative_updater(void)
{
    return tensile_parameter.dimen.take_negative ? 1 : 0;
}

void
input_tensile_test_parameters_size_unit_handler(uint16_t ipt)
{
    tensile_parameter.dimen.size_unit = ipt;
    ui_state.is_consistent[PAGE_TENSILE_TEST_PARAMETERS] = false;
}

uint16_t
input_tensile_test_parameters_size_unit_updater(void)
{
    return tensile_parameter.dimen.size_unit;
}

void
input_tensile_test_parameters_direction_handler(uint16_t ipt)
{
    tensile_parameter.motion.direction = ipt;
}

uint16_t
input_tensile_test_parameters_direction_updater(void)
{
    return tensile_parameter.motion.direction;
}

void
input_tensile_test_parameters_mode_handler(uint16_t ipt)
{
    tensile_parameter.motion.mode = ipt;
    ui_state.is_consistent[PAGE_TENSILE_TEST_PARAMETERS] = false;
}

uint16_t
input_tensile_test_parameters_mode_updater(void)
{
    return tensile_parameter.motion.mode;
}

void
input_tensile_test_parameters_reset_handler(uint16_t ipt)
{
    tensile_parameter.motion.reposition = ipt;
}

uint16_t
input_tensile_test_parameters_reset_updater(void)
{
    return tensile_parameter.motion.reposition;
}

void
input_tensile_test_parameters_speed_handler(float ipt)
{
    switch (tensile_parameter.motion.mode) {
    case ConstVelocity:
        tensile_parameter.motion.degree.speed =
            size_from(ipt, tensile_parameter.dimen.size_unit);
        break;
    case ConstForceRate:
        tensile_parameter.motion.degree.speed =
            force_from(ipt, tensile_parameter.dimen.force_unit);
        break;
    default:
        break;
    }
}

float
input_tensile_test_parameters_speed_updater(void)
{
    float spd = 0;
    switch (tensile_parameter.motion.mode) {
    case ConstVelocity:
        spd = size_to(
            tensile_parameter.motion.degree.speed,
            tensile_parameter.dimen.size_unit
        );
        break;
    case ConstForceRate:
        spd = force_to(
            tensile_parameter.motion.degree.speed,
            tensile_parameter.dimen.force_unit
        );
        break;
    default:
        break;
    }
    return spd;
}

const char *
input_tensile_test_parameters_speed_unit_updater(void)
{
    widget_buffer[0] = '\0';
    switch (tensile_parameter.motion.mode) {
    case ConstVelocity:
        sprintf(
            widget_buffer,
            "%s/min",
            display_name_of__size_unit(tensile_parameter.dimen.size_unit)
        );
        break;
    case ConstForceRate:
        sprintf(
            widget_buffer,
            "%s/s",
            display_name_of__force_unit(tensile_parameter.dimen.force_unit)
        );
        break;
    default:
        break;
    }
    return widget_buffer;
}

int
input_tensile_test_parameters_speed_decimal_place_updater(void)
{
    int d;
    switch (tensile_parameter.motion.mode) {
    case ConstVelocity:
        d = decimal_place_number__size_unit(tensile_parameter.dimen.size_unit);
        break;
    case ConstForceRate:
        d = decimal_place_number__force_unit(tensile_parameter.dimen.force_unit
        );
        break;
    default:
        d = 2;
        break;
    }
    return d;
}

void
input_tensile_test_parameters_preload_handler(float ipt)
{
    tensile_parameter.motion.preload =
        force_from(ipt, tensile_parameter.dimen.force_unit);
}

const char *
input_tensile_test_parameters_preload_unit_updater(void)
{
    return display_name_of__force_unit(tensile_parameter.dimen.force_unit);
}

int
input_tensile_test_parameters_preload_decimal_place_updater(void)
{
    return decimal_place_number__force_unit(tensile_parameter.dimen.force_unit
    );
}

float
input_tensile_test_parameters_preload_updater(void)
{
    return force_to(
        tensile_parameter.motion.preload, tensile_parameter.dimen.force_unit
    );
}

void
input_tensile_test_parameters_type_handler(uint16_t ipt)
{
    tensile_parameter.specimen_type = ipt;
    if (tensile_parameter.specimen_type == TensileSpecimenPlate
        || tensile_parameter.specimen_type == TensileSpecimenPipe) {
        show_input(INPUT_TENSILE_TEST_PARAMETERS_FIELD1);
    } else {
        hide_input(INPUT_TENSILE_TEST_PARAMETERS_FIELD1);
    }
}

uint16_t
input_tensile_test_parameters_type_updater(void)
{
    return tensile_parameter.specimen_type;
}

void
input_tensile_test_parameters_gauge_handler(float ipt)
{
    if (ipt == 0) {
        return;
    }
    tensile_parameter.gauge =
        size_from(ipt, tensile_parameter.dimen.size_unit);
}

const char *
input_tensile_test_parameters_gauge_unit_updater(void)
{
    return display_name_of__size_unit(tensile_parameter.dimen.size_unit);
}

int
input_tensile_test_parameters_gauge_decimal_place_updater(void)
{
    return decimal_place_number__size_unit(tensile_parameter.dimen.size_unit);
}
float
input_tensile_test_parameters_gauge_updater(void)
{
    return size_to(tensile_parameter.gauge, tensile_parameter.dimen.size_unit);
}

void
input_tensile_test_parameters_field1_handler(float ipt)
{
    switch (tensile_parameter.specimen_type) {
    case TensileSpecimenPlate:
        tensile_parameter.size.plate.width =
            size_from(ipt, tensile_parameter.dimen.size_unit);
        break;
    case TensileSpecimenPipe:
        tensile_parameter.size.pipe.outer_diameter =
            size_from(ipt, tensile_parameter.dimen.size_unit);
        break;
    case TensileSpecimenBar:
        break;

    default:
        break;
    }
}

const char *
input_tensile_test_parameters_field1_unit_updater(void)
{
    return display_name_of__size_unit(tensile_parameter.dimen.size_unit);
}

int
input_tensile_test_parameters_field1_decimal_place_updater(void)
{
    return decimal_place_number__size_unit(tensile_parameter.dimen.size_unit);
}

float
input_tensile_test_parameters_field1_updater(void)
{
    float f1 = 0;
    switch (tensile_parameter.specimen_type) {
    case TensileSpecimenPlate:
        f1 = size_to(
            tensile_parameter.size.plate.width,
            tensile_parameter.dimen.size_unit
        );
        break;
    case TensileSpecimenPipe:
        f1 = size_to(
            tensile_parameter.size.pipe.outer_diameter,
            tensile_parameter.dimen.size_unit
        );
        break;
    case TensileSpecimenBar:
        f1 = 0;
        break;
    }
    return f1;
}

void
input_tensile_test_parameters_field2_handler(float ipt)
{
    switch (tensile_parameter.specimen_type) {
    case TensileSpecimenPlate:
        tensile_parameter.size.plate.thickness =
            size_from(ipt, tensile_parameter.dimen.size_unit);
        break;
    case TensileSpecimenPipe:
        tensile_parameter.size.pipe.inner_diameter =
            size_from(ipt, tensile_parameter.dimen.size_unit);
        break;
    case TensileSpecimenBar:
        tensile_parameter.size.bar.diameter =
            size_from(ipt, tensile_parameter.dimen.size_unit);
        break;
    default:
        break;
    }
}

const char *
input_tensile_test_parameters_field2_unit_updater(void)
{
    return display_name_of__size_unit(tensile_parameter.dimen.size_unit);
}

int
input_tensile_test_parameters_field2_decimal_place_updater(void)
{
    return decimal_place_number__size_unit(tensile_parameter.dimen.size_unit);
}

float
input_tensile_test_parameters_field2_updater(void)
{
    float f2 = 0;
    switch (tensile_parameter.specimen_type) {
    case TensileSpecimenPlate:
        f2 = size_to(
            tensile_parameter.size.plate.thickness,
            tensile_parameter.dimen.size_unit
        );
        break;
    case TensileSpecimenPipe:
        f2 = size_to(
            tensile_parameter.size.pipe.inner_diameter,
            tensile_parameter.dimen.size_unit
        );
        break;
    case TensileSpecimenBar:
        f2 = size_to(
            tensile_parameter.size.bar.diameter,
            tensile_parameter.dimen.size_unit
        );
        break;
    }
    return f2;
}

void
input_tensile_test_parameters_stop_when_displacement_handler(float ipt)
{
    tensile_parameter.stop_condition.displacement =
        size_from(ipt, tensile_parameter.dimen.size_unit);
}

const char *
input_tensile_test_parameters_stop_when_displacement_unit_updater(void)
{
    return display_name_of__size_unit(tensile_parameter.dimen.size_unit);
}

int
input_tensile_test_parameters_stop_when_displacement_decimal_place_updater(void
)
{
    return decimal_place_number__size_unit(tensile_parameter.dimen.size_unit);
}

float
input_tensile_test_parameters_stop_when_displacement_updater(void)
{
    return size_to(
        tensile_parameter.stop_condition.displacement,
        tensile_parameter.dimen.size_unit
    );
}

void
input_tensile_test_parameters_stop_when_deformation_handler(float ipt)
{
    tensile_parameter.stop_condition.deformation =
        size_from(ipt, tensile_parameter.dimen.size_unit);
}

const char *
input_tensile_test_parameters_stop_when_deformation_unit_updater(void)
{
    return display_name_of__size_unit(tensile_parameter.dimen.size_unit);
}

int
input_tensile_test_parameters_stop_when_deformation_decimal_place_updater(void)
{
    return decimal_place_number__size_unit(tensile_parameter.dimen.size_unit);
}

float
input_tensile_test_parameters_stop_when_deformation_updater(void)
{
    return size_to(
        tensile_parameter.stop_condition.deformation,
        tensile_parameter.dimen.size_unit
    );
}

void
input_tensile_test_parameters_stop_when_force_handler(float ipt)
{
    tensile_parameter.stop_condition.force =
        force_from(ipt, tensile_parameter.dimen.force_unit);
}

const char *
input_tensile_test_parameters_stop_when_force_unit_updater(void)
{
    return display_name_of__force_unit(tensile_parameter.dimen.force_unit);
}

int
input_tensile_test_parameters_stop_when_force_decimal_place_updater(void)
{
    return decimal_place_number__force_unit(tensile_parameter.dimen.force_unit
    );
}

float
input_tensile_test_parameters_stop_when_force_updater(void)
{
    return force_to(
        tensile_parameter.stop_condition.force,
        tensile_parameter.dimen.force_unit
    );
}

void
input_tensile_test_parameters_force_dropping_at_fracture_handler(float ipt)
{
    tensile_parameter.stop_condition.force_drop_percentage = ipt;
}

float
input_tensile_test_parameters_force_dropping_at_fracture_updater(void)
{
    return tensile_parameter.stop_condition.force_drop_percentage;
}

void
button_tensile_test_parameters_calibration_handler(void)
{
    switch_to(PAGE_CALIBRATION_PASSWORD_INPUT);
}

void
button_tensile_test_parameters_admin_handler(void)
{
    switch_to(PAGE_ADMIN_PASSWORD_INPUT);
    readRTC(&ui_state.time);
    send_RTC(&ui_state.time);
}
void
input_tensile_test_parameters_material_quality_handler(uint16_t ipt)
{
    tensile_parameter.material = ipt;
}

uint16_t
input_tensile_test_parameters_material_quality_updater(void)
{
    return tensile_parameter.material;
}

/************************ Compress Test Parameters ************************/
void
input_compress_test_parameters_force_unit_handler(uint16_t ipt)
{
    compress_parameter.dimen.force_unit = ipt;
    ui_state.is_consistent[PAGE_COMPRESS_TEST_PARAMETERS] = false;
}

uint16_t
input_compress_test_parameters_force_unit_updater(void)
{
    return compress_parameter.dimen.force_unit;
}

void
input_compress_test_parameters_take_the_negative_handler(uint16_t ipt)
{
    compress_parameter.dimen.take_negative = ipt;
}

uint16_t
input_compress_test_parameters_take_the_negative_updater(void)
{
    return compress_parameter.dimen.take_negative ? 1 : 0;
}

void
input_compress_test_parameters_size_unit_handler(uint16_t ipt)
{
    compress_parameter.dimen.size_unit = ipt;
    ui_state.is_consistent[PAGE_COMPRESS_TEST_PARAMETERS] = false;
}

uint16_t
input_compress_test_parameters_size_unit_updater(void)
{
    return compress_parameter.dimen.size_unit;
}

void
input_compress_test_parameters_direction_handler(uint16_t ipt)
{
    compress_parameter.motion.direction = ipt;
}

uint16_t
input_compress_test_parameters_direction_updater(void)
{
    return compress_parameter.motion.direction;
}

void
input_compress_test_parameters_mode_handler(uint16_t ipt)
{
    compress_parameter.motion.mode = ipt;
    ui_state.is_consistent[PAGE_COMPRESS_TEST_PARAMETERS] = false;
}

uint16_t
input_compress_test_parameters_mode_updater(void)
{
    return compress_parameter.motion.mode;
}

void
input_compress_test_parameters_reset_handler(uint16_t ipt)
{
    compress_parameter.motion.reposition = ipt;
}

uint16_t
input_compress_test_parameters_reset_updater(void)
{
    return compress_parameter.motion.reposition;
}

void
input_compress_test_parameters_speed_handler(float ipt)
{
    compress_parameter.motion.degree.speed =
        force_from(ipt, compress_parameter.dimen.force_unit);
}

const char *
input_compress_test_parameters_speed_unit_updater(void)
{
    widget_buffer[0] = '\0';
    switch (compress_parameter.motion.mode) {
    case ConstVelocity:
        sprintf(
            widget_buffer,
            "%s/min",
            display_name_of__size_unit(compress_parameter.dimen.size_unit)
        );
        break;
    case ConstForceRate:
        sprintf(
            widget_buffer,
            "%s/s",
            display_name_of__force_unit(compress_parameter.dimen.force_unit)
        );
        break;
    default:
        break;
    }
    return widget_buffer;
}

int
input_compress_test_parameters_speed_decimal_place_updater(void)
{
    int d;
    switch (compress_parameter.motion.mode) {
    case ConstVelocity:
        d = decimal_place_number__size_unit(compress_parameter.dimen.size_unit
        );
        break;
    case ConstForceRate:
        d = decimal_place_number__force_unit(
            compress_parameter.dimen.force_unit
        );
        break;
    default:
        d = 2;
        break;
    }
    return d;
}

float
input_compress_test_parameters_speed_updater(void)
{
    return compress_parameter.motion.degree.speed;
}

void
input_compress_test_parameters_preload_handler(float ipt)
{
    compress_parameter.motion.preload =
        force_from(ipt, compress_parameter.dimen.force_unit);
}

const char *
input_compress_test_parameters_preload_unit_updater(void)
{
    return display_name_of__force_unit(compress_parameter.dimen.force_unit);
}

int
input_compress_test_parameters_preload_decimal_place_updater(void)
{
    return decimal_place_number__force_unit(compress_parameter.dimen.force_unit
    );
}
float
input_compress_test_parameters_preload_updater(void)
{
    return force_to(
        compress_parameter.motion.preload, compress_parameter.dimen.force_unit
    );
}

void
input_compress_test_parameters_type_handler(uint16_t ipt)
{
    compress_parameter.specimen_type = ipt;
    if (compress_parameter.specimen_type == CompressSpecimenPlate
        || compress_parameter.specimen_type == CompressSpecimenPipe) {
        show_input(INPUT_COMPRESS_TEST_PARAMETERS_FIELD1);
    } else {
        hide_input(INPUT_COMPRESS_TEST_PARAMETERS_FIELD1);
    }
}

uint16_t
input_compress_test_parameters_type_updater(void)
{
    return compress_parameter.specimen_type;
}

void
input_compress_test_parameters_gauge_handler(float ipt)
{
    if (ipt == 0) {
        return;
    }
    compress_parameter.gauge =
        size_from(ipt, compress_parameter.dimen.size_unit);
}

const char *
input_compress_test_parameters_gauge_unit_updater(void)
{
    return display_name_of__size_unit(compress_parameter.dimen.size_unit);
}

int
input_compress_test_parameters_gauge_decimal_place_updater(void)
{
    return decimal_place_number__size_unit(compress_parameter.dimen.size_unit);
}
float
input_compress_test_parameters_gauge_updater(void)
{
    return size_to(
        compress_parameter.gauge, compress_parameter.dimen.size_unit
    );
}

void
input_compress_test_parameters_field1_handler(float ipt)
{
    switch (compress_parameter.specimen_type) {
    case TensileSpecimenPlate:
        compress_parameter.size.plate.width =
            size_from(ipt, compress_parameter.dimen.size_unit);
        break;
    case TensileSpecimenPipe:
        compress_parameter.size.pipe.outer_diameter =
            size_from(ipt, compress_parameter.dimen.size_unit);
        break;
    case TensileSpecimenBar:
        break;
    }
}

const char *
input_compress_test_parameters_field1_unit_updater(void)
{
    return display_name_of__size_unit(compress_parameter.dimen.size_unit);
}
int
input_compress_test_parameters_field1_decimal_place_updater(void)
{
    return decimal_place_number__size_unit(compress_parameter.dimen.size_unit);
}
float
input_compress_test_parameters_field1_updater(void)
{
    float f1 = 0;
    switch (compress_parameter.specimen_type) {
    case TensileSpecimenPlate:
        f1 = size_to(
            compress_parameter.size.plate.width,
            compress_parameter.dimen.size_unit
        );
        break;
    case TensileSpecimenPipe:
        f1 = size_to(
            compress_parameter.size.pipe.outer_diameter,
            compress_parameter.dimen.size_unit
        );
        break;
    case TensileSpecimenBar:
        break;
    }
    return f1;
}

void
input_compress_test_parameters_field2_handler(float ipt)
{
    switch (compress_parameter.specimen_type) {
    case TensileSpecimenPlate:
        compress_parameter.size.plate.thickness =
            size_from(ipt, compress_parameter.dimen.size_unit);
        break;
    case TensileSpecimenPipe:
        compress_parameter.size.pipe.inner_diameter =
            size_from(ipt, compress_parameter.dimen.size_unit);
        break;
    case TensileSpecimenBar:
        compress_parameter.size.bar.diameter =
            size_from(ipt, compress_parameter.dimen.size_unit);
        break;
    }
}

const char *
input_compress_test_parameters_field2_unit_updater(void)
{
    return display_name_of__size_unit(compress_parameter.dimen.size_unit);
}
int
input_compress_test_parameters_field2_decimal_place_updater(void)
{
    return decimal_place_number__size_unit(compress_parameter.dimen.size_unit);
}
float
input_compress_test_parameters_field2_updater(void)
{
    float f2 = 0;
    switch (compress_parameter.specimen_type) {
    case TensileSpecimenPlate:
        f2 = size_to(
            compress_parameter.size.plate.thickness,
            compress_parameter.dimen.size_unit
        );
        break;
    case TensileSpecimenPipe:
        f2 = size_to(
            compress_parameter.size.pipe.inner_diameter,
            compress_parameter.dimen.size_unit
        );
        break;
    case TensileSpecimenBar:
        f2 = size_to(
            compress_parameter.size.bar.diameter,
            compress_parameter.dimen.size_unit
        );
    }
    return f2;
}

void
input_compress_test_parameters_stop_when_displacement_handler(float ipt)
{
    compress_parameter.stop_condition.displacement =
        size_from(ipt, compress_parameter.dimen.size_unit);
}

const char *
input_compress_test_parameters_stop_when_displacement_unit_updater(void)
{
    return display_name_of__size_unit(compress_parameter.dimen.size_unit);
}

int
input_compress_test_parameters_stop_when_displacement_decimal_place_updater(
    void
)
{
    return decimal_place_number__size_unit(compress_parameter.dimen.size_unit);
}

float
input_compress_test_parameters_stop_when_displacement_updater(void)
{
    return size_to(
        compress_parameter.stop_condition.displacement,
        compress_parameter.dimen.size_unit
    );
}

void
input_compress_test_parameters_stop_when_deformation_handler(float ipt)
{
    compress_parameter.stop_condition.deformation =
        size_from(ipt, compress_parameter.dimen.size_unit);
}

const char *
input_compress_test_parameters_stop_when_deformation_unit_updater(void)
{
    return display_name_of__size_unit(compress_parameter.dimen.size_unit);
}

int
input_compress_test_parameters_stop_when_deformation_decimal_place_updater(void
)
{
    return decimal_place_number__size_unit(compress_parameter.dimen.size_unit);
}

float
input_compress_test_parameters_stop_when_deformation_updater(void)
{
    return size_to(
        compress_parameter.stop_condition.deformation,
        compress_parameter.dimen.size_unit
    );
}

void
input_compress_test_parameters_stop_when_force_handler(float ipt)
{
    compress_parameter.stop_condition.force =
        force_from(ipt, compress_parameter.dimen.force_unit);
}

const char *
input_compress_test_parameters_stop_when_force_unit_updater(void)
{
    return display_name_of__force_unit(compress_parameter.dimen.force_unit);
}

int
input_compress_test_parameters_stop_when_force_decimal_place_updater(void)
{
    return decimal_place_number__force_unit(compress_parameter.dimen.force_unit
    );
}

float
input_compress_test_parameters_stop_when_force_updater(void)
{
    return size_to(
        compress_parameter.stop_condition.force,
        compress_parameter.dimen.force_unit
    );
}

void
input_compress_test_parameters_force_dropping_at_fracture_handler(float ipt)
{
    compress_parameter.stop_condition.force_drop_percentage = ipt;
}

float
input_compress_test_parameters_force_dropping_at_fracture_updater(void)
{
    return compress_parameter.stop_condition.force_drop_percentage;
}

void
input_compress_test_parameters_material_quality_handler(uint16_t ipt)
{
    compress_parameter.material = ipt;
}

uint16_t
input_compress_test_parameters_material_quality_updater(void)
{
    return compress_parameter.material;
}

void
button_compress_test_parameters_return_handler(void)
{
    store_single(OF_CompressTestParam);
    switch_to(PAGE_TEST);
}

void
button_compress_test_parameters_calibration_handler(void)
{
    switch_to(PAGE_CALIBRATION_PASSWORD_INPUT);
}

void
button_compress_test_parameters_admin_handler(void)
{
    switch_to(PAGE_ADMIN_PASSWORD_INPUT);
    readRTC(&ui_state.time);
    send_RTC(&ui_state.time);
}

/************************ Bend Test Parameters ************************/
void
button_bend_test_parameters_return_handler(void)
{
    store_single(OF_BendTestParam);
    switch_to(PAGE_TEST);
}

void
input_bend_test_parameters_force_unit_handler(uint16_t ipt)
{
    bend_parameter.dimen.force_unit = ipt;
    ui_state.is_consistent[PAGE_BEND_TEST_PARAMETERS] = false;
}

uint16_t
input_bend_test_parameters_force_unit_updater(void)
{
    return bend_parameter.dimen.force_unit;
}

void
input_bend_test_parameters_take_the_negative_handler(uint16_t ipt)
{
    bend_parameter.dimen.take_negative = ipt;
}

uint16_t
input_bend_test_parameters_take_the_negative_updater(void)
{
    return bend_parameter.dimen.take_negative;
}

void
input_bend_test_parameters_size_unit_handler(uint16_t ipt)
{
    bend_parameter.dimen.size_unit = ipt;
    ui_state.is_consistent[PAGE_BEND_TEST_PARAMETERS] = false;
}

uint16_t
input_bend_test_parameters_size_unit_updater(void)
{
    return bend_parameter.dimen.size_unit;
}

void
input_bend_test_parameters_direction_handler(uint16_t ipt)
{
    bend_parameter.motion.direction = ipt;
}
uint16_t
input_bend_test_parameters_direction_updater(void)
{
    return bend_parameter.motion.direction;
}

void
input_bend_test_parameters_mode_handler(uint16_t ipt)
{
    bend_parameter.motion.mode = ipt;
    ui_state.is_consistent[PAGE_BEND_TEST_PARAMETERS] = false;
}

uint16_t
input_bend_test_parameters_mode_updater(void)
{
    return bend_parameter.motion.mode;
}
void
input_bend_test_parameters_reset_handler(uint16_t ipt)
{
    bend_parameter.motion.reposition = ipt;
}

uint16_t
input_bend_test_parameters_reset_updater(void)
{
    return bend_parameter.motion.reposition;
}

void
input_bend_test_parameters_speed_handler(float ipt)
{
    bend_parameter.motion.degree.speed =
        force_from(ipt, bend_parameter.dimen.force_unit);
}

const char *
input_bend_test_parameters_speed_unit_updater(void)
{
    widget_buffer[0] = '\0';
    switch (bend_parameter.motion.mode) {
    case ConstVelocity:
        sprintf(
            widget_buffer,
            "%s/min",
            display_name_of__size_unit(bend_parameter.dimen.size_unit)
        );
        break;
    case ConstForceRate:
        sprintf(
            widget_buffer,
            "%s/s",
            display_name_of__force_unit(bend_parameter.dimen.force_unit)
        );
        break;
    default:
        break;
    }
    return widget_buffer;
}

int
input_bend_test_parameters_speed_decimal_place_updater(void)
{
    int d;
    switch (bend_parameter.motion.mode) {
    case ConstVelocity:
        d = decimal_place_number__size_unit(bend_parameter.dimen.size_unit);
        break;
    case ConstForceRate:
        d = decimal_place_number__force_unit(bend_parameter.dimen.force_unit);
        break;
    default:
        d = 2;
        break;
    }
    return d;
}

float
input_bend_test_parameters_speed_updater(void)
{
    return bend_parameter.motion.degree.speed;
}

void
input_bend_test_parameters_preload_handler(float ipt)
{
    bend_parameter.motion.preload =
        force_from(ipt, bend_parameter.dimen.force_unit);
}

const char *
input_bend_test_parameters_preload_unit_updater(void)
{
    return display_name_of__force_unit(bend_parameter.dimen.force_unit);
}

int
input_bend_test_parameters_preload_decimal_place_updater(void)
{
    return decimal_place_number__force_unit(bend_parameter.dimen.force_unit);
}

float
input_bend_test_parameters_preload_updater(void)
{
    return force_to(
        bend_parameter.motion.preload, bend_parameter.dimen.force_unit
    );
}

void
input_bend_test_parameters_type_handler(uint16_t ipt)
{
    bend_parameter.specimen_type = ipt;
    if (bend_parameter.specimen_type == BendSpecimenPlate) {
        show_input(INPUT_BEND_TEST_PARAMETERS_FIELD1);
    } else {
        hide_input(INPUT_BEND_TEST_PARAMETERS_FIELD1);
    }
}

uint16_t
input_bend_test_parameters_type_updater(void)
{
    return bend_parameter.specimen_type;
}

void
input_bend_test_parameters_field1_handler(float ipt)
{
    switch (bend_parameter.specimen_type) {
    case BendSpecimenPlate:
        bend_parameter.size.plate.width =
            size_from(ipt, bend_parameter.dimen.size_unit);
        break;
    case BendSpecimenBar:
        bend_parameter.size.bar.diameter =
            size_from(ipt, bend_parameter.dimen.size_unit);
    default:
        break;
    }
}

const char *
input_bend_test_parameters_field1_unit_updater(void)
{
    return display_name_of__size_unit(bend_parameter.dimen.size_unit);
}

int
input_bend_test_parameters_field1_decimal_place_updater(void)
{
    return decimal_place_number__size_unit(bend_parameter.dimen.size_unit);
}

float
input_bend_test_parameters_field1_updater(void)
{
    float f1 = 0;
    switch (bend_parameter.specimen_type) {
    case BendSpecimenPlate:
        f1 = size_to(
            bend_parameter.size.plate.width, bend_parameter.dimen.size_unit
        );
        break;
    case BendSpecimenBar:
        f1 = size_to(
            bend_parameter.size.bar.diameter, bend_parameter.dimen.size_unit
        );
        break;
    }
    return f1;
}

void
input_bend_test_parameters_field2_handler(float ipt)
{
    switch (bend_parameter.specimen_type) {
    case BendSpecimenPlate:
        bend_parameter.size.plate.thickness =
            size_from(ipt, bend_parameter.dimen.size_unit);
        break;
    case BendSpecimenBar:
        bend_parameter.size.bar.diameter =
            size_from(ipt, bend_parameter.dimen.size_unit);
        break;
    }
}

const char *
input_bend_test_parameters_field2_unit_updater(void)
{
    return display_name_of__size_unit(bend_parameter.dimen.size_unit);
}

int
input_bend_test_parameters_field2_decimal_place_updater(void)
{
    return decimal_place_number__size_unit(bend_parameter.dimen.size_unit);
}

float
input_bend_test_parameters_field2_updater(void)
{
    float f2 = 0;
    switch (bend_parameter.specimen_type) {
    case BendSpecimenPlate:
        f2 = size_to(
            bend_parameter.size.plate.thickness, bend_parameter.dimen.size_unit
        );
        break;
    case BendSpecimenBar:
        f2 = size_to(
            bend_parameter.size.bar.diameter, bend_parameter.dimen.size_unit
        );
        break;
    }
    return f2;
}

void
input_bend_test_parameters_support_span_handler(float ipt)
{
    bend_parameter.span = size_from(ipt, bend_parameter.dimen.size_unit);
}

const char *
input_bend_test_parameters_support_span_unit_updater(void)
{
    return display_name_of__size_unit(bend_parameter.dimen.size_unit);
}

int
input_bend_test_parameters_support_span_decimal_place_updater(void)
{
    return decimal_place_number__size_unit(bend_parameter.dimen.size_unit);
}

float
input_bend_test_parameters_support_span_updater(void)
{
    return size_to(bend_parameter.span, bend_parameter.dimen.size_unit);
}

void
input_bend_test_parameters_stop_when_displacement_handler(float ipt)
{
    bend_parameter.stop_condition.displacement =
        size_from(ipt, bend_parameter.dimen.size_unit);
}

const char *
input_bend_test_parameters_stop_when_displacement_unit_updater(void)
{
    return display_name_of__size_unit(bend_parameter.dimen.size_unit);
}

int
input_bend_test_parameters_stop_when_displacement_decimal_place_updater(void)
{
    return decimal_place_number__size_unit(bend_parameter.dimen.size_unit);
}

float
input_bend_test_parameters_stop_when_displacement_updater(void)
{
    return size_to(
        bend_parameter.stop_condition.displacement,
        bend_parameter.dimen.size_unit
    );
}

void
input_bend_test_parameters_stop_when_deformation_handler(float ipt)
{
    bend_parameter.stop_condition.deformation =
        size_from(ipt, bend_parameter.dimen.size_unit);
}

const char *
input_bend_test_parameters_stop_when_deformation_unit_updater(void)
{
    return display_name_of__size_unit(bend_parameter.dimen.size_unit);
}

int
input_bend_test_parameters_stop_when_deformation_decimal_place_updater(void)
{
    return decimal_place_number__size_unit(bend_parameter.dimen.size_unit);
}

float
input_bend_test_parameters_stop_when_deformation_updater(void)
{
    return size_to(
        bend_parameter.stop_condition.deformation,
        bend_parameter.dimen.size_unit
    );
}

void
input_bend_test_parameters_stop_when_force_handler(float ipt)
{
    bend_parameter.stop_condition.force =
        force_from(ipt, bend_parameter.dimen.force_unit);
}

const char *
input_bend_test_parameters_stop_when_force_unit_updater(void)
{
    return display_name_of__force_unit(bend_parameter.dimen.force_unit);
}

int
input_bend_test_parameters_stop_when_force_decimal_place_updater(void)
{
    return decimal_place_number__force_unit(bend_parameter.dimen.force_unit);
}

float
input_bend_test_parameters_stop_when_force_updater(void)
{
    return force_from(
        bend_parameter.stop_condition.force, bend_parameter.dimen.force_unit
    );
}

void
input_bend_test_parameters_force_dropping_at_fracture_handler(float ipt)
{
    bend_parameter.stop_condition.force_drop_percentage = ipt;
}

float
input_bend_test_parameters_force_dropping_at_fracture_updater(void)
{
    return bend_parameter.stop_condition.force_drop_percentage;
}

void
button_bend_test_parameters_calibration_handler(void)
{
    switch_to(PAGE_CALIBRATION_PASSWORD_INPUT);
}

void
input_bend_test_parameters_material_quality_handler(uint16_t ipt)
{
    bend_parameter.material = ipt;
}

uint16_t
input_bend_test_parameters_material_quality_updater(void)
{
    return bend_parameter.material;
}

void
button_bend_test_parameters_admin_handler(void)
{
    switch_to(PAGE_ADMIN_PASSWORD_INPUT);
    readRTC(&ui_state.time);
    send_RTC(&ui_state.time);
}

/************************ Peel Test Parameters ************************/
void
button_peel_test_parameters_return_handler(void)
{
    store_single(OF_PeelTestParam);
    switch_to(PAGE_TEST);
}

void
input_peel_test_parameters_force_unit_handler(uint16_t ipt)
{
    peel_parameter.dimen.force_unit = ipt;
    ui_state.is_consistent[PAGE_PEEL_TEST_PARAMETERS] = false;
}

uint16_t
input_peel_test_parameters_force_unit_updater(void)
{
    return peel_parameter.dimen.force_unit;
}

void
input_peel_test_parameters_take_the_negative_handler(uint16_t ipt)
{
    peel_parameter.dimen.take_negative = ipt;
}

uint16_t
input_peel_test_parameters_take_the_negative_updater(void)
{
    return peel_parameter.dimen.take_negative;
}

void
input_peel_test_parameters_size_unit_handler(uint16_t ipt)
{
    peel_parameter.dimen.size_unit = ipt;
    ui_state.is_consistent[PAGE_PEEL_TEST_PARAMETERS] = false;
}

uint16_t
input_peel_test_parameters_size_unit_updater(void)
{
    return peel_parameter.dimen.size_unit;
}

void
input_peel_test_parameters_direction_handler(uint16_t ipt)
{
    peel_parameter.motion.direction = ipt;
}

uint16_t
input_peel_test_parameters_direction_updater(void)
{
    return peel_parameter.motion.direction;
}

void
input_peel_test_parameters_speed_handler(float ipt)
{
    peel_parameter.motion.degree.speed =
        size_from(ipt, peel_parameter.dimen.size_unit);
}

const char *
input_peel_test_parameters_speed_unit_updater(void)
{
    widget_buffer[0] = '\0';
    sprintf(
        widget_buffer,
        "%s/min",
        display_name_of__size_unit(peel_parameter.dimen.size_unit)
    );
    return widget_buffer;
}
int
input_peel_test_parameters_speed_decimal_place_updater(void)
{
    return decimal_place_number__size_unit(peel_parameter.dimen.size_unit);
}

float
input_peel_test_parameters_speed_updater(void)
{
    return peel_parameter.motion.degree.speed;
}

void
input_peel_test_parameters_preload_handler(float ipt)
{
    peel_parameter.motion.preload =
        force_from(ipt, peel_parameter.dimen.force_unit);
}

const char *
input_peel_test_parameters_preload_unit_updater(void)
{
    return display_name_of__force_unit(peel_parameter.dimen.force_unit);
}

int
input_peel_test_parameters_preload_decimal_place_updater(void)
{
    return decimal_place_number__force_unit(peel_parameter.dimen.force_unit);
}

float
input_peel_test_parameters_preload_updater(void)
{
    return force_to(
        peel_parameter.motion.preload, peel_parameter.dimen.force_unit
    );
}

void
input_peel_test_parameters_reset_handler(uint16_t ipt)
{
    peel_parameter.motion.reposition = ipt;
}

uint16_t
input_peel_test_parameters_reset_updater(void)
{
    return peel_parameter.motion.reposition;
}

void
input_peel_test_parameters_field1_handler(float ipt)
{
    peel_parameter.length = size_from(ipt, peel_parameter.dimen.size_unit);
    peel_parameter.start = peel_parameter.length * 0.2;
    peel_parameter.end = peel_parameter.length * 0.8;
    ui_state.is_consistent[PAGE_PEEL_TEST_PARAMETERS] = false;
}

const char *
input_peel_test_parameters_field1_unit_updater(void)
{
    return display_name_of__size_unit(peel_parameter.dimen.size_unit);
}

int
input_peel_test_parameters_field1_decimal_place_updater(void)
{
    return decimal_place_number__force_unit(peel_parameter.dimen.size_unit);
}

float
input_peel_test_parameters_field1_updater(void)
{
    return size_to(peel_parameter.length, peel_parameter.dimen.size_unit);
}

void
input_peel_test_parameters_field2_handler(float ipt)
{
    peel_parameter.width = size_from(ipt, peel_parameter.dimen.size_unit);
}

const char *
input_peel_test_parameters_field2_unit_updater(void)
{
    return display_name_of__size_unit(peel_parameter.dimen.size_unit);
}

int
input_peel_test_parameters_field2_decimal_place_updater(void)
{
    return decimal_place_number__size_unit(peel_parameter.dimen.size_unit);
}

float
input_peel_test_parameters_field2_updater(void)
{
    return size_to(peel_parameter.width, peel_parameter.dimen.size_unit);
}

void
input_peel_test_parameters_stop_when_displacement_handler(float ipt)
{
    peel_parameter.stop_condition.displacement =
        size_from(ipt, peel_parameter.dimen.size_unit);
}

const char *
input_peel_test_parameters_stop_when_displacement_unit_updater(void)
{
    return display_name_of__size_unit(peel_parameter.dimen.size_unit);
}

int
input_peel_test_parameters_stop_when_displacement_decimal_place_updater(void)
{
    return decimal_place_number__size_unit(peel_parameter.dimen.size_unit);
}

float
input_peel_test_parameters_stop_when_displacement_updater(void)
{
    return size_to(
        peel_parameter.stop_condition.displacement,
        peel_parameter.dimen.size_unit
    );
}

void
input_peel_test_parameters_stop_when_force_handler(float ipt)
{
    peel_parameter.stop_condition.force =
        force_from(ipt, peel_parameter.dimen.force_unit);
}

const char *
input_peel_test_parameters_stop_when_force_unit_updater(void)
{
    return display_name_of__force_unit(peel_parameter.dimen.force_unit);
}

int
input_peel_test_parameters_stop_when_force_decimal_place_updater(void)
{
    return decimal_place_number__force_unit(peel_parameter.dimen.force_unit);
}

float
input_peel_test_parameters_stop_when_force_updater(void)
{
    return size_to(
        peel_parameter.stop_condition.force, peel_parameter.dimen.force_unit
    );
}

void
input_peel_test_parameters_from_handler(float ipt)
{
    peel_parameter.start = size_from(ipt, peel_parameter.dimen.size_unit);
}

const char *
input_peel_test_parameters_from_unit_updater(void)
{
    return display_name_of__size_unit(peel_parameter.dimen.size_unit);
}

int
input_peel_test_parameters_from_decimal_place_updater(void)
{
    return decimal_place_number__size_unit(peel_parameter.dimen.size_unit);
}

float
input_peel_test_parameters_from_updater(void)
{
    return size_to(peel_parameter.start, peel_parameter.dimen.size_unit);
}

void
input_peel_test_parameters_to_handler(float ipt)
{
    peel_parameter.end = size_from(ipt, peel_parameter.dimen.size_unit);
}

const char *
input_peel_test_parameters_to_unit_updater(void)
{
    return display_name_of__size_unit(peel_parameter.dimen.size_unit);
}

int
input_peel_test_parameters_to_decimal_place_updater(void)
{
    return decimal_place_number__size_unit(peel_parameter.dimen.size_unit);
}

float
input_peel_test_parameters_to_updater(void)
{
    return size_to(peel_parameter.end, peel_parameter.dimen.size_unit);
}
void
button_peel_test_parameters_calibration_handler(void)
{
    switch_to(PAGE_CALIBRATION_PASSWORD_INPUT);
}

void
button_peel_test_parameters_admin_handler(void)
{
    switch_to(PAGE_ADMIN_PASSWORD_INPUT);
    readRTC(&ui_state.time);
    send_RTC(&ui_state.time);
}

/************************ Creep Test Parameters ************************/
void
button_creep_test_parameters_return_handler(void)
{
    store_single(OF_CreepTestParam);
    switch_to(PAGE_TEST);
}

void
input_creep_test_parameters_force_unit_handler(uint16_t ipt)
{
    creep_parameter.dimen.force_unit = ipt;
    ui_state.is_consistent[PAGE_CREEP_TEST_PARAMETERS] = false;
}

uint16_t
input_creep_test_parameters_force_unit_updater(void)
{
    return creep_parameter.dimen.force_unit;
}

void
input_creep_test_parameters_take_the_negative_handler(uint16_t ipt)
{
    creep_parameter.dimen.take_negative = ipt;
}

uint16_t
input_creep_test_parameters_take_the_negative_updater(void)
{
    return creep_parameter.dimen.take_negative;
}

void
input_creep_test_parameters_size_unit_handler(uint16_t ipt)
{
    creep_parameter.dimen.size_unit = ipt;
    ui_state.is_consistent[PAGE_CREEP_TEST_PARAMETERS] = false;
}

uint16_t
input_creep_test_parameters_size_unit_updater(void)
{
    return creep_parameter.dimen.size_unit;
}

void
input_creep_test_parameters_direction_handler(uint16_t ipt)
{
    creep_parameter.motion.direction = ipt;
}

uint16_t
input_creep_test_parameters_direction_updater(void)
{
    return creep_parameter.motion.direction;
}

void
input_creep_test_parameters_reset_handler(uint16_t ipt)
{
    creep_parameter.motion.reposition = ipt;
}

uint16_t
input_creep_test_parameters_reset_updater(void)
{
    return creep_parameter.motion.reposition;
}

void
input_creep_test_parameters_load_handler(float ipt)
{
    creep_parameter.motion.degree.load =
        force_from(ipt, creep_parameter.dimen.force_unit);
    creep_parameter.motion.preload = creep_parameter.motion.degree.load / 4;
}

const char *
input_creep_test_parameters_load_unit_updater(void)
{
    return display_name_of__force_unit(creep_parameter.dimen.force_unit);
}

int
input_creep_test_parameters_load_decimal_place_updater(void)
{
    return decimal_place_number__force_unit(creep_parameter.dimen.force_unit);
}

float
input_creep_test_parameters_load_updater(void)
{
    return force_to(
        creep_parameter.motion.degree.load, creep_parameter.dimen.force_unit
    );
}

void
input_creep_test_parameters_test_time_handler(float ipt)
{
    creep_parameter.stop_time = ipt;
}

const char *
input_creep_test_parameters_test_time_unit_updater(void)
{
    return "s";
}

int
input_creep_test_parameters_test_time_decimal_place_updater(void)
{
    return 0;
}

float
input_creep_test_parameters_test_time_updater(void)
{
    return creep_parameter.stop_time;
}

void
input_creep_test_parameters_force_dropping_at_fracture_handler(float ipt)
{
    creep_parameter.force_drop_percentage = ipt;
}

float
input_creep_test_parameters_force_dropping_at_fracture_updater(void)
{
    return creep_parameter.force_drop_percentage;
}

void 
input_creep_test_parameters_mode_handler(uint16_t ipt)
{

}
uint16_t 
input_creep_test_parameters_mode_updater(void)
{
    return 1;
}

void
button_creep_test_parameters_calibration_handler(void)
{
    store_single(OF_CreepTestParam);
    switch_to(PAGE_CALIBRATION_PASSWORD_INPUT);
}

void
input_creep_test_parameters_material_quality_handler(uint16_t ipt)
{
    creep_parameter.material = ipt;
}

uint16_t
input_creep_test_parameters_material_quality_updater(void)
{
    return creep_parameter.material;
}

void
button_creep_test_parameters_admin_handler(void)
{
    switch_to(PAGE_ADMIN_PASSWORD_INPUT);
    readRTC(&ui_state.time);
    send_RTC(&ui_state.time);
}

/************************ Calibration Password Input ************************/
void
button_calibration_password_input_return_handler(void)
{
    ui_state.calibration_password_page_state.password = 0;
    switch_to(ui_state.previous_page);
}

void
input_calibration_password_input_password_handler(int32_t ipt)
{
    ui_state.calibration_password_page_state.password = ipt;
}

int32_t
input_calibration_password_input_password_updater(void)
{
    return ui_state.calibration_password_page_state.password;
}

void
button_calibration_password_input_confirm_handler(void)
{
    if (ui_state.calibration_password_page_state.password == 1234) {
        ui_state.calibration_password_page_state.password = 0;
        switch_to(PAGE_CALIBRATION);
    }
}

/**************************** Calibration  Input ****************************/
void
button_calibration_return_handler(void)
{
    if (ui_state.calibration_page_state.current_speed_index != 0) {
        return;
    }
    store_single(OF_ForceSensorCaliParam);
    switch_to(PAGE_TEST);
}

void
button_calibration_confirm_handler(void)
{
    two_point_calibration();
    ui_state.is_consistent[PAGE_CALIBRATION] = false;
}

void
button_calibration_intercept_zero_handler()
{
    force_sensor.adc_lower_quick = machine_state.force;
    update_input(INPUT_CALIBRATION_ZERO_POINT);
}

void
button_calibration_intercept_half_range_handler()
{
    force_sensor.adc_higher_quick = machine_state.force;
    update_input(INPUT_CALIBRATION_HALF_RANGE_POINT);
}

void
button_calibration_intercept0_handler(void)
{
    force_sensor.adc[0] = machine_state.force;
    update_input(INPUT_CALIBRATION_MULTIPLE_POINT0);
}

void
button_calibration_intercept1_handler(void)
{
    force_sensor.adc[1] = machine_state.force;
    update_input(INPUT_CALIBRATION_MULTIPLE_POINT1);
}

void
button_calibration_intercept2_handler(void)
{
    force_sensor.adc[2] = machine_state.force;
    update_input(INPUT_CALIBRATION_MULTIPLE_POINT2);
}

void
button_calibration_intercept3_handler(void)
{
    force_sensor.adc[3] = machine_state.force;
    update_input(INPUT_CALIBRATION_MULTIPLE_POINT3);
}

void
button_calibration_intercept4_handler(void)
{
    force_sensor.adc[4] = machine_state.force;
    update_input(INPUT_CALIBRATION_MULTIPLE_POINT4);
}

void
button_calibration_intercept5_handler(void)
{
    force_sensor.adc[5] = machine_state.force;
    update_input(INPUT_CALIBRATION_MULTIPLE_POINT5);
}

void
input_calibration_force0_handler(float ipt)
{
    force_sensor.force[0] = ipt;
}

const char *
input_calibration_force0_unit_updater(void)
{
    widget_buffer[0] = '\0';
    return widget_buffer;
}

int
input_calibration_force0_decimal_place_updater(void)
{
    return decimal_place_number__force_unit(N);
}

float
input_calibration_force0_updater(void)
{
    return force_sensor.force[0];
}

void
input_calibration_force1_handler(float ipt)
{
    force_sensor.force[1] = ipt;
}

const char *
input_calibration_force1_unit_updater(void)
{
    widget_buffer[0] = '\0';
    return widget_buffer;
}

int
input_calibration_force1_decimal_place_updater(void)
{
    return decimal_place_number__force_unit(N);
}

float
input_calibration_force1_updater(void)
{
    return force_sensor.force[1];
}

void
input_calibration_force2_handler(float ipt)
{
    force_sensor.force[2] = ipt;
}

const char *
input_calibration_force2_unit_updater(void)
{
    widget_buffer[0] = '\0';
    return widget_buffer;
}

int
input_calibration_force2_decimal_place_updater(void)
{
    return decimal_place_number__force_unit(N);
}

float
input_calibration_force2_updater(void)
{
    return force_sensor.force[2];
}

void
input_calibration_force3_handler(float ipt)
{
    force_sensor.force[3] = ipt;
}

const char *
input_calibration_force3_unit_updater(void)
{
    widget_buffer[0] = '\0';
    return widget_buffer;
}

int
input_calibration_force3_decimal_place_updater(void)
{
    return decimal_place_number__force_unit(N);
}

float
input_calibration_force3_updater(void)
{
    return force_sensor.force[3];
}
void
input_calibration_force4_handler(float ipt)
{
    force_sensor.force[4] = ipt;
}

const char *
input_calibration_force4_unit_updater(void)
{
    widget_buffer[0] = '\0';
    return widget_buffer;
}

int
input_calibration_force4_decimal_place_updater(void)
{
    return decimal_place_number__force_unit(N);
}

float
input_calibration_force4_updater(void)
{
    return force_sensor.force[4];
}

void
input_calibration_force5_handler(float ipt)
{
    force_sensor.force[5] = ipt;
}

const char *
input_calibration_force5_unit_updater(void)
{
    widget_buffer[0] = '\0';
    return widget_buffer;
}

int
input_calibration_force5_decimal_place_updater(void)
{
    return decimal_place_number__force_unit(N);
}

float
input_calibration_force5_updater(void)
{
    return force_sensor.force[5];
}

void
input_calibration_force_zero_handler(float ipt)
{
    force_sensor.force_lower_quick = ipt;
}

float
input_calibration_force_zero_updater(void)
{
    return force_sensor.force_lower_quick;
}

const char *
input_calibration_force_zero_unit_updater(void)
{
    widget_buffer[0] = '\0';
    return widget_buffer;
}

int
input_calibration_force_zero_decimal_place_updater(void)
{
    return decimal_place_number__force_unit(N);
}

void
input_calibration_force_half_range_handler(float ipt)
{
    force_sensor.force_higher_quick = ipt;
}

float
input_calibration_force_half_range_updater(void)
{
    return force_sensor.force_higher_quick;
}

const char *
input_calibration_force_half_range_unit_updater(void)
{
    widget_buffer[0] = '\0';
    return widget_buffer;
}

int
input_calibration_force_half_range_decimal_place_updater(void)
{
    return decimal_place_number__force_unit(N);
}

void
input_calibration_multiple_point0_handler(int32_t ipt)
{
    force_sensor.adc[0] = ipt;
}

int32_t
input_calibration_multiple_point0_updater(void)
{
    return force_sensor.adc[0];
}

void
input_calibration_multiple_point1_handler(int32_t ipt)
{
    force_sensor.adc[1] = ipt;
}

int32_t
input_calibration_multiple_point1_updater(void)
{
    return force_sensor.adc[1];
}

void
input_calibration_multiple_point2_handler(int32_t ipt)
{
    force_sensor.adc[2] = ipt;
}

int32_t
input_calibration_multiple_point2_updater(void)
{
    return force_sensor.adc[2];
}

void
input_calibration_multiple_point3_handler(int32_t ipt)
{
    force_sensor.adc[3] = ipt;
}

int32_t
input_calibration_multiple_point3_updater(void)
{
    return force_sensor.adc[3];
}

void
input_calibration_multiple_point4_handler(int32_t ipt)
{
    force_sensor.adc[4] = ipt;
}

int32_t
input_calibration_multiple_point4_updater(void)
{
    return force_sensor.adc[4];
}

void
input_calibration_multiple_point5_handler(int32_t ipt)
{
    force_sensor.adc[5] = ipt;
}

int32_t
input_calibration_multiple_point5_updater(void)
{
    return force_sensor.adc[5];
}

const char *
label_calibration_speed_updater(void)
{
    float v = 0;
    if (ui_state.calibration_page_state.current_speed_index != 0) {
        v = SIGN(ui_state.calibration_page_state.current_speed_index)
            * preset_speeds
                [abs(ui_state.calibration_page_state.current_speed_index) - 1];
    }
    sprintf(widget_buffer, "%.0f mm/min", v);
    return widget_buffer;
}

const char *
label_calibration_adc_updater(void)
{
    sprintf(widget_buffer, "%ld", machine_state.force);
    return widget_buffer;
}

const char *
label_calibration_force_updater(void)
{
    float f = to_force(machine_state.force);
    sprintf(widget_buffer, "%.2f N", f);
    return widget_buffer;
}

void
input_calibration_max_force_handler(int32_t ipt)
{
    force_sensor.range = (float)ipt;
}

int32_t
input_calibration_max_force_updater(void)
{
    return (int32_t)force_sensor.range;
}

void
button_calibration_up_handler(void)
{
    if (ui_state.calibration_page_state.current_speed_index + 1
        <= PRESET_SPEED_NUMBER) {
        ++ui_state.calibration_page_state.current_speed_index;
        set_preset_speed(ui_state.calibration_page_state.current_speed_index);
    }
}

void
button_calibration_down_handler(void)
{
    if (ui_state.calibration_page_state.current_speed_index - 1
        >= -PRESET_SPEED_NUMBER) {
        --ui_state.calibration_page_state.current_speed_index;
        set_preset_speed(ui_state.calibration_page_state.current_speed_index);
    }
}

void
button_calibration_stop_handler(void)
{
    ui_state.calibration_page_state.current_speed_index = 0;
    set_preset_speed(ui_state.calibration_page_state.current_speed_index);
}

void
input_calibration_zero_point_handler(int32_t ipt)
{
    force_sensor.adc_lower_quick = ipt;
}

int32_t
input_calibration_zero_point_updater(void)
{
    return force_sensor.adc_lower_quick;
}

void
input_calibration_half_range_point_handler(int32_t ipt)
{
    force_sensor.adc_higher_quick = ipt;
}

int32_t
input_calibration_half_range_point_updater(void)
{
    return force_sensor.adc_higher_quick;
}

/************************ Amdin Password Input ************************/

void
button_admin_password_input_return_handler(void)
{
    switch_to(ui_state.previous_page);
    ui_state.admin_password_page_state.password = 0;
    ui_state.admin_password_page_state.USB_test = false;
    update_page(PAGE_ADMIN_PASSWORD_INPUT);
}

void
button_admin_password_input_confirm_handler(void)
{
    if (ui_state.admin_password_page_state.password == 1234) {
        ui_state.admin_password_page_state.USB_test = true;
        update_page(PAGE_ADMIN_PASSWORD_INPUT);
    } else {
        ui_state.admin_password_page_state.USB_test = false;
        update_page(PAGE_ADMIN_PASSWORD_INPUT);
    }
}

void
input_admin_password_input_password_handler(int32_t ipt)
{
    ui_state.admin_password_page_state.password = ipt;
}

int32_t
input_admin_password_input_password_updater(void)
{
    return ui_state.admin_password_page_state.password;
}

const char *
label_admin_password_input_usb_test_updater(void)
{
    widget_buffer[0] = '\0';
    if (ui_state.admin_password_page_state.USB_test) {
        sprintf(
            widget_buffer,
            get_text(ui_state.language, WORD_USB_DEBUGGING_IS_ACTIVATED)
        );
    }
    return widget_buffer;
}

const char *
label_admin_password_input_overload_times_updater()
{
    widget_buffer[0] = '\0';
    if (machine_param.overload_times != 0) {
        sprintf(
            widget_buffer,
            "%s: %d",
            get_text(ui_state.language, WORD_OVERLOAD_TIMES),
            machine_param.overload_times
        );
    }
    return widget_buffer;
}

void
input_admin_password_input_year_handler(int32_t ipt)
{
    ui_state.time.year = ipt;
    if (ui_state.time.month == 2) {
        if (ui_state.time.year % 4 != 0 && ui_state.time.date > 28) {
            ui_state.time.date = 28;
        } else if (((ui_state.time.year % 4 == 0
                     && ui_state.time.year % 400 != 0)
                    || ui_state.time.year % 400 == 0)
                   && ui_state.time.date > 29) {
            ui_state.time.date = 29;
        }
    }
    writeRTC(&ui_state.time);
    readRTC(&ui_state.time);
    send_RTC(&ui_state.time);
}

int32_t
input_admin_password_input_year_updater(void)
{
    return ui_state.time.year;
}

void
input_admin_password_input_month_handler(int32_t ipt)
{
    if (ipt <= 12) {
        ui_state.time.month = ipt;
    }
    switch (ipt) {
    case 4:
    case 6:
    case 9:
    case 11:
        if (ui_state.time.date > 30) {
            ui_state.time.date = 30;
        }
        break;
    case 2:
        if (ui_state.time.year % 4 != 0 && ui_state.time.date > 28) {
            ui_state.time.date = 28;
        } else if (((ui_state.time.year % 4 == 0
                     && ui_state.time.year % 400 != 0)
                    || ui_state.time.year % 400 == 0)
                   && ui_state.time.date > 29) {
            ui_state.time.date = 29;
        }

    default:
        break;
    }
    writeRTC(&ui_state.time);
    readRTC(&ui_state.time);
    send_RTC(&ui_state.time);
}

int32_t
input_admin_password_input_month_updater(void)
{
    return ui_state.time.month;
}

void
input_admin_password_input_date_handler(int32_t ipt)
{
    switch (ui_state.time.month) {
    case 1:
    case 3:
    case 5:
    case 7:
    case 8:
    case 10:
    case 12:
        if (ipt <= 31) {
            ui_state.time.date = ipt;
        }
        break;
    case 4:
    case 6:
    case 9:
    case 11:
        if (ipt <= 30) {
            ui_state.time.date = ipt;
        }
    default:
        if ((ui_state.time.year % 4 == 0 && ui_state.time.year % 400 != 0)
            || ui_state.time.year % 400 == 0) {
            if (ipt <= 29) {
                ui_state.time.date = ipt;
            }
        } else {
            if (ipt <= 28) {
                ui_state.time.date = ipt;
            }
        }

        break;
    }
    writeRTC(&ui_state.time);
    readRTC(&ui_state.time);
    send_RTC(&ui_state.time);
}

int32_t
input_admin_password_input_date_updater(void)
{
    return ui_state.time.date;
}

void
input_admin_password_input_hour_handler(int32_t ipt)
{
    if (ipt < 24) {
        ui_state.time.hour = ipt;
        writeRTC(&ui_state.time);
        readRTC(&ui_state.time);
        send_RTC(&ui_state.time);
    }
}

int32_t
input_admin_password_input_hour_updater(void)
{
    return ui_state.time.hour;
}

void
input_admin_password_input_minute_handler(int32_t ipt)
{
    if (ipt < 60) {
        ui_state.time.minute = ipt;
        writeRTC(&ui_state.time);
        readRTC(&ui_state.time);
        send_RTC(&ui_state.time);
    }
}

int32_t
input_admin_password_input_minute_updater(void)
{
    return ui_state.time.minute;
}

/************************ Query Page ************************/

void
button_query_return_handler(void)
{
    switch_to(PAGE_TEST);
}

void
button_query_delete_handler(void)
{
    if (ui_state.query_page_state.current_report_index == 0) {
        return;
    }

    if (ui_state.query_page_state.checking_summary) {
        return;
    }

    uint8_t n_i, to_i;
    int r_n, n_n;

    to_i = 0;

    n_i = next_report(ui_state.query_page_state.current_report_index);

    r_n = report_number_of(ui_state.query_page_state.current_report_index);
    n_n = report_number_of(n_i);

    if (n_n == r_n + 1) {
        to_i = n_i;
    } else {
        if (r_n == 1) {
            to_i = 0;
        } else {
            to_i =
                previous_report(ui_state.query_page_state.current_report_index
                );
        }
    }

    remove_report(ui_state.query_page_state.current_report_index);
    ui_state.query_page_state.current_report_index = to_i;

    ui_state.is_consistent[PAGE_QUERY] = false;
}

void
button_query_print_handler(void)
{
    if (ui_state.query_page_state.current_report_index) {
        switch (ui_state.test_page_state.chosen_test_type) {
        case TensileTest:

            if (ui_state.query_page_state.checking_summary) {
                PrintTensileSummaryResult(
                    ui_state.language,
                    ui_state.query_page_state.current_report_index
                );
                return;
            }

            PrintTensileTestResult(
                ui_state.language,
                ui_state.query_page_state.current_report_index
            );
            break;

        case CompressTest:

            if (ui_state.query_page_state.checking_summary) {
                PrintCompressSummaryResult(
                    ui_state.language,
                    ui_state.query_page_state.current_report_index
                );
                return;
            }

            PrintCompressTestResult(
                ui_state.language,
                ui_state.query_page_state.current_report_index
            );
            break;

        case BendTest:

            if (ui_state.query_page_state.checking_summary) {
                PrintBendSummaryResult(
                    ui_state.language,
                    ui_state.query_page_state.current_report_index
                );
                return;
            }

            PrintBendTestResult(
                ui_state.language,
                ui_state.query_page_state.current_report_index
            );
            break;

        case PeelTest:

            if (ui_state.query_page_state.checking_summary) {
                PrintPeelSummaryResult(
                    ui_state.language,
                    ui_state.query_page_state.current_report_index
                );
                return;
            }

            PrintPeelTestResult(
                ui_state.language,
                ui_state.query_page_state.current_report_index
            );
            break;
        case CreepTest:

            if (ui_state.query_page_state.checking_summary) {
                PrintCreepSummaryResult(
                    ui_state.language,
                    ui_state.query_page_state.current_report_index
                );
                return;
            }

            PrintCreepTestResult(
                ui_state.language,
                ui_state.query_page_state.current_report_index
            );
            break;

        default:
            break;
        }
    }
}

#define QUERY_TABLE_ROW 18

#define TENSILE_RESULT_NUMBER 6
#define COMPRESS_RESULT_NUMBER 5
#define BEND_RESULT_NUMBER 5
#define PEEL_RESULT_NUMBER 4
#define CREEP_RESULT_NUMBER 3

#define TENSILE_SUMMARY_NUMBER 4
#define COMPRESS_SUMMARY_NUMBER 4
#define BEND_SUMMARY_NUMBER 4
#define PEEL_SUMMARY_NUMBER 3
#define CREEP_SUMMARY_NUMBER 3

static TestReport report_showing;

WORD int
row_report_number(int row, int result_number)
{
    int per_page, r_n, n, g_n;

    per_page = (QUERY_TABLE_ROW + 1) / (result_number + 1);
    n = row / (result_number + 1);
    r_n = report_number_of(ui_state.query_page_state.current_report_index);
    if (r_n == 0) {
        return 1;
    }
    g_n = (r_n - 1) / per_page;

    return g_n * per_page + n + 1;
}

void
button_query_previous_group_handler(void)
{
    uint8_t to_idx = 0;
    if (ui_state.query_page_state.current_report_index == 0) {
        to_idx = latest_report(ui_state.test_page_state.chosen_test_type);
    } else {
        to_idx =
            previous_group(ui_state.query_page_state.current_report_index);
    }
    if (to_idx != 0) {
        ui_state.query_page_state.current_report_index = to_idx;
        ui_state.query_page_state.checking_summary = true;
        ui_state.is_consistent[PAGE_QUERY] = false;
    }
}

void
button_query_next_group_handler(void)
{
    if (ui_state.query_page_state.current_report_index == 0) {
        return;
    }

    uint8_t to_idx = 0;
    to_idx = next_group(ui_state.query_page_state.current_report_index);

    if (to_idx != 0) {
        ui_state.query_page_state.current_report_index = to_idx;
        ui_state.query_page_state.checking_summary = true;
        ui_state.is_consistent[PAGE_QUERY] = false;
    }
}

void
button_query_previous_handler(void)
{
    if (ui_state.query_page_state.checking_summary) {
        ui_state.query_page_state.checking_summary = false;
        ui_state.is_consistent[PAGE_QUERY] = false;
        return;
    }
    uint8_t pre;
    pre = previous_report(ui_state.query_page_state.current_report_index);
    if (pre != 0) {
        ui_state.query_page_state.current_report_index = pre;
    }
    ui_state.is_consistent[PAGE_QUERY] = false;
}

void
button_query_next_handler(void)
{
    uint8_t ne;
    ne = next_report(ui_state.query_page_state.current_report_index);

    if (label_of(ne)
            != label_of(ui_state.query_page_state.current_report_index)
        && !ui_state.query_page_state.checking_summary) {
        ui_state.query_page_state.checking_summary = true;
        ui_state.is_consistent[PAGE_QUERY] = false;
        return;
    }

    if (ne != 0) {
        if (ui_state.query_page_state.checking_summary) {
            ui_state.query_page_state.checking_summary = false;
        }
        ui_state.query_page_state.current_report_index = ne;
    }
    ui_state.is_consistent[PAGE_QUERY] = false;
}

static bool
skip_empty_this_line(int result_number, int row)
{
    if (row % (result_number + 1) == result_number) {
        return true;
    }
    do {
        int last_number, row_number;

        last_number = number_report_in_group(
            ui_state.query_page_state.current_report_index
        );
        row_number = row_report_number(row, result_number);
        if (row_number > last_number) {
            return true;
        }
    } while (0);
    return false;
}

static void
print_specimen_number(int row, int result_number)
{
    int r_n, row_report;

    r_n = report_number_of(ui_state.query_page_state.current_report_index);
    row_report = row_report_number(row, result_number);

    do { /* cache test report */
        int _r_n = r_n;
        int idx = ui_state.query_page_state.current_report_index;

        while (_r_n < row_report) {
            idx = next_report(idx);
            ++_r_n;
        }
        while (_r_n > row_report) {
            idx = previous_report(idx);
            --_r_n;
        }
        get_report(idx, &report_showing);
    } while (0);

    if (row_report == r_n) {
        sprintf(widget_buffer, "-> %d", r_n);
    } else {
        sprintf(widget_buffer, "%d", row_report);
    }
}

static void
prepare_summary(int row, int col)
{
    if (row == 0 && col == 0) {
        get_report(
            ui_state.query_page_state.current_report_index, &report_showing
        );
        sprintf(widget_buffer, "->");
        return;
    }
    if (row == 0) {
        switch (col) {
        case 1:
            sprintf(
                widget_buffer,
                "%s",
                get_text(ui_state.language, WORD_SPECIMEN_NUMBER)
            );
            break;
        case 2:
            sprintf(
                widget_buffer,
                "%d",
                number_report_in_group(
                    ui_state.query_page_state.current_report_index
                )
            );
            break;
        default:
        }
        return;
    }
}

SENTENCE
show_tensile_summary_report(int row, int col)
{
    if (row < 2) {
        prepare_summary(row, col);
        return;
    }

    int data, type;
    data = (row - 2) / 4;
    type = (row - 2) % 4 - 1;

    if (data + 1 > sizeof(TensileTestResult) / sizeof(float)) {
        return;
    }

    switch (col) {
    case 1:
        if (type < 0) {
            switch (data) {
            case 0:
                sprintf(
                    widget_buffer, "%s", get_text(ui_state.language, WORD_FM)
                );
                break;
            case 1:
                sprintf(
                    widget_buffer, "%s", get_text(ui_state.language, WORD_RM)
                );
                break;
            case 2:
                sprintf(
                    widget_buffer,
                    "%s",
                    get_text(ui_state.language, WORD_DEFORMATION)
                );
                break;
            case 3:
                sprintf(
                    widget_buffer, "%s", get_text(ui_state.language, WORD_A)
                );
                break;
            }
        } else {
            switch (type) {
            case 0:
                sprintf(
                    widget_buffer,
                    "%s",
                    get_text(ui_state.language, WORD_MAXIMUM)
                );
                break;
            case 1:
                sprintf(
                    widget_buffer,
                    "%s",
                    get_text(ui_state.language, WORD_MINIMUM)
                );
                break;
            case 2:
                sprintf(
                    widget_buffer,
                    "%s",
                    get_text(ui_state.language, WORD_AVERAGE)
                );
                break;
            }
        }
        break;
    case 2:
        if (type < 0) {
            break;
        }
        do {
            Summary *smr_r;
            smr_r = get_summary(
                ui_state.query_page_state.current_report_index, data
            );

            switch (data) {
            case 0:
                switch (type) {
                case 0:
                    print_force(
                        widget_buffer,
                        smr_r->maxv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                case 1:
                    print_force(
                        widget_buffer,
                        smr_r->minv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                case 2:
                    print_force(
                        widget_buffer,
                        smr_r->avgv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                }
                break;
            case 1:
                switch (type) {
                case 0:
                    print_stress(widget_buffer, smr_r->maxv);
                    break;
                case 1:
                    print_stress(widget_buffer, smr_r->minv);
                    break;
                case 2:
                    print_stress(widget_buffer, smr_r->avgv);
                    break;
                }
                break;
            case 2:
                switch (type) {
                case 0:
                    print_size(
                        widget_buffer,
                        smr_r->maxv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                case 1:
                    print_size(
                        widget_buffer,
                        smr_r->minv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                case 2:
                    print_size(
                        widget_buffer,
                        smr_r->avgv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                }
                break;
            case 3:
                switch (type) {
                case 0:
                    print_percentage(widget_buffer, smr_r->maxv);
                    break;
                case 1:
                    print_percentage(widget_buffer, smr_r->minv);
                    break;
                case 2:
                    print_percentage(widget_buffer, smr_r->avgv);
                    break;
                }
                break;
            }
        } while (0);
        break;
    default:
    }
}

SENTENCE
show_tensile_test_report(int row, int col)
{
    widget_buffer[0] = '\0';
    if (ui_state.query_page_state.current_report_index == 0) {
        return;
    }
    if (ui_state.query_page_state.checking_summary) {
        show_tensile_summary_report(row, col);
        return;
    }
    if (skip_empty_this_line(TENSILE_RESULT_NUMBER, row)) {
        return;
    }
    switch (col) {
    case 0:
        if (row % (TENSILE_RESULT_NUMBER + 1) == 0) {
            print_specimen_number(row, TENSILE_RESULT_NUMBER);
        }
        break;
    case 1:
        switch (row % (TENSILE_RESULT_NUMBER + 1)) {
        case 0:
            sprintf(widget_buffer, "%s", get_text(ui_state.language, WORD_FM));
            break;
        case 1:
            sprintf(widget_buffer, "%s", get_text(ui_state.language, WORD_RM));
            break;
        case 2:
            sprintf(
                widget_buffer,
                "%s",
                get_text(ui_state.language, WORD_DEFORMATION)
            );
            break;
        case 3:
            sprintf(widget_buffer, "%s", get_text(ui_state.language, WORD_A));
            break;
        case 4:
            sprintf(
                widget_buffer, "%s", get_text(ui_state.language, WORD_CSA)
            );
            break;
        case 5:
            sprintf(widget_buffer, "%s", get_text(ui_state.language, WORD_RE));
            break;
        default:
        }
        break;
    case 2:
        switch (row % (TENSILE_RESULT_NUMBER + 1)) {
        case 0:
            print_force(
                widget_buffer,
                report_showing.result.tensile.Fm,
                dimen_parameter_of(&report_showing)
            );
            break;
        case 1:
            print_stress(widget_buffer, report_showing.result.tensile.Rm);
            break;
        case 2:
            print_size(
                widget_buffer,
                report_showing.result.tensile.dfm,
                dimen_parameter_of(&report_showing)
            );
            break;
        case 3:
            print_percentage(widget_buffer, report_showing.result.tensile.A);
            break;
        case 4:
            print_area(
                widget_buffer,
                cross_sectional_area(&report_showing),
                dimen_parameter_of(&report_showing)
            );
            break;
        case 5:
            print_stress(widget_buffer, report_showing.result.tensile.Re);
            break;
        default:
        }
        break;
    default:
    }
}

SENTENCE
show_compress_summary_report(int row, int col)
{
    if (row < 2) {
        prepare_summary(row, col);
        return;
    }

    int data, type;
    data = (row - 2) / 4;
    type = (row - 2) % 4 - 1;

    if (data + 1 > sizeof(CompressTestResult) / sizeof(float)) {
        return;
    }

    switch (col) {
    case 1:
        if (type < 0) {
            switch (data) {
            case 0:
                sprintf(
                    widget_buffer, "%s", get_text(ui_state.language, WORD_FM)
                );
                break;
            case 1:
                sprintf(
                    widget_buffer,
                    "%s",
                    get_text(ui_state.language, WORD_C_STRENGTH)
                );
                break;
            case 2:
                sprintf(
                    widget_buffer,
                    "%s",
                    get_text(ui_state.language, WORD_DEFORMATION)
                );
                break;
            case 3:
                sprintf(
                    widget_buffer,
                    "%s",
                    get_text(ui_state.language, WORD_RU_STRAIN)
                );
                break;
            }
        } else {
            switch (type) {
            case 0:
                sprintf(
                    widget_buffer,
                    "%s",
                    get_text(ui_state.language, WORD_MAXIMUM)
                );
                break;
            case 1:
                sprintf(
                    widget_buffer,
                    "%s",
                    get_text(ui_state.language, WORD_MINIMUM)
                );
                break;
            case 2:
                sprintf(
                    widget_buffer,
                    "%s",
                    get_text(ui_state.language, WORD_AVERAGE)
                );
                break;
            }
        }
        break;
    case 2:
        if (type < 0) {
            break;
        }
        do {
            Summary *smr_r;
            smr_r = get_summary(
                ui_state.query_page_state.current_report_index, data
            );

            switch (data) {
            case 0:
                switch (type) {
                case 0:
                    print_force(
                        widget_buffer,
                        smr_r->maxv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                case 1:
                    print_force(
                        widget_buffer,
                        smr_r->minv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                case 2:
                    print_force(
                        widget_buffer,
                        smr_r->avgv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                }
                break;
            case 1:
                switch (type) {
                case 0:
                    print_stress(widget_buffer, smr_r->maxv);
                    break;
                case 1:
                    print_stress(widget_buffer, smr_r->minv);
                    break;
                case 2:
                    print_stress(widget_buffer, smr_r->avgv);
                    break;
                }
                break;
            case 2:
                switch (type) {
                case 0:
                    print_size(
                        widget_buffer,
                        smr_r->maxv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                case 1:
                    print_size(
                        widget_buffer,
                        smr_r->minv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                case 2:
                    print_size(
                        widget_buffer,
                        smr_r->avgv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                }
                break;
            case 3:
                switch (type) {
                case 0:
                    print_percentage(widget_buffer, smr_r->maxv);
                    break;
                case 1:
                    print_percentage(widget_buffer, smr_r->minv);
                    break;
                case 2:
                    print_percentage(widget_buffer, smr_r->avgv);
                    break;
                }
                break;
            }
        } while (0);
        break;
    default:
    }
}

SENTENCE
show_compress_test_report(int row, int col)
{
    widget_buffer[0] = '\0';
    if (ui_state.query_page_state.current_report_index == 0) {
        return;
    }
    if (ui_state.query_page_state.checking_summary) {
        show_compress_summary_report(row, col);
        return;
    }
    if (skip_empty_this_line(COMPRESS_RESULT_NUMBER, row)) {
        return;
    }
    switch (col) {
    case 0:
        if (row % (COMPRESS_RESULT_NUMBER + 1) == 0) {
            print_specimen_number(row, COMPRESS_RESULT_NUMBER);
        }
        break;
    case 1:
        switch (row % (COMPRESS_RESULT_NUMBER + 1)) {
        case 0:
            sprintf(widget_buffer, "%s", get_text(ui_state.language, WORD_FM));
            break;
        case 1:
            sprintf(
                widget_buffer,
                "%s",
                get_text(ui_state.language, WORD_C_STRENGTH)
            );
            break;
        case 2:
            sprintf(
                widget_buffer,
                "%s",
                get_text(ui_state.language, WORD_DEFORMATION)
            );
            break;
        case 3:
            sprintf(
                widget_buffer,
                "%s",
                get_text(ui_state.language, WORD_RU_STRAIN)
            );
            break;
        case 4:
            sprintf(
                widget_buffer, "%s", get_text(ui_state.language, WORD_CSA)
            );
            break;
        default:
        }
        break;
    case 2:
        switch (row % (COMPRESS_RESULT_NUMBER + 1)) {
        case 0:
            print_force(
                widget_buffer,
                report_showing.result.compress.Fm,
                dimen_parameter_of(&report_showing)
            );
            break;
        case 1:
            print_stress(
                widget_buffer, report_showing.result.compress.Sigma_M
            );
            break;
        case 2:
            print_size(
                widget_buffer,
                report_showing.result.compress.dfm,
                dimen_parameter_of(&report_showing)
            );
            break;
        case 3:
            print_percentage(
                widget_buffer, report_showing.result.compress.Epsilon_cB
            );
            break;
        case 4:
            print_area(
                widget_buffer,
                cross_sectional_area(&report_showing),
                dimen_parameter_of(&report_showing)
            );
            break;
        default:
        }
        break;
    default:
    }
}

SENTENCE
show_bend_summary_report(int row, int col)
{
    if (row < 2) {
        prepare_summary(row, col);
        return;
    }

    int data, type;
    data = (row - 2) / 4;
    type = (row - 2) % 4 - 1;

    if (data + 1 > sizeof(BendTestResult) / sizeof(float)) {
        return;
    }

    switch (col) {
    case 1:
        if (type < 0) {
            switch (data) {
            case 0:
                sprintf(
                    widget_buffer, "%s", get_text(ui_state.language, WORD_FM)
                );
                break;
            case 1:
                sprintf(
                    widget_buffer,
                    "%s",
                    get_text(ui_state.language, WORD_F_STRENGTH)
                );
                break;
            case 2:
                sprintf(
                    widget_buffer,
                    "%s",
                    get_text(ui_state.language, WORD_DEFLECTION)
                );
                break;
            case 3:
                sprintf(
                    widget_buffer,
                    "%s",
                    get_text(ui_state.language, WORD_BR_STRAIN)
                );
                break;
            }
        } else {
            switch (type) {
            case 0:
                sprintf(
                    widget_buffer,
                    "%s",
                    get_text(ui_state.language, WORD_MAXIMUM)
                );
                break;
            case 1:
                sprintf(
                    widget_buffer,
                    "%s",
                    get_text(ui_state.language, WORD_MINIMUM)
                );
                break;
            case 2:
                sprintf(
                    widget_buffer,
                    "%s",
                    get_text(ui_state.language, WORD_AVERAGE)
                );
                break;
            }
        }
        break;
    case 2:
        if (type < 0) {
            break;
        }
        do {
            Summary *smr_r;
            smr_r = get_summary(
                ui_state.query_page_state.current_report_index, data
            );

            switch (data) {
            case 0:
                switch (type) {
                case 0:
                    print_force(
                        widget_buffer,
                        smr_r->maxv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                case 1:
                    print_force(
                        widget_buffer,
                        smr_r->minv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                case 2:
                    print_force(
                        widget_buffer,
                        smr_r->avgv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                }
                break;
            case 1:
                switch (type) {
                case 0:
                    print_stress(widget_buffer, smr_r->maxv);
                    break;
                case 1:
                    print_stress(widget_buffer, smr_r->minv);
                    break;
                case 2:
                    print_stress(widget_buffer, smr_r->avgv);
                    break;
                }
                break;
            case 2:
                switch (type) {
                case 0:
                    print_size(
                        widget_buffer,
                        smr_r->maxv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                case 1:
                    print_size(
                        widget_buffer,
                        smr_r->minv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                case 2:
                    print_size(
                        widget_buffer,
                        smr_r->avgv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                }
                break;
            case 3:
                switch (type) {
                case 0:
                    print_percentage(widget_buffer, smr_r->maxv);
                    break;
                case 1:
                    print_percentage(widget_buffer, smr_r->minv);
                    break;
                case 2:
                    print_percentage(widget_buffer, smr_r->avgv);
                    break;
                }
                break;
            }
        } while (0);
        break;
    default:
    }
}

SENTENCE
show_bend_test_report(int row, int col)
{
    widget_buffer[0] = '\0';
    if (ui_state.query_page_state.current_report_index == 0) {
        return;
    }
    if (ui_state.query_page_state.checking_summary) {
        show_bend_summary_report(row, col);
        return;
    }
    if (skip_empty_this_line(BEND_RESULT_NUMBER, row)) {
        return;
    }
    switch (col) {
    case 0:
        if (row % (BEND_RESULT_NUMBER + 1) == 0) {
            print_specimen_number(row, BEND_RESULT_NUMBER);
        }
        break;
    case 1:
        switch (row % (BEND_RESULT_NUMBER + 1)) {
        case 0:
            sprintf(widget_buffer, "%s", get_text(ui_state.language, WORD_FM));
            break;
        case 1:
            sprintf(
                widget_buffer,
                "%s",
                get_text(ui_state.language, WORD_F_STRENGTH)
            );
            break;
        case 2:
            sprintf(
                widget_buffer,
                "%s",
                get_text(ui_state.language, WORD_DEFLECTION)
            );
            break;
        case 3:
            sprintf(
                widget_buffer,
                "%s",
                get_text(ui_state.language, WORD_BR_STRAIN)
            );
            break;
        case 4:
            sprintf(widget_buffer, "%s", get_text(ui_state.language, WORD_EF));
            break;
        default:
        }
        break;
    case 2:
        switch (row % (BEND_RESULT_NUMBER + 1)) {
        case 0:
            print_force(
                widget_buffer,
                report_showing.result.bend.Fm,
                dimen_parameter_of(&report_showing)
            );
            break;
        case 1:
            print_stress(widget_buffer, report_showing.result.bend.Sigma_fM);
            break;
        case 2:
            print_size(
                widget_buffer,
                report_showing.result.bend.dfl,
                dimen_parameter_of(&report_showing)
            );
            break;
        case 3:
            print_percentage(
                widget_buffer, report_showing.result.bend.Epsilon_fB
            );
            break;
        case 4:
            print_stress(widget_buffer, report_showing.result.bend.Ef);
            break;
        default:
        }
        break;
    default:
    }
}

SENTENCE
show_peel_summary_report(int row, int col)
{
    if (row < 2) {
        prepare_summary(row, col);
        return;
    }

    int data, type;
    data = (row - 2) / 4;
    type = (row - 2) % 4 - 1;

    if (data + 1 > sizeof(PeelTestResult) / sizeof(float)) {
        return;
    }

    switch (col) {
    case 1:
        if (type < 0) {
            switch (data) {
            case 0:
                sprintf(
                    widget_buffer,
                    "%s",
                    get_text(ui_state.language, WORD_MAX_FORCE)
                );
                break;
            case 1:
                sprintf(
                    widget_buffer,
                    "%s",
                    get_text(ui_state.language, WORD_MIN_FORCE)
                );
                break;
            case 2:
                sprintf(
                    widget_buffer,
                    "%s",
                    get_text(ui_state.language, WORD_AVG_FORCE)
                );
                break;
            case 3:
                sprintf(
                    widget_buffer, "%s", get_text(ui_state.language, WORD_RP)
                );
                break;
            }
        } else {
            switch (type) {
            case 0:
                sprintf(
                    widget_buffer,
                    "%s",
                    get_text(ui_state.language, WORD_MAXIMUM)
                );
                break;
            case 1:
                sprintf(
                    widget_buffer,
                    "%s",
                    get_text(ui_state.language, WORD_MINIMUM)
                );
                break;
            case 2:
                sprintf(
                    widget_buffer,
                    "%s",
                    get_text(ui_state.language, WORD_AVERAGE)
                );
                break;
            }
        }
        break;
    case 2:
        if (type < 0) {
            break;
        }
        do {
            Summary *smr_r;
            smr_r = get_summary(
                ui_state.query_page_state.current_report_index, data
            );

            switch (data) {
            case 0:
                switch (type) {
                case 0:
                    print_force(
                        widget_buffer,
                        smr_r->maxv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                case 1:
                    print_force(
                        widget_buffer,
                        smr_r->minv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                case 2:
                    print_force(
                        widget_buffer,
                        smr_r->avgv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                }
                break;
            case 1:
                switch (type) {
                case 0:
                    print_force(
                        widget_buffer,
                        smr_r->maxv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                case 1:
                    print_force(
                        widget_buffer,
                        smr_r->minv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                case 2:
                    print_force(
                        widget_buffer,
                        smr_r->avgv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                }
                break;
            case 2:
                switch (type) {
                case 0:
                    print_force(
                        widget_buffer,
                        smr_r->maxv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                case 1:
                    print_force(
                        widget_buffer,
                        smr_r->minv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                case 2:
                    print_force(
                        widget_buffer,
                        smr_r->avgv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                }
                break;
            case 3:
                switch (type) {
                case 0:
                    print_N_mm(
                        widget_buffer,
                        smr_r->maxv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                case 1:
                    print_N_mm(
                        widget_buffer,
                        smr_r->minv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                case 2:
                    print_N_mm(
                        widget_buffer,
                        smr_r->avgv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                }
                break;
            }
        } while (0);
        break;
    default:
    }
}

SENTENCE
show_peel_test_report(int row, int col)
{
    widget_buffer[0] = '\0';
    if (ui_state.query_page_state.current_report_index == 0) {
        return;
    }
    if (ui_state.query_page_state.checking_summary) {
        show_peel_summary_report(row, col);
        return;
    }
    if (skip_empty_this_line(PEEL_RESULT_NUMBER, row)) {
        return;
    }
    switch (col) {
    case 0:
        if (row % (PEEL_RESULT_NUMBER + 1) == 0) {
            print_specimen_number(row, PEEL_RESULT_NUMBER);
        }
        break;
    case 1:
        switch (row % (PEEL_RESULT_NUMBER + 1)) {
        case 0:
            sprintf(
                widget_buffer,
                "%s",
                get_text(ui_state.language, WORD_AVG_FORCE)
            );
            break;
        case 1:
            sprintf(widget_buffer, "%s", get_text(ui_state.language, WORD_FM));
            break;
        case 2:
            sprintf(
                widget_buffer,
                "%s",
                get_text(ui_state.language, WORD_MIN_FORCE)
            );
            break;
        case 3:
            sprintf(widget_buffer, "%s", get_text(ui_state.language, WORD_RP));
            break;
        default:
        }
        break;
    case 2:
        switch (row % (PEEL_RESULT_NUMBER + 1)) {
        case 0:
            print_force(
                widget_buffer,
                report_showing.result.peel.Favg,
                dimen_parameter_of(&report_showing)
            );
            break;
        case 1:
            print_force(
                widget_buffer,
                report_showing.result.peel.Fmax,
                dimen_parameter_of(&report_showing)
            );
            break;
        case 2:
            print_force(
                widget_buffer,
                report_showing.result.peel.Fmin,
                dimen_parameter_of(&report_showing)
            );
            break;
        case 3:
            print_N_mm(
                widget_buffer,
                report_showing.result.peel.Rp,
                dimen_parameter_of(&report_showing)
            );
            break;
        default:
        }
        break;
    default:
    }
}

SENTENCE
show_creep_summary_report(int row, int col)
{
    if (row < 2) {
        prepare_summary(row, col);
        return;
    }

    int data, type;
    data = (row - 2) / 4;
    type = (row - 2) % 4 - 1;

    if (data + 1 > sizeof(CreepTestResult) / sizeof(float)) {
        return;
    }

    switch (col) {
    case 1:
        if (type < 0) {
            switch (data) {
            case 0:
                sprintf(
                    widget_buffer,
                    "%s",
                    get_text(ui_state.language, WORD_SECONDS)
                );
                break;
            case 1:
                sprintf(
                    widget_buffer,
                    "%s",
                    get_text(ui_state.language, WORD_CREEP)
                );
                break;
            case 2:
                sprintf(
                    widget_buffer, "%s", get_text(ui_state.language, WORD_FM)
                );
                break;
            }
        } else {
            switch (type) {
            case 0:
                sprintf(
                    widget_buffer,
                    "%s",
                    get_text(ui_state.language, WORD_MAXIMUM)
                );
                break;
            case 1:
                sprintf(
                    widget_buffer,
                    "%s",
                    get_text(ui_state.language, WORD_MINIMUM)
                );
                break;
            case 2:
                sprintf(
                    widget_buffer,
                    "%s",
                    get_text(ui_state.language, WORD_AVERAGE)
                );
                break;
            }
        }
        break;
    case 2:
        if (type < 0) {
            break;
        }
        do {
            Summary *smr_r;
            smr_r = get_summary(
                ui_state.query_page_state.current_report_index, data
            );

            switch (data) {
            case 0:
                switch (type) {
                case 0:
                    print_seconds(widget_buffer, smr_r->maxv);
                    break;
                case 1:
                    print_seconds(widget_buffer, smr_r->minv);
                    break;
                case 2:
                    print_seconds(widget_buffer, smr_r->avgv);
                    break;
                }
                break;
            case 1:
                switch (type) {
                case 0:
                    print_size(
                        widget_buffer,
                        smr_r->maxv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                case 1:
                    print_size(
                        widget_buffer,
                        smr_r->minv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                case 2:
                    print_size(
                        widget_buffer,
                        smr_r->avgv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                }
                break;
            case 2:
                switch (type) {
                case 0:
                    print_force(
                        widget_buffer,
                        smr_r->maxv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                case 1:
                    print_force(
                        widget_buffer,
                        smr_r->minv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                case 2:
                    print_force(
                        widget_buffer,
                        smr_r->avgv,
                        dimen_parameter_of(&report_showing)
                    );
                    break;
                }
                break;
            }
        } while (0);
        break;
    default:
    }
}

SENTENCE
show_creep_test_report(int row, int col)
{
    widget_buffer[0] = '\0';
    if (ui_state.query_page_state.current_report_index == 0) {
        return;
    }
    if (ui_state.query_page_state.checking_summary) {
        show_creep_summary_report(row, col);
        return;
    }
    if (skip_empty_this_line(CREEP_RESULT_NUMBER, row)) {
        return;
    }
    switch (col) {
    case 0:
        if (row % (CREEP_RESULT_NUMBER + 1) == 0) {
            print_specimen_number(row, CREEP_RESULT_NUMBER);
        }
        break;
    case 1:
        switch (row % (CREEP_RESULT_NUMBER + 1)) {
        case 0:
            sprintf(
                widget_buffer, "%s", get_text(ui_state.language, WORD_SECONDS)
            );
            break;
        case 1:
            sprintf(
                widget_buffer, "%s", get_text(ui_state.language, WORD_CREEP)
            );
            break;
        case 2:
            sprintf(widget_buffer, "%s", get_text(ui_state.language, WORD_FM));
            break;
        default:
        }
        break;
    case 2:
        switch (row % (CREEP_RESULT_NUMBER + 1)) {
        case 0:
            print_seconds(widget_buffer, report_showing.result.creep.seconds);
            break;
        case 1:
            print_size(
                widget_buffer,
                report_showing.result.creep.l,
                dimen_parameter_of(&report_showing)
            );
            break;
        case 2:
            print_force(
                widget_buffer,
                report_showing.result.creep.Fm,
                dimen_parameter_of(&report_showing)
            );
            break;
        default:
        }
        break;
    default:
    }
}

const char *
table_query_report_updater(int row, int col)
{
    switch (ui_state.test_page_state.chosen_test_type) {
    case TensileTest:
        show_tensile_test_report(row, col);
        break;
    case CompressTest:
        show_compress_test_report(row, col);
        break;
    case BendTest:
        show_bend_test_report(row, col);
        break;
    case PeelTest:
        show_peel_test_report(row, col);
        break;
    case CreepTest:
        show_creep_test_report(row, col);
        break;
    default:
    }
    return widget_buffer;
}
