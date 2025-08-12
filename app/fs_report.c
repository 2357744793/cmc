#include "debugging.h"

#include "light.h"
#include <stdbool.h>

#include "fs_report.h"
#include "machine.h"
#include "store.h"

static ReportRecord report_records[MAXIMUM_RECORD_NUMBER];

TestReport test_report;
ReportRecord report_record;
MetaFS meta_fs;

static inline uint8_t
previous(uint8_t index)
{
    return report_records[index].previous;
}

static inline uint8_t
next(uint8_t index)
{
    return report_records[index].next;
}

static inline bool
in_same_group(uint8_t index1, uint8_t index2)
{
    return report_records[index1].label == report_records[index2].label;
}

static inline bool
is_used(uint8_t index)
{
    return meta_fs.usage_map[index / 8] & (1 << (index % 8));
}

static inline void
set_usage(uint8_t index)
{
    meta_fs.usage_map[index / 8] |= 1 << (index % 8);
}

static inline void
clear_usage(uint8_t index)
{
    assert(index != 0);
    meta_fs.usage_map[index / 8] &= 0xFF ^ (1 << (index % 8));
}

static inline void
store_record(uint8_t index)
{
    COPY(&report_records[index], &report_record);
    store(OF_ReportRecord, index);
}

static inline void
load_record(uint8_t index)
{
    load(OF_ReportRecord, index);
    COPY(&report_record, &report_records[index]);
}

static uint8_t
alloc_record()
{
    uint8_t i;
    for (i = 1; i < MAXIMUM_RECORD_NUMBER; ++i) {
        if (!is_used(i)) {
            set_usage(i);
            return i;
        }
    }
    return 0;
}

void
init_fs()
{
    do { /* initialize all records */
        int i;
        for (i = 1; i < MAXIMUM_RECORD_NUMBER; ++i) {
            ZEROFY_SINGLE(&report_records[i]);
            store_record(i);
        }
    } while (0);

    ZEROFY_SINGLE(&meta_fs);
    set_usage(0); /* index 0 is reserved for guandian use */
    store_single(OF_MetaFS);
}

void
load_fs()
{
    do {
        int i;
        for (i = 1; i < MAXIMUM_RECORD_NUMBER; ++i) {
            load_record(i);
        }
    } while (0);
    load_single(OF_MetaFS);
}

bool
fs_full()
{
    uint8_t i;
    for (i = 1; i < MAXIMUM_RECORD_NUMBER; ++i) {
        if (!is_used(i)) {
            return false;
        }
    }
    return true;
}

int
report_number_of(uint8_t index)
{
    uint8_t p = index;
    int c = 0;

    while (p != 0) {
        uint8_t _p;

        ++c;

        _p = previous(p);
        if (!in_same_group(_p, p)) {
            break;
        }
        p = _p;
    }
    return c;
}

uint16_t
label_of(uint8_t index)
{
    return report_records[index].label;
}

uint8_t
current_report(TestType type)
{
    if (report_records[meta_fs.tails[type]].label
        != machine_param.times_bootup) {
        return 0;
    }
    return meta_fs.tails[type];
}

uint8_t
latest_report(TestType type)
{
    return meta_fs.tails[type];
}

int
number_report_in_group(uint8_t index)
{
    int n;
    uint8_t idx;

    n = report_number_of(index);
    idx = next(index);

    while (idx != 0 && report_records[idx].label == report_records[index].label
    ) {
        idx = next(idx);
        ++n;
    }
    return n;
}

uint8_t
previous_report(uint8_t index)
{
    if (report_records[index].label != report_records[previous(index)].label) {
        return 0;
    }
    return previous(index);
}

uint8_t
next_report(uint8_t index)
{
    if (report_records[index].label != report_records[next(index)].label) {
        return 0;
    }
    return next(index);
}

uint8_t
previous_group(uint8_t index)
{
    uint8_t idx;

    idx = index;
    while (idx != 0) {
        idx = previous(idx);
        if (report_records[idx].label != report_records[index].label) {
            break;
        }
    }
    return idx;
}

uint8_t
next_group(uint8_t index)
{
    uint8_t idx;
    idx = index;
    while (idx != 0) {
        idx = next(idx);
        if (report_records[idx].label != report_records[index].label) {
            break;
        }
    }
    return idx;
}

void
get_report(uint8_t index, TestReport *tr_r)
{
    load(OF_TestReport, index);
    COPY(&test_report, tr_r);
}

uint8_t
new_report(const TestReport *tr_r)
{
    uint8_t idx;

    idx = alloc_record();
    if (idx == 0) {
        init_fs();
        idx = alloc_record();
    }

    do { /* store report to EEPROM */
        COPY(tr_r, &test_report);
        store(OF_TestReport, idx);
    } while (0);

    do { /* link the new record */
        uint8_t tail = meta_fs.tails[tr_r->type];

        ZEROFY_SINGLE(&report_records[idx]);
        report_records[idx].label = machine_param.times_bootup;
        report_records[idx].previous = tail;
        store_record(idx);

        report_records[tail].next = idx;
        store_record(tail);

        meta_fs.tails[tr_r->type] = idx;
    } while (0);

    store_single(OF_MetaFS);

    return idx;
}

void
remove_report(uint8_t index)
{
    uint8_t p, n;
    assert(index != 0);

    p = previous(index);
    n = next(index);

    if (p != 0) {
        report_records[p].next = n;
        store_record(p);
    }
    if (n == 0) {
        load(OF_TestReport, index);
        meta_fs.tails[test_report.type] = p;
    } else {
        report_records[n].previous = p;
        store_record(n);
    }

    clear_usage(index);

    store_single(OF_MetaFS);
}
