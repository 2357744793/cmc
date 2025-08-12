#include "debugging.h"

#include <stdbool.h>
#include <string.h>
#include <math.h>

#include "adt.h"
#include "gpio.h"
#include "uart.h"
#include "lpuart.h"

#include "deque.h"
#include "hash_table.h"
#include "light.h"

#include "CS1237.h"
#include "screen.h"
#include "ui.h"
#include "tasks.h"

#include "os_cfg_app.h"
#include "app_cfg.h"

HashTable TCB_to_impure_data;

static uint32_t
hash_func_addr(const void *tcb_r)
{
    return hash((const uint8_t *)&tcb_r, sizeof(tcb_r)) % 16;
}

static int
equal_func_addr(const void *tcb_r1, const void *tcb_r2)
{
    return tcb_r1 == tcb_r2;
}

void
map_tcb_to_impure_data(OS_TCB *tcb_r, struct _reent *ipp)
{
    if (TCB_to_impure_data == NULL) { /* initialize hash table */
        TCB_to_impure_data = new_hash_table(hash_func_addr, equal_func_addr);
    }

    put_to_hash_table(TCB_to_impure_data, tcb_r, ipp);
}

struct _reent *
impure_ptr_of(OS_TCB *tcb_r)
{
    struct _reent *ipp;
    if (TCB_to_impure_data == NULL) { /* initialize hash table */
        TCB_to_impure_data = new_hash_table(hash_func_addr, equal_func_addr);
    }

    ipp = get_from_hash_table(TCB_to_impure_data, tcb_r);

    if (ipp == NULL) {
        NEW(ipp);
        _REENT_INIT_PTR(ipp);
        put_to_hash_table(TCB_to_impure_data, tcb_r, ipp);
    }
    return ipp;
}

static OS_TCB task_tcb[NUMBER_OF_TASKS];

static CPU_STK task_observe_force_stk[TASK_OBSERVE_FORCE_STK_SIZE];
static CPU_STK task_motor_stk[TASK_MOTOR_STK_SIZE];
static CPU_STK task_pid_stk[TASK_PID_STK_SIZE];
static CPU_STK task_control_stk[TASK_CONTROL_STK_SIZE];
static CPU_STK task_UI_stk[TASK_UI_STK_SIZE];
static CPU_STK task_comm_stk[TASK_COMM_STK_SIZE];

static CPU_STK *(task_stk[NUMBER_OF_TASKS]) = {
    [TASK_OBSERVE_FORCE_ID] = task_observe_force_stk,
    [TASK_MOTOR_ID] = task_motor_stk,
    [TASK_PID_ID] = task_pid_stk,
    [TASK_CONTROL_ID] = task_control_stk,
    [TASK_UI_ID] = task_UI_stk,
    [TASK_COMM_ID] = task_comm_stk,
};

static void task_observe_force(void *p_arg);
static void task_motor(void *p_arg);
static void task_pid(void *p_arg);
static void task_control(void *p_arg);
static void task_UI(void *p_arg);
static void task_comm(void *p_arg);

OS_TCB *
app_task_tcb_of(AppTaskId tid)
{
    return &task_tcb[tid];
}

AppTaskId
tid_of(OS_TCB *tcb_p)
{
    return tcb_p - &task_tcb[0];
}

