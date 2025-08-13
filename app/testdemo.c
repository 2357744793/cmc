#include "CS1237.h"
#include "UART_screen.h"
#include "UartPrinter.h"
#include "os.h"

#define TEMPERATURE_TASK_SIZE 128
#define CS1237_TASK_SIZE 128
#define UART_SCREEN_TASK_SIZE 256
#define PRINTER_TASK_SIZE 64

static CPU_STK TESK_Temperature[TEMPERATURE_TASK_SIZE];
static CPU_STK TESK_CS1237[CS1237_TASK_SIZE];
static CPU_STK TESK_UARTScreen[UART_SCREEN_TASK_SIZE];
static CPU_STK TESK_PRINTER[PRINTER_TASK_SIZE];

static OS_TCB TemperatureTCB;
static OS_TCB CS1237TaskTCB;
static OS_TCB UARTScreenTaskTCB;
static OS_TCB PrinterTCB;

static void task_CS1237(void);
static void task_temperature_control_test(void);
static void task_printer_test(void);

void create_tasks(void)
{
    OS_ERR err;
    
    OSTaskCreate(
        (OS_TCB *)&TemperatureTCB,
        (CPU_CHAR *)"temperature task",
        (OS_TASK_PTR)task_temperature_control_test,
        (void *)0,
        (OS_PRIO)3,
        (CPU_STK *)&TESK_Temperature[0],
        (CPU_STK_SIZE)TEMPERATURE_TASK_SIZE/10,
        (CPU_STK_SIZE)TEMPERATURE_TASK_SIZE,
        (OS_MSG_QTY)0,
        (OS_TICK)0,
        (void *)0,
        (OS_OPT)(OS_OPT_TASK_STK_CHK | OS_OPT_TASK_STK_CLR),
        (OS_ERR *)&err
    );
    assert(err == OS_ERR_NONE);

    OSTaskCreate(
        (OS_TCB *)&CS1237TaskTCB,
        (CPU_CHAR *)"CS1237 task",
        (OS_TASK_PTR)task_CS1237,
        (void *)0,
        (OS_PRIO)4,
        (CPU_STK *)&TESK_CS1237[0],
        (CPU_STK_SIZE)CS1237_TASK_SIZE/10,
        (CPU_STK_SIZE)CS1237_TASK_SIZE,
        (OS_MSG_QTY)0,
        (OS_TICK)0,
        (void *)0,
        (OS_OPT)(OS_OPT_TASK_STK_CHK | OS_OPT_TASK_STK_CLR),
        (OS_ERR *)&err
    );
    assert(err == OS_ERR_NONE);

    OSTaskCreate(
        (OS_TCB *)&UARTScreenTaskTCB,
        (CPU_CHAR *)"uart screen task",
        (OS_TASK_PTR)UARTScreenTask,
        (void *)0,
        (OS_PRIO)6,
        (CPU_STK *)&TESK_UARTScreen[0],
        (CPU_STK_SIZE)UART_SCREEN_TASK_SIZE/10,
        (CPU_STK_SIZE)UART_SCREEN_TASK_SIZE,
        (OS_MSG_QTY)0,
        (OS_TICK)0,
        (void *)0,
        (OS_OPT)(OS_OPT_TASK_STK_CHK | OS_OPT_TASK_STK_CLR),
        (OS_ERR *)&err
    );
    assert(err == OS_ERR_NONE);

    OSTaskCreate(
        (OS_TCB *)&PrinterTCB,
        (CPU_CHAR *)"uart screen task",
        (OS_TASK_PTR)task_printer_test,
        (void *)0,
        (OS_PRIO)5,
        (CPU_STK *)&TESK_PRINTER[0],
        (CPU_STK_SIZE)PRINTER_TASK_SIZE/10,
        (CPU_STK_SIZE)PRINTER_TASK_SIZE,
        (OS_MSG_QTY)0,
        (OS_TICK)0,
        (void *)0,
        (OS_OPT)(OS_OPT_TASK_STK_CHK | OS_OPT_TASK_STK_CLR),
        (OS_ERR *)&err
    );
    assert(err == OS_ERR_NONE);

}

void task_CS1237(void)
{
    writePrinterBuffer("this is cs1237");
    printerLF();
}

void task_printer_test(void)
{
    writePrinterBuffer("this is printer");
    printerLF();
}

void task_temperature_control_test(void)
{
    writePrinterBuffer("this is temperature");
    printerLF();
}

