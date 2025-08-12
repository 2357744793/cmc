#ifndef DATETIME_H
#define DATETIME_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t year;
    uint8_t month;
    uint8_t date;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
    uint8_t dayOfWeek;
} DateTime;

bool check_date(uint16_t year, uint8_t month, uint8_t date);

#endif
