#ifndef TEST_H
#define TEST_H

#include <stdbool.h>

#include <os.h>

#include "datetime.h"
#include "gettext.h"
#include "dimen.h"

typedef enum {
    TensileTest = 0,
    CompressTest,
    BendTest,
    PeelTest,
    CreepTest,
    NUMBER_OF_TEST_TYPE
} TestType;

typedef enum { ConstVelocity = 0, ConstForceRate, ConstForce } ControlMode;

typedef enum {
    TensileSpecimenPlate = 0,
    TensileSpecimenPipe,
    TensileSpecimenBar
} TensileSpecimenType;

typedef enum {
    CompressSpecimenPlate = 0,
    CompressSpecimenPipe,
    CompressSpecimenBar
} CompressSpecimenType;

typedef enum {
    MaterialPlastic,
    MaterialRubber,
    MaterialMetal
} SpecimenMaterial;

typedef enum { BendSpecimenPlate = 0, BendSpecimenBar } BendSpecimenType;

typedef struct {
    bool take_negative;
    ForceUnit force_unit;
    SizeUnit size_unit;
} DimensionParameter;

typedef struct {
    int direction; /* 0: up; 1: down */
    float preload; /* N */
    ControlMode mode;
    union {
        float speed; /* mm/min or N/s */
        float load;  /* N */
    } degree;
    bool reposition;
} MotionParameter;

typedef struct {
    float displacement; /* mm */
    float deformation; /* mm */
    float force; /* N */
    float force_drop_percentage; /* % */
} StopConditionParameter;

typedef struct {
    DimensionParameter dimen;
    MotionParameter motion;
    StopConditionParameter stop_condition;
    TensileSpecimenType specimen_type;
    SpecimenMaterial material;
    union {
        struct {
            float thickness; /* mm */
            float width; /* mm */
        } plate;
        struct {
            float outer_diameter; /* mm */
            float inner_diameter; /* mm */
        } pipe;
        struct {
            float diameter; /* mm */
        } bar;
    } size;
    float gauge;
} TensileTestParameter;

typedef struct {
    DimensionParameter dimen;
    MotionParameter motion;
    StopConditionParameter stop_condition;
    CompressSpecimenType specimen_type;
    SpecimenMaterial material;
    union {
        struct {
            float thickness; /* mm */
            float width; /* mm */
        } plate;
        struct {
            float outer_diameter; /* mm */
            float inner_diameter; /* mm */
        } pipe;
        struct {
            float diameter; /* mm */
        } bar;
    } size;
    float gauge;
} CompressTestParameter;

typedef struct {
    DimensionParameter dimen;
    MotionParameter motion;
    StopConditionParameter stop_condition;
    BendSpecimenType specimen_type;
    SpecimenMaterial material;
    union {
        struct {
            float thickness; /* mm */
            float width; /* mm */
        } plate;
        struct {
            float diameter; /* mm */
        } bar;
    } size;
    float span;
} BendTestParameter;

typedef struct {
    DimensionParameter dimen;
    MotionParameter motion;
    StopConditionParameter stop_condition;
    float width; /* mm */
    float length; /* mm */
    float start; /* mm */
    float end; /* mm */
} PeelTestParameter;

typedef struct {
    DimensionParameter dimen;
    MotionParameter motion;
    SpecimenMaterial material;
    int stop_time; /* s */
    float force_drop_percentage; /* % */
} CreepTestParameter;

typedef struct { /* ISO-6892 */
    float Fm; /* maximum force */
    float Rm; /* tensile strength */
    float dfm; /* deformation */
    float A; /* percentage elongation after fracture */
    float Re; /* yield strength */
} TensileTestResult;

typedef struct { /* ISO-604, GB/T-1041 */
    float Fm; /* maximum force */
    float Sigma_M; /* compressive strength */
    float dfm; /* deformation */
    float Epsilon_cB; /* nominal compressive strain at break */
} CompressTestResult;

typedef struct { /* ISO-178, GB/T-9341 */
    float Fm; /* maximum force */
    float Sigma_fM; /* flexural strength */
    float dfl; /* deflection */
    float Epsilon_fB; /* flexural strain at break */
    float Ef; /* modulus of elasticity in flexure */
} BendTestResult;

typedef struct { /* ISO-8510 */
    float Favg; /* average force */
    float Fmax; /* maximum force */
    float Fmin; /* minimum force */
    float Rp;
} PeelTestResult;

typedef struct {
    float seconds; // 保持秒数
    float l; // 蠕变
    float Fm; // 力峰值
} CreepTestResult;

typedef struct {
    TestType type;
    DateTime time;
    union {
        TensileTestParameter tensile;
        CompressTestParameter compress;
        BendTestParameter bend;
        PeelTestParameter peel;
        CreepTestParameter creep;
    } parameter;
    union {
        TensileTestResult tensile;
        CompressTestResult compress;
        BendTestResult bend;
        PeelTestResult peel;
        CreepTestResult creep;
    } result;
} TestReport;

typedef enum {
    TEST_STATE_RUNNING,
    TEST_STATE_HOLDING,
    TEST_STATE_ANALYZING,
    TEST_STATE_STOPPED_BREAK,
    TEST_STATE_STOPPED_FORCE,
    TEST_STATE_STOPPED_DEFORMATION,
    TEST_STATE_STOPPED_DISPLACEMENT,
    TEST_STATE_STOPPED_TIME,
} TestState;

extern TensileTestParameter tensile_parameter;
extern CompressTestParameter compress_parameter;
extern BendTestParameter bend_parameter;
extern PeelTestParameter peel_parameter;
extern CreepTestParameter creep_parameter;

extern float realtime_deformation;

ForceUnit force_unit_of(TestReport *rep_r);
SizeUnit size_unit_of(TestReport *rep_r);
float cross_sectional_area(TestReport *rep_r);
DimensionParameter *dimen_parameter_of(TestReport *rep_r);

void init_tensile_test_parameter();
void init_compress_test_parameter();
void init_bend_test_parameter();
void init_peel_test_parameter();
void init_creep_test_parameter();

void init_test(void);
void new_test_report(TestType tt, TestReport *rep_r);
void init_test_report(void);
char *test_type_name(TestType tt, Language l);
TestState
process_new_point(TestReport *rep_r, float force, float dfm, OS_TICK tick);

#endif
