#ifndef DIMEN_H
#define DIMEN_H

#include <stdint.h>

typedef enum { N, kN, g, Kg, lb, NUMBER_FORCE_UNIT } ForceUnit;

typedef enum { mm, in, NUMBER_SIZE_UNIT } SizeUnit;

typedef enum { second, min, hour } TimeUnit;

typedef struct period_ {
    uint16_t hour;
    uint8_t minute;
    uint8_t second;
} Period;

float force_k_from_to(ForceUnit u1, ForceUnit u2);
float size_k_from_to(SizeUnit u1, SizeUnit u2);

float force_from(float f, ForceUnit u);
float size_from(float s, SizeUnit u);
float force_to(float f, ForceUnit u);
float size_to(float s, SizeUnit u);
Period period(int time);

const char *display_name_of__force_unit(ForceUnit u);
int decimal_place_number__force_unit(ForceUnit u);
const char *display_name_of__size_unit(SizeUnit u);
int decimal_place_number__size_unit(SizeUnit u);

#endif
