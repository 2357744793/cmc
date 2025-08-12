#include "debugging.h"

#include <stddef.h>
#include <stdint.h>

#include "AT24C512.h"
#include "crc.h"

#include "fs_report.h"
#include "machine.h"
#include "test.h"

#include "store.h"

#define PAGE_SIZE ((size_t)0x80)
#define INIT_FLAG ((uint16_t)0x5AA5)

struct {
    void *mem_addr;
    void (*init_func)();
    size_t size;
    uint16_t eeprom_addr;
    size_t size_aligned;
    int number_alloc;
} alloc_table[OF_OBJECT_NUMBER] = {
    [OF_MachineParam] =
        {     &machine_param,
                           &init_machine_param,
                           sizeof(machine_param),
                           0x0000, PAGE_SIZE,
                           1                                                                    },
    [OF_ForceSensorCaliParam] =
        {      &force_sensor,
                           &init_force_sensor,
                           sizeof(force_sensor),
                           0x0080, PAGE_SIZE,
                           1                                                                    },
    [OF_MotorPulseCaliParam] =
        {       &motor_pulse,
                           &init_motor_pulse,
                           sizeof(motor_pulse),
                           0x0180, PAGE_SIZE,
                           1                                                                    },
    [OF_TensileTestParam] =
        { &tensile_parameter,
                           &init_tensile_test_parameter,
                           sizeof(tensile_parameter),
                           0x0200, PAGE_SIZE,
                           1                                                                    },
    [OF_CompressTestParam] =
        {&compress_parameter,
                           &init_compress_test_parameter,
                           sizeof(compress_parameter),
                           0x0280, PAGE_SIZE,
                           1                                                                    },
    [OF_BendTestParam] =
        {    &bend_parameter,
                           &init_bend_test_parameter,
                           sizeof(bend_parameter),
                           0x0300, PAGE_SIZE,
                           1                                                                    },
    [OF_PeelTestParam] =
        {    &peel_parameter,
                           &init_peel_test_parameter,
                           sizeof(peel_parameter),
                           0x0380, PAGE_SIZE,
                           1                                                                    },
    [OF_CreepTestParam] =
        {   &creep_parameter,
                           &init_creep_test_parameter,
                           sizeof(creep_parameter),
                           0x0400, PAGE_SIZE,
                           1                                                                    },
    [OF_MetaFS] = {           &meta_fs, &init_fs, sizeof(meta_fs), 0x0480, PAGE_SIZE,  1},
    [OF_ReportRecord] =
        {     &report_record,
                           &init_fs,
                           sizeof(report_record),
                           0x2000,      0x10,
                           MAXIMUM_RECORD_NUMBER                                                },
    [OF_TestReport] =
        {       &test_report,
                           &init_test_report,
                           sizeof(test_report),
                           0x3000, PAGE_SIZE,
                           MAXIMUM_RECORD_NUMBER                                                },
};

typedef struct {
    uint16_t init_flag;
    uint16_t sum;
} IntegrityLabel;

static inline uint16_t
object_addr(ObjectFlag of, int index)
{
    return alloc_table[of].eeprom_addr + alloc_table[of].size_aligned * index;
}

static inline uint16_t
label_addr(ObjectFlag of, int index)
{
    return object_addr(of, index) + alloc_table[of].size_aligned
           - sizeof(IntegrityLabel);
}

static uint16_t
sum16(uint8_t *data, size_t size)
{
    int i;
    uint16_t s = 0;
    for (i = 0; i < size; ++i) {
        s += data[i];
    }
    return s;
}

static bool
check_sum16(uint8_t *data, size_t size, uint16_t sum)
{
    int i;
    for (i = 0; i < size; ++i) {
        sum -= data[i];
    }
    return sum == 0;
}

void
store(ObjectFlag of, int index)
{
    assert(
        alloc_table[of].size_aligned - alloc_table[of].size
        >= sizeof(IntegrityLabel)
    );
    assert(alloc_table[of].size_aligned <= PAGE_SIZE);
    assert(PAGE_SIZE % alloc_table[of].size_aligned == 0);

    AT24C512_pageWrite(
        object_addr(of, index), alloc_table[of].size, alloc_table[of].mem_addr
    );

    do {
        IntegrityLabel lbl;
        lbl.init_flag = INIT_FLAG;
        lbl.sum = sum16(alloc_table[of].mem_addr, alloc_table[of].size);
        AT24C512_pageWrite(
            label_addr(of, index), sizeof(lbl), (uint8_t *)&lbl
        );
    } while (0);
}

void
load(ObjectFlag of, int index)
{
    AT24C512_sequenceRead(
        object_addr(of, index), alloc_table[of].size, alloc_table[of].mem_addr
    );

    do { /* check integrity */
        IntegrityLabel lbl;
        AT24C512_sequenceRead(
            label_addr(of, index), sizeof(lbl), (uint8_t *)&lbl
        );
        if (check_sum16(
                (uint8_t *)alloc_table[of].mem_addr,
                alloc_table[of].size,
                lbl.sum
            )
            && lbl.init_flag == INIT_FLAG) {
            break;
        }
        alloc_table[of].init_func();
    } while (0);
}
