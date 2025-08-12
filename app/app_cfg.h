#ifndef APP_CFG_H
#define APP_CFG_H

#define APP_VERSION 100

#define TASK_START_STK_SIZE 128
#define TASK_OBSERVE_FORCE_STK_SIZE 64
#define TASK_MOTOR_STK_SIZE 64
#define TASK_PID_STK_SIZE 64
#define TASK_CONTROL_STK_SIZE 64
#define TASK_UI_STK_SIZE 384
#define TASK_COMM_STK_SIZE 128

/* motor */
#define PULSE_COUNTER_PERIOD 0xFFFF
#define MOTOR_CONTROL_INTERVAL (5)
#define PULSES_PER_CYCLE (6400)
#define MOTOR_INC_ACC (PULSES_PER_CYCLE * 2)
#define MOTOR_DEC_ACC (PULSES_PER_CYCLE * 100)
#define TIMER_LOW_FREQUENCY 1000

/* control */
#define PID_CONTROL_INTERVAL (20)

/* test */
#define TESTDATA_ANALYSIS_STORAGE (10) /* store 10 points for analysis */
#define ALLOWED_OVERLOAD (1.1)

/* record file system */
#define MAXIMUM_RECORD_NUMBER 64 /* <= 256, % 8 == 0 */

#endif
