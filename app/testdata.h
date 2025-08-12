#ifndef TESTDATA_H
#define TESTDATA_H

typedef struct {
    float lower_force;
    float upper_force;
    float upper_deformation;
} Range;

void init_test_data();
int passed_time();
int last_time();
float last_deformation();
void clear_test_data();
void new_data_point(float f, float dfm);
float force_at__time(float t);
float force_at__deformation(float dfm);

extern Range testdata_range;

#endif
