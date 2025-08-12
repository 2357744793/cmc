#ifndef CURVE_H
#define CURVE_H

typedef enum { FORCE_TIME, FORCE_DEFORMATION } CurveType;

void init_curve(void);
float curve_interval__x(void);
float curve_offset__y(void);
float curve_interval__y(void);
void show_curve(CurveType ct);

#endif