void
create_tasks()
{
    OS_ERR err;

    OSTaskCreate(
        (OS_TCB *)&task_tcb[TASK_OBSERVE_FORCE_ID],
        (CPU_CHAR *)"Update the observed force regularly.",
        (OS_TASK_PTR)task_observe_force,
        (void *)0,
        (OS_PRIO)2,
        (CPU_STK *)task_stk[TASK_OBSERVE_FORCE_ID],
        (CPU_STK_SIZE)TASK_OBSERVE_FORCE_STK_SIZE / 10,
        (CPU_STK_SIZE)TASK_OBSERVE_FORCE_STK_SIZE,
        (OS_MSG_QTY)0,
        (OS_TICK)0,
        (void *)0,
        (OS_OPT)(OS_OPT_TASK_STK_CHK | OS_OPT_TASK_STK_CLR),
        (OS_ERR *)&err
    );
    assert(err == OS_ERR_NONE);

    OSTaskCreate(
        (OS_TCB *)&task_tcb[TASK_MOTOR_ID],
        (CPU_CHAR *)"Maintain the motor.",
        (OS_TASK_PTR)task_motor,
        (void *)0,
        (OS_PRIO)3,
        (CPU_STK *)task_stk[TASK_MOTOR_ID],
        (CPU_STK_SIZE)TASK_MOTOR_STK_SIZE / 10,
        (CPU_STK_SIZE)TASK_MOTOR_STK_SIZE,
        (OS_MSG_QTY)0,
        (OS_TICK)0,
        (void *)0,
        (OS_OPT)(OS_OPT_TASK_STK_CHK | OS_OPT_TASK_STK_CLR),
        (OS_ERR *)&err
    );
    assert(err == OS_ERR_NONE);

    OSTaskCreate(
        (OS_TCB *)&task_tcb[TASK_PID_ID],
        (CPU_CHAR *)"pid control",
        (OS_TASK_PTR)task_pid,
        (void *)0,
        (OS_PRIO)4,
        (CPU_STK *)task_stk[TASK_PID_ID],
        (CPU_STK_SIZE)TASK_PID_STK_SIZE / 10,
        (CPU_STK_SIZE)TASK_PID_STK_SIZE,
        (OS_MSG_QTY)0,
        (OS_TICK)0,
        (void *)0,
        (OS_OPT)(OS_OPT_TASK_STK_CHK | OS_OPT_TASK_STK_CLR),
        (OS_ERR *)&err
    );
    assert(err == OS_ERR_NONE);

    OSTaskCreate(
        (OS_TCB *)&task_tcb[TASK_CONTROL_ID],
        (CPU_CHAR *)"Control the movement.",
        (OS_TASK_PTR)task_control,
        (void *)0,
        (OS_PRIO)5,
        (CPU_STK *)task_stk[TASK_CONTROL_ID],
        (CPU_STK_SIZE)TASK_CONTROL_STK_SIZE / 10,
        (CPU_STK_SIZE)TASK_CONTROL_STK_SIZE,
        (OS_MSG_QTY)0,
        (OS_TICK)0,
        (void *)0,
        (OS_OPT)(OS_OPT_TASK_STK_CHK | OS_OPT_TASK_STK_CLR),
        (OS_ERR *)&err
    );
    assert(err == OS_ERR_NONE);

    OSTaskCreate(
        (OS_TCB *)&task_tcb[TASK_UI_ID],
        (CPU_CHAR *)"Implement business logic.",
        (OS_TASK_PTR)task_UI,
        (void *)0,
        (OS_PRIO)6,
        (CPU_STK *)task_stk[TASK_UI_ID],
        (CPU_STK_SIZE)TASK_UI_STK_SIZE / 10,
        (CPU_STK_SIZE)TASK_UI_STK_SIZE,
        (OS_MSG_QTY)0,
        (OS_TICK)0,
        (void *)0,
        (OS_OPT)(OS_OPT_TASK_STK_CHK | OS_OPT_TASK_STK_CLR),
        (OS_ERR *)&err
    );
    assert(err == OS_ERR_NONE);

    OSTaskCreate(
        (OS_TCB *)&task_tcb[TASK_COMM_ID],
        (CPU_CHAR *)"Communication with serial port",
        (OS_TASK_PTR)task_comm,
        (void *)0,
        (OS_PRIO)7,
        (CPU_STK *)task_stk[TASK_COMM_ID],
        (CPU_STK_SIZE)TASK_COMM_STK_SIZE / 10,
        (CPU_STK_SIZE)TASK_COMM_STK_SIZE,
        (OS_MSG_QTY)0,
        (OS_TICK)0,
        (void *)0,
        (OS_OPT)(OS_OPT_TASK_STK_CHK | OS_OPT_TASK_STK_CLR),
        (OS_ERR *)&err
    );
    assert(err == OS_ERR_NONE);
}

/* global states */

static int32_t realtime_force;
static int32_t saved_pulses;
#define pulses_in_timer                                                  \
    (Gpio_ReadOutputIO(GpioPortB, GpioPin1) ? Adt_GetCount(M0P_ADTIM6) : \
                                              -Adt_GetCount(M0P_ADTIM6))
#define realtime_pulses (saved_pulses + pulses_in_timer)

enum {
    LOW_FREQUENCY_RANGE,
    HIGH_FREQUENCY_RANGE,
} current_frequency_range;
static struct {
    float current_freq;
    float target_freq;
} motor_state;

LimiterState limiter_state;
ControlCommand control_command;
PIDParameter pid_parameter;
MachineState machine_state;

static Deque screen_uart_queue;
static Deque comm_uart_queue;

/* sentences */

