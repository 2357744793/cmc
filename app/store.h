#ifndef STORE_H
#define STORE_H

typedef enum {
    OF_MachineParam,
    OF_ForceSensorCaliParam,
    OF_MotorPulseCaliParam,
    OF_TensileTestParam,
    OF_CompressTestParam,
    OF_BendTestParam,
    OF_PeelTestParam,
    OF_CreepTestParam,
    OF_MetaFS,
    OF_ReportRecord,
    OF_TestReport,
    OF_OBJECT_NUMBER,
} ObjectFlag;

void store(ObjectFlag of, int index);
void load(ObjectFlag of, int index);

static inline void
store_single(ObjectFlag of)
{
    store(of, 0);
}

static inline void
load_single(ObjectFlag of)
{
    load(of, 0);
}

#endif
