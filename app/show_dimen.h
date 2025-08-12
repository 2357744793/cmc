#ifndef SHOW_DIMEN_H
#define SHOW_DIMEN_H

#include "dimen.h"
#include "test.h"

void print_force(char *str, float f, DimensionParameter *para_r);
void print_size(char *str, float s, DimensionParameter *para_r);
void print_percentage(char *str, float p);
void print_seconds(char *str, float s);
void print_period(char *str, int tick);
void print_stress(char *str, float s);
void print_N_mm(char *str, float s, DimensionParameter *para_r);
void print_area(char *str, float a, DimensionParameter *para_r);
void print_speed(char *str, float spd, DimensionParameter *para_r);
void print_force_rate(char *str, float spd, DimensionParameter *para_r);

#endif