SENTENCE
execute_control_command()
{
    switch (control_command.command) {
    case CONTROL_COMMAND_RUN:
        switch (control_command.mode) {
        case CONSTANT_RATE:
            switch (control_command.direction) {
            case DIRECTION_UP:
                motor_state.target_freq = control_command.degree.rate;
                break;
            case DIRECTION_DOWN:
                motor_state.target_freq = -control_command.degree.rate;
                break;
            }
            pid_parameter.mode = PID_NONE;
            break;
        case CONSTANT_FORCE_RATE:
            pid_parameter.ref = (float)control_command.degree.rate_adc
                                * PID_CONTROL_INTERVAL / OS_CFG_TICK_RATE_HZ;
            pid_parameter.mode = PID_FORCE_RATE;
            break;
        case CONSTANT_FORCE:
            pid_parameter.ref = control_command.degree.load;
            pid_parameter.mode = PID_FORCE;
            break;
        }
        break;
    case CONTROL_COMMAND_STOP:
        motor_state.target_freq = 0;
        pid_parameter.mode = PID_NONE;
        break;
    }
}

SENTENCE
update_speed_of_motor()
{
    int dir; /* dir: direction (1: up, 0: stop, -1: down) */
    float acc;

    do { /* determine |dir|, set corresponding pin if neccessary */
        dir = SIGN(motor_state.current_freq);
        if (dir == 0) {
            dir = SIGN(motor_state.target_freq);
            if (dir >= 0) {
                Gpio_ClrIO(GpioPortB, GpioPin1);
            } else {
                Gpio_SetIO(GpioPortB, GpioPin1);
            }
        }
    } while (0);

    do { /* determine |acc| */
        if (dir * (motor_state.target_freq - motor_state.current_freq) >= 0) {
            acc = dir * MOTOR_INC_ACC;
        } else {
            acc = -dir * MOTOR_DEC_ACC;
        }
    } while (0);

    do { /* adjust timer */
        float nf; /* next frequency */

        if (dir == 0) { /* keeping stopping */
            break;
        }

        nf = motor_state.current_freq + acc * MOTOR_CONTROL_INTERVAL / 1000;

        if (SIGN(nf) != dir) { /* turning direction */
            Adt_StopCount(M0P_ADTIM4);
            Adt_StopCount(M0P_ADTIM6);
            saved_pulses += pulses_in_timer;
            Adt_ClearCount(M0P_ADTIM6);
            motor_state.current_freq = 0;
            break;
        }

        if (BETWEEN(
                motor_state.target_freq, motor_state.current_freq, nf
            )) { /* going beyond */
            nf = motor_state.target_freq;
        }

        if (fabs(nf) <= TIMER_LOW_FREQUENCY
            && M0P_ADTIM4->GCONR_f.CKDIV != AdtClkPClk0Div1024) {
            M0P_ADTIM4->GCONR_f.CKDIV = AdtClkPClk0Div1024;
            current_frequency_range = LOW_FREQUENCY_RANGE;
        } else if (fabs(nf) > TIMER_LOW_FREQUENCY
                   && M0P_ADTIM4->GCONR_f.CKDIV != AdtClkPClk0) {
            M0P_ADTIM4->GCONR_f.CKDIV = AdtClkPClk0;
            current_frequency_range = HIGH_FREQUENCY_RANGE;
        }

        do { /* set timer */
            int c;
            c = Sysctrl_GetPClkFreq() / fabs(nf);
            if (current_frequency_range == LOW_FREQUENCY_RANGE) {
                c /= 1024;
            }
            Adt_SetPeriodBuf(M0P_ADTIM4, c);
            Adt_SetCompareValue(M0P_ADTIM4, AdtCompareC, c / 2);
            motor_state.current_freq = nf;
        } while (0);

        if (!M0P_ADTIM4->GCONR_f.START) { /* start timer*/
            Adt_StartCount(M0P_ADTIM4);
        }

    } while (0);
}

/* tasks */

void
task_observe_force(void *p_arg)
{
    OS_ERR err;
    CPU_TS ts;

    CPU_SR_ALLOC();

    initCS1237Status();

    while (!cs1237_wait_low())
        ;

    OSTaskSemPost(
        app_task_tcb_of(TASK_OBSERVE_FORCE_ID), OS_OPT_POST_NONE, &err
    );

    while (1) {
        OSTaskSemPend(0, OS_OPT_PEND_BLOCKING, &ts, &err);
        assert(err == OS_ERR_NONE);

        CPU_CRITICAL_ENTER();

        operateCS1237();
        realtime_force = readCS1237ConvertResult();

        Gpio_ClearIrq(GpioPortB, GpioPin9);
        CPU_CRITICAL_EXIT();
    }
}

