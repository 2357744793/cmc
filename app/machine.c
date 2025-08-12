#include "debugging.h"

#include <math.h>

#include "light.h"

#include "store.h"
#include "machine.h"

#include "app_cfg.h"

ForceSensorCali force_sensor;
DisplacementSensorCali motor_pulse;
MachineParam machine_param;

void
init_force_sensor()
{
    int32_t adc_total;

    // 传感器最大输出为10mv，对应转换值计算。8388607-十六进制为7F
    // FFFF，CS1237输出码范围
    adc_total = 128.0 * 0.01 * 8388607 / 2.5;

    force_sensor.range = FORCE_SENSOR_RANGE;
    force_sensor.adc_zero = 0;
    force_sensor.force_lower_quick = 0;
    force_sensor.adc_lower_quick = 0;
    force_sensor.force_higher_quick = force_sensor.range / 2;
    force_sensor.adc_higher_quick = adc_total / 2;

    for (int i = 0; i < 6; ++i) {
        if (0 == i) {
            force_sensor.force[i] = force_sensor.range * 0.1;
            force_sensor.adc[i] = adc_total * 0.1;
        } else {
            force_sensor.force[i] = force_sensor.range * 0.2 * i;
            force_sensor.adc[i] = adc_total * 0.2 * i;
        }
    }
    store_single(OF_ForceSensorCaliParam);
}

void
two_point_calibration()
{
    float k;

    k = (force_sensor.adc_higher_quick - force_sensor.adc_lower_quick)
        / (force_sensor.force_higher_quick - force_sensor.force_lower_quick);

    force_sensor.adc_zero =
        force_sensor.adc_lower_quick - k * force_sensor.force_lower_quick;

    for (int i = 0; i < 6; ++i) {
        if (0 == i) {
            force_sensor.force[i] = force_sensor.range * 0.1;
        } else {
            force_sensor.force[i] = force_sensor.range * 0.2 * i;
        }
        force_sensor.adc[i] = force_sensor.adc_lower_quick
                              + (SIGN(k))*k
                                    * ((SIGN(k))*force_sensor.force[i]
                                       - force_sensor.force_lower_quick);
    }
}

void
init_motor_pulse()
{
    motor_pulse.length = 1.0;
    motor_pulse.pulses = 6901;
    store_single(OF_MotorPulseCaliParam);
}

void
init_machine_param(void)
{
    machine_param.version = APP_VERSION;
    machine_param.times_bootup = 0;
    machine_param.language = LANGUAGE_CHINESE;
    machine_param.overload_times = 0;
    store_single(OF_MachineParam);
}

void
init_machine()
{
    load_single(OF_MachineParam);
    load_single(OF_ForceSensorCaliParam);
    load_single(OF_MotorPulseCaliParam);

    ++machine_param.times_bootup;
    store_single(OF_MachineParam);
}

float
to_force(int32_t adc)
{
    bool is_neg = false;
    bool adc_dec = false;
    float f = 0;
    int32_t adc_arr[6], adc_zero;

    adc_dec = force_sensor.adc[1] < force_sensor.adc[0];
    if (adc_dec) {
        for (int i = 0; i < 6; ++i) {
            adc_arr[i] = -force_sensor.adc[i];
        }
        adc_zero = -force_sensor.adc_zero;
    } else {
        for (int i = 0; i < 6; ++i) {
            adc_arr[i] = force_sensor.adc[i];
        }
        adc_zero = force_sensor.adc_zero;
    }

    for (int i = 0; i < 5; ++i) {
        if (force_sensor.force[i] > force_sensor.force[i + 1]
            || adc_arr[i] > adc_arr[i + 1]) {
            return 0.0;
        }
    }

    if (adc_dec) {
        adc = -adc;
    }

    if (adc < adc_zero) {
        adc = adc_zero + (adc_zero - adc);
        is_neg = true;
    }

    do { /* compute |f| */
        int i;
        if (adc < adc_arr[0]) {
            f = (float)(adc - adc_zero) / (adc_arr[0] - adc_zero)
                * force_sensor.force[0];
            break;
        }
        if (adc > adc_arr[5]) {
            f = force_sensor.force[5]
                + (float)(adc - adc_arr[5]) / (adc_arr[5] - adc_arr[4])
                      * (force_sensor.force[5] - force_sensor.force[4]);
            break;
        }
        for (i = 0; i < 5; ++i) {
            if (adc_arr[i] <= adc && adc < adc_arr[i + 1]) {
                f = force_sensor.force[i]
                    + (float)(adc - adc_arr[i]) / (adc_arr[i + 1] - adc_arr[i])
                          * (force_sensor.force[i + 1] - force_sensor.force[i]
                          );
                break;
            }
        }
    } while (0);

    if (is_neg) {
        f = -f;
    }

    if (adc_dec) {
        f = -f;
    }

    return f;
}

int32_t
to_adc(float f)
{
    bool is_neg, adc_dec;
    uint32_t adc = 0;

    is_neg = SIGN(f) < 0;
    adc_dec = force_sensor.adc[1] < force_sensor.adc[0];

    f = f * SIGN(f);

    for (int i = 0; i < 5; ++i) {
        if (force_sensor.force[i] > force_sensor.force[i + 1]) {
            return 0;
        }
    }

    do { /* compute |adc| */
        int i;
        if (f < force_sensor.force[0]) {
            adc = force_sensor.adc_zero
                  + f / force_sensor.force[0]
                        * (force_sensor.adc[0] - force_sensor.adc_zero);
            break;
        }
        for (i = 0; i < 5; ++i) {
            if (force_sensor.force[i] <= f && f < force_sensor.force[i + 1]) {
                adc = force_sensor.adc[i]
                      + (f - force_sensor.force[i]
                        ) / (force_sensor.force[i + 1] - force_sensor.force[i])
                            * (force_sensor.adc[i + 1] - force_sensor.adc[i]);
                break;
            }
        }
        if (i == 5) {
            adc = force_sensor.adc[5]
                  + (f - force_sensor.force[5])
                        / (force_sensor.force[5] - force_sensor.force[4])
                        * (force_sensor.adc[5] - force_sensor.adc[4]);
        }
    } while (0);

    if (is_neg ^ adc_dec) {
        adc = force_sensor.adc_zero - (adc - force_sensor.adc_zero);
    }

    return adc;
}

int32_t
interval_to_adc(float f)
{
    static int32_t adc;
    adc = to_adc(f);
    adc -= force_sensor.adc_zero;
    return adc;
}

float
to_position(float force, int32_t pulses)
{
    return pulses * (motor_pulse.length / motor_pulse.pulses);
}

float
to_pulses(float mm)
{
    return mm / motor_pulse.length * motor_pulse.pulses;
}
