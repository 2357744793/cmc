#ifndef MACHINE_H
#define MACHINE_H

#include <stdint.h>

#include "datetime.h"
#include "dimen.h"
#include "gettext.h"

#define PGA (128)
#define FORCE_SENSOR_RANGE ((float)2000.0)

// 力传感器标定，包含6个校准点
typedef struct {
    float range;
    int32_t adc_zero;
    float force_lower_quick;
    int32_t adc_lower_quick;
    float force_higher_quick;
    int32_t adc_higher_quick;
    float force[6]; // 各标定点力
    int32_t adc[6]; // 各标定点力对应的标定值
} ForceSensorCali;

// 步进电机脉冲位移，编码器脉冲位移标定
typedef struct {
    float length;
    int32_t pulses;
} DisplacementSensorCali;

typedef struct {
    uint16_t version; // 当前软件版本
    uint16_t times_bootup;
    Language language;
    int overload_times;
} MachineParam;

extern ForceSensorCali force_sensor;
extern DisplacementSensorCali motor_pulse;
extern MachineParam machine_param;

void init_force_sensor(void);
void init_motor_pulse(void);
void init_machine_param(void);

void init_machine(void);
void two_point_calibration(void);
float to_pulses(float mm);
int32_t to_adc(float f);
int32_t interval_to_adc(float f);
float to_position(float force, int32_t pulses);
float to_force(int32_t adc);

#endif