void
task_motor(void *p_arg)
{
    OS_ERR err;

    CPU_SR_ALLOC();

    do { /* initialize state */
        CPU_CRITICAL_ENTER();

        motor_state.current_freq = 0;
        motor_state.target_freq = 0;
        current_frequency_range = HIGH_FREQUENCY_RANGE;
        limiter_state = LIMITER_NOT_TRIGGERED;

        CPU_CRITICAL_EXIT();
    } while (0);

    while (1) {
        CPU_CRITICAL_ENTER();

        limiter_state = LIMITER_NOT_TRIGGERED;
        if (!Gpio_GetInputIO(GpioPortB, GpioPin10)) {
            limiter_state = LIMITER_LOWER_TRIGGERED;
            if (motor_state.target_freq < 0) {
                motor_state.target_freq = 0;
            }
        }
        if (!Gpio_GetInputIO(GpioPortB, GpioPin11)) {
            limiter_state = LIMITER_UPPER_TRIGGERED;
            if (motor_state.target_freq > 0) {
                motor_state.target_freq = 0;
            }
        }

        if (motor_state.current_freq != motor_state.target_freq) {
            update_speed_of_motor();
        }
        CPU_CRITICAL_EXIT();

        OSTimeDly(MOTOR_CONTROL_INTERVAL, OS_OPT_TIME_DLY, &err);
    }
}

static float
cal_pid(float ipt, bool init)
{
    static float last_err, itg_err;
    float err, pp, pi, pd, out;

    err = pid_parameter.ref - ipt;

    if (init) {
        last_err = err;
        itg_err = 0;
    }

    itg_err += err * PID_CONTROL_INTERVAL / OS_CFG_TICK_RATE_HZ;

    pp = err * pid_parameter.p * 0.001;
    pi = itg_err * pid_parameter.i * 0.0001;
    pd = (err - last_err) * pid_parameter.d;

    out = pp + pi + pd;

    if (out > pid_parameter.max) {
        out = pid_parameter.max;
    }
    if (out < pid_parameter.min) {
        out = pid_parameter.min;
    }
    return out;
}

void
task_pid(void *p_arg)
{
    OS_ERR err;

    CPU_SR_ALLOC();

    do { /* initialize state */
        CPU_CRITICAL_ENTER();
        pid_parameter.mode = PID_NONE;
        CPU_CRITICAL_EXIT();
    } while (0);

    while (1) {
        static enum { NONE, FORCE_RATE, FORCE } state;

        CPU_CRITICAL_ENTER();
        switch (pid_parameter.mode) {
        case PID_NONE:
            state = NONE;
            break;
        case PID_FORCE_RATE:
            do {
                static int32_t last_force;
                last_force = state != FORCE_RATE ? realtime_force : last_force;
                motor_state.target_freq +=
                    cal_pid(realtime_force - last_force, state != FORCE_RATE);
                last_force = realtime_force;
            } while (0);
            state = FORCE_RATE;
            break;
        case PID_FORCE:
            if (SIGN(pid_parameter.ref - pid_parameter.preload)
                    * (realtime_force - pid_parameter.preload)
                < 0) {
                motor_state.target_freq =
                    SIGN(pid_parameter.ref - pid_parameter.preload)
                    * pid_parameter.preload_spd;
            } else {
                motor_state.target_freq =
                    cal_pid(realtime_force, state != FORCE);
            }
            state = FORCE;
            break;
        }
        CPU_CRITICAL_EXIT();

        OSTimeDly(PID_CONTROL_INTERVAL, OS_OPT_TIME_DLY, &err);
    }
}

void
task_control(void *p_arg)
{
    OS_ERR err;
    CPU_TS ts;

    CPU_SR_ALLOC();

    while (1) {
        OSTaskSemPend(0, OS_OPT_PEND_BLOCKING, &ts, &err);

        CPU_CRITICAL_ENTER();

        execute_control_command();

        CPU_CRITICAL_EXIT();
    }
}

