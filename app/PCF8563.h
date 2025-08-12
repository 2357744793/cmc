/*
 * PCF8563.h
 *
 *  Created on: 2019-5-23
 *      Author: lenovo
 */

#ifndef PCF8563_H_
#define PCF8563_H_
#include "datetime.h"

#define PCF8563_CONTROL_S1 (0x00)
#define PCF8563_CONTROL_S2 (0x01)

#define PCF8563_VL_SEC (0x02)
#define PCF8563_MINUTES (0x03)
#define PCF8563_HOURS (0x04)
#define PCF8563_DAYS (0x05)
#define PCF8563_WEEKDAYS (0x06)
#define PCF8563_CENTURY_MONTHS (0x07)
#define PCF8563_YEARS (0x08)

#define PCF8563_MIN_ALARM (0x09)
#define PCF8563_HOUR_ALARM (0x0A)
#define PCF8563_DAY_ALARM (0x0B)
#define PCF8563_WEEK_ALARM (0x0C)

#define PCF8563_CLKOUT_CONTROL (0x0D)

#define PCF8563_TIMER_CONTROL (0x0E)
#define PCF8563_TIMER (0x0F)

void PCF8563_Init(void);
void writeRTC(const DateTime *dateTime);
void readRTC(DateTime *dateTime);

#endif /* PCF8563_H_ */
