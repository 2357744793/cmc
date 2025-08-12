#ifndef FS_REPORT_H
#define FS_REPORT_H

#include <stdint.h>

#include "test.h"

#include "app_cfg.h"

typedef struct {
    uint16_t label;
    uint8_t previous;
    uint8_t next;
} ReportRecord;

typedef struct {
    uint8_t usage_map[MAXIMUM_RECORD_NUMBER / 8];
    uint8_t tails[NUMBER_OF_TEST_TYPE];
} MetaFS;

extern TestReport test_report;
extern ReportRecord report_record;
extern MetaFS meta_fs;

void init_fs();
void load_fs();
bool fs_full();
int report_number_of(uint8_t index);
uint16_t label_of(uint8_t index);
uint8_t current_report(TestType type);
uint8_t previous_report(uint8_t index);
uint8_t next_report(uint8_t index);
uint8_t previous_group(uint8_t index);
uint8_t next_group(uint8_t index);
uint8_t latest_report(TestType type);
int number_report_in_group(uint8_t index);

void get_report(uint8_t index, TestReport *tr_r);
uint8_t new_report(const TestReport *tr_r);
void remove_report(uint8_t index);

#endif