void
task_UI(void *p_arg)
{
    OS_ERR err;

    CPU_SR_ALLOC();

    do { /* initialize state */
        CPU_CRITICAL_ENTER();

        screen_uart_queue = new_deque();

        CPU_CRITICAL_EXIT();
    } while (0);

    init_ui();

    Uart_ClrStatus(M0P_UART1, UartRC);    // 清接收请求
    Uart_EnableIrq(M0P_UART1, UartRxIrq); ///< 使能串口接收中断

    while (1) {
        do { /* update realtime information */
            static OS_TICK last_update;

            if (OSTimeGet(&err) - last_update < 100) {
                break;
            }
            last_update = OSTimeGet(&err);

            CPU_CRITICAL_ENTER();
            machine_state.force = realtime_force;
            machine_state.pulses = realtime_pulses;
            machine_state.limiter = limiter_state;
            CPU_CRITICAL_EXIT();

            update_view();
        } while (0);

        do { /* handle input from user */
            uint8_t *f_r;

            while (1) { /* try to get a frame, and store to |f_r| */
                bool has_new_data = false;
                uint8_t data;

                CPU_CRITICAL_ENTER();
                has_new_data = !is_empty_deque(screen_uart_queue);
                if (has_new_data) {
                    data = (uint8_t)(ptrdiff_t)pop_front(screen_uart_queue);
                }
                CPU_CRITICAL_EXIT();

                if (!has_new_data) {
                    break;
                }

                f_r = build_screen_frame(data);

                if (f_r != NULL) {
                    CPU_CRITICAL_ENTER();
                    clear_deque(screen_uart_queue);
                    CPU_CRITICAL_EXIT();
                    handle_user_input(f_r);
                }
            }
        } while (0);

        OSTimeDly(10, OS_OPT_TIME_DLY, &err);
    }
}

static void
task_comm(void *p_arg)
{
    OS_ERR err;

    CPU_SR_ALLOC();

    do { /* initialize state */
        CPU_CRITICAL_ENTER();

        comm_uart_queue = new_deque();

        CPU_CRITICAL_EXIT();
    } while (0);

    LPUart_ClrStatus(M0P_LPUART0, LPUartRC);
    LPUart_EnableIrq(M0P_LPUART0, LPUartRxIrq);

    while (1) {
        do { /* handle command from USB */

            while (1) { /* try to get a frame, and store to |f_r| */
                bool has_new_data = false;
                uint8_t data;

                CPU_CRITICAL_ENTER();
                has_new_data = !is_empty_deque(comm_uart_queue);
                if (has_new_data) {
                    data = (uint8_t)(ptrdiff_t)pop_front(comm_uart_queue);
                }
                CPU_CRITICAL_EXIT();

                if (!has_new_data) {
                    break;
                }

                LPUart_SendData(M0P_LPUART0, data);
            }
        } while (0);
        OSTimeDly(100, OS_OPT_TIME_DLY, &err);
    }
}

/* interrupts */

void
PortB_IRQHandler(void)
{
    OS_ERR err;

    CPU_SR_ALLOC();

    CPU_CRITICAL_ENTER();
    OSIntEnter();
    CPU_CRITICAL_EXIT();

    if (Gpio_GetIrqStatus(GpioPortB, GpioPin9)) {
        Gpio_ClearIrq(GpioPortB, GpioPin9);
        OSTaskSemPost(
            app_task_tcb_of(TASK_OBSERVE_FORCE_ID), OS_OPT_POST_NONE, &err
        );
        assert(err == OS_ERR_NONE);
    }
    OSIntExit();
}

void
Uart1_IRQHandler(void)
{
    uint8_t u8RxData;

    CPU_SR_ALLOC();

    CPU_CRITICAL_ENTER();
    OSIntEnter();
    CPU_CRITICAL_EXIT();

    if (Uart_GetStatus(M0P_UART1, UartRC)) {
        Uart_ClrStatus(M0P_UART1, UartRC);      // 清中断状态位
        u8RxData = Uart_ReceiveData(M0P_UART1); // 接收数据字节
        push_back(screen_uart_queue, VALUE(u8RxData));
    }

    OSIntExit();
}

void
LpUart0_IRQHandler(void)
{
    uint8_t u8RxData;

    CPU_SR_ALLOC();

    CPU_CRITICAL_ENTER();
    OSIntEnter();
    CPU_CRITICAL_EXIT();

    if (LPUart_GetStatus(M0P_LPUART0, LPUartRC)) {
        LPUart_ClrStatus(M0P_LPUART0, LPUartRC);      // 清中断状态位
        u8RxData = LPUart_ReceiveData(M0P_LPUART0); // 接收数据字节
        push_back(comm_uart_queue, VALUE(u8RxData));
    }

    OSIntExit();
}

void
Tim6_IRQHandler(void)
{
    CPU_SR_ALLOC();

    CPU_CRITICAL_ENTER();
    OSIntEnter();
    CPU_CRITICAL_EXIT();

    if (Adt_GetIrqFlag(M0P_ADTIM6, AdtOVFIrq)) {
        Adt_ClearIrqFlag(M0P_ADTIM6, AdtOVFIrq);
        if (Gpio_ReadOutputIO(GpioPortB, GpioPin1)) {
            saved_pulses += PULSE_COUNTER_PERIOD;
        } else {
            saved_pulses -= PULSE_COUNTER_PERIOD;
        }
    } else {
        Adt_ClearAllIrqFlag(M0P_ADTIM6);
    }

    OSIntExit();
}
