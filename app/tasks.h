#ifndef TASKS_H
#define TASKS_H

#include <stdint.h>

#include <os.h>
#include <reent.h>

typedef enum {
    TASK_OBSERVE_FORCE_ID = 0,
    TASK_MOTOR_ID,
    TASK_PID_ID,
    TASK_CONTROL_ID,
    TASK_UI_ID,
    TASK_COMM_ID,
    NUMBER_OF_TASKS
} AppTaskId;

typedef enum {
    NEW_COMMAND,
    LIMITER_TRIGGERED,
} ControlEvent;

typedef struct {
    enum {
        CONTROL_COMMAND_RUN,
        CONTROL_COMMAND_STOP,
    } command;
    enum {
        CONSTANT_RATE,
        CONSTANT_FORCE_RATE,
        CONSTANT_FORCE,
    } mode;
    enum {
        DIRECTION_UP,
        DIRECTION_DOWN,
    } direction;
    union {
        float rate;
        int32_t load;
        int32_t rate_adc; /* N/s */
    } degree;
} ControlCommand;

typedef enum {
    LIMITER_NOT_TRIGGERED,
    LIMITER_UPPER_TRIGGERED,
    LIMITER_LOWER_TRIGGERED,
} LimiterState;

typedef struct {
    int32_t pulses;
    int32_t force;
    LimiterState limiter;
} MachineState;

typedef struct {
    float ref;
    float preload;
    float preload_spd;
    float p;
    float i;
    float d;
    float max;
    float min;
    enum {
        PID_NONE,
        PID_FORCE_RATE,
        PID_FORCE,
    } mode;
} PIDParameter;

extern ControlEvent control_event;
extern ControlCommand control_command;
extern PIDParameter pid_parameter;
extern MachineState machine_state;

void map_tcb_to_impure_data(OS_TCB *tcb_r, struct _reent *ipp);
struct _reent *impure_ptr_of(OS_TCB *tcb_r);

OS_TCB *app_task_tcb_of(AppTaskId tid);
AppTaskId tid_of(OS_TCB *tcb_p);

void create_tasks();
void clear_limiter_state();

#endif
