#include "debugging.h"

#include <cpu.h>
#include <hash_table.h>
#include <os.h>
#include <reent.h>

#include "adt.h"
#include "ddl.h"
#include "flash.h"
#include "gpio.h"
#include "i2c.h"
#include "uart.h"
#include "lpuart.h"

#include "os_app_hooks.h"

#include "app_cfg.h"
#include "prose.h"

#include "light.h"

#include "PCF8563.h"
#include "datetime.h"
#include "UART_screen.h"

OS_TCB AppTaskStartTCB;
CPU_STK AppTaskStartStk[TASK_START_STK_SIZE];
void AppTaskStart(void *p_arg);

SENTENCE
initialize_clock(void)
{
    en_flash_waitcycle_t enWaitCycle;
    stc_sysctrl_clk_cfg_t stcClkCfg;
    stc_sysctrl_pll_cfg_t stcPLLCfg;

    SysTick->LOAD =
        (uint32_t)(SystemCoreClock - 1UL); /* set reload register */
    SysTick->VAL = 0UL; /* Load the SysTick Counter Value */
    SysTick->CTRL =
        SysTick_CTRL_CLKSOURCE_Msk
        | SysTick_CTRL_ENABLE_Msk; /* Enable SysTick IRQ and SysTick Timer */

    Gpio_SetAnalogMode(GpioPortF, GpioPin0);
    Gpio_SetAnalogMode(GpioPortF, GpioPin1);
    Sysctrl_SetXTHFreq(SysctrlXthFreq8_16MHz);

    DDL_ZERO_STRUCT(stcClkCfg);
    stcClkCfg.enClkSrc = SysctrlClkXTH;
    Sysctrl_ClkInit(&stcClkCfg);

    enWaitCycle = FlashWaitCycle1;
    Flash_WaitCycle(enWaitCycle);

    DDL_ZERO_STRUCT(stcPLLCfg);
    stcPLLCfg.enInFreq = SysctrlPllInFreq6_12MHz;
    stcPLLCfg.enOutFreq = SysctrlPllOutFreq36_48MHz;
    stcPLLCfg.enPllClkSrc = SysctrlPllXthXtal;
    stcPLLCfg.enPllMul = SysctrlPllMul6;
    Sysctrl_SetPLLFreq(&stcPLLCfg);

    DDL_ZERO_STRUCT(stcClkCfg);
    stcClkCfg.enClkSrc = SysctrlClkPLL;
    stcClkCfg.enHClkDiv = SysctrlHclkDiv1;
    stcClkCfg.enPClkDiv = SysctrlPclkDiv2;
    Sysctrl_ClkInit(&stcClkCfg);
}

SENTENCE
initialize_gpio_pins_for_printer(void)
{
    stc_gpio_cfg_t stcGpioCfg;

    DDL_ZERO_STRUCT(stcGpioCfg);

    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);

    stcGpioCfg.enDir = GpioDirOut;
    stcGpioCfg.bOutputVal = TRUE;
    Gpio_Init(GpioPortA, GpioPin9, &stcGpioCfg);
    Gpio_SetAfMode(GpioPortA, GpioPin9, GpioAf1);
    stcGpioCfg.enDir = GpioDirIn;
    Gpio_Init(GpioPortA, GpioPin10, &stcGpioCfg);
    Gpio_SetAfMode(GpioPortA, GpioPin10, GpioAf1);
}

SENTENCE
initialize_uart_driver_for_printer(void)
{
    stc_uart_cfg_t stcCfg;

    DDL_ZERO_STRUCT(stcCfg);

    Sysctrl_SetPeripheralGate(SysctrlPeripheralUart0, TRUE);

    stcCfg.enRunMode = UartMskMode1;
    stcCfg.enStopBit = UartMsk1bit;
    stcCfg.stcBaud.u32Baud = 9600;
    stcCfg.stcBaud.enClkDiv = UartMsk8Or16Div; // 通道采样分频配置
    stcCfg.stcBaud.u32Pclk = Sysctrl_GetPClkFreq();
    Uart_Init(M0P_UART0, &stcCfg);

    Uart_ClrStatus(M0P_UART0, UartRC); // 清接收请求
    Uart_ClrStatus(M0P_UART0, UartTC); // 清发送请求
    Uart_DisableIrq(M0P_UART0, UartRxIrq); ///< 使能串口接收中断
    Uart_DisableIrq(M0P_UART0, UartTxIrq); ///< 使能串口接收中断
}

SENTENCE
initialize_gpio_pins_for_screen(void)
{
    stc_gpio_cfg_t stcGpioCfg;

    DDL_ZERO_STRUCT(stcGpioCfg);

    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);

    stcGpioCfg.enDir = GpioDirOut;
    stcGpioCfg.bOutputVal = TRUE;
    Gpio_Init(GpioPortA, GpioPin2, &stcGpioCfg);
    Gpio_SetAfMode(GpioPortA, GpioPin2, GpioAf1); // 配置PA02 端口为URART1_TX

    stcGpioCfg.enDir = GpioDirIn;
    Gpio_Init(GpioPortA, GpioPin3, &stcGpioCfg);
    Gpio_SetAfMode(GpioPortA, GpioPin3, GpioAf1); // 配置PA03 端口为URART1_RX
}

SENTENCE
initialize_uart_driver_for_screen(void)
{
    stc_uart_cfg_t stcCfg;

    DDL_ZERO_STRUCT(stcCfg);

    Sysctrl_SetPeripheralGate(SysctrlPeripheralUart1, TRUE);

    stcCfg.enRunMode = UartMskMode1;
    stcCfg.enStopBit = UartMsk1bit;
    stcCfg.stcBaud.u32Baud = 115200;
    stcCfg.stcBaud.enClkDiv = UartMsk8Or16Div; // 通道采样分频配置
    stcCfg.stcBaud.u32Pclk = Sysctrl_GetPClkFreq();
    Uart_Init(M0P_UART1, &stcCfg);

    Uart_ClrStatus(M0P_UART1, UartRC); // 清接收请求
    Uart_DisableIrq(M0P_UART1, UartRxIrq); ///< 使能串口接收中断
    EnableNvic(UART1_3_IRQn, IrqLevel3, TRUE); ///< 系统中断使能
}

SENTENCE
initialize_gpio_pins_for_eeprom(void)
{
    stc_gpio_cfg_t stcGpioCfg;

    DDL_ZERO_STRUCT(stcGpioCfg);

    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);

    stcGpioCfg.enDir = GpioDirOut; ///< 端口方向配置->输出
    stcGpioCfg.enOD = GpioOdEnable; ///< 端口开漏输出配置->开漏输出使能
    stcGpioCfg.bOutputVal = TRUE;

    Gpio_Init(GpioPortB, GpioPin6, &stcGpioCfg);
    Gpio_Init(GpioPortB, GpioPin7, &stcGpioCfg);

    Gpio_SetAfMode(GpioPortB, GpioPin6, GpioAf1);
    Gpio_SetAfMode(GpioPortB, GpioPin7, GpioAf1);
}

SENTENCE
initialize_i2c_driver_for_eeprom(void)
{
    stc_i2c_cfg_t stcI2cCfg;

    DDL_ZERO_STRUCT(stcI2cCfg);

    Sysctrl_SetPeripheralGate(SysctrlPeripheralI2c0, TRUE);

    stcI2cCfg.u32Pclk = Sysctrl_GetPClkFreq();
    stcI2cCfg.u32Baud = 100000;
    stcI2cCfg.enMode = I2cMasterMode;
    I2C_Init(M0P_I2C0, &stcI2cCfg);
}

SENTENCE
initialize_gpio_pins_for_pcf8563(void)
{
    stc_gpio_cfg_t stcGpioCfg;

    DDL_ZERO_STRUCT(stcGpioCfg);

    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);

    stcGpioCfg.enDir = GpioDirOut; ///< 端口方向配置->输出
    stcGpioCfg.enOD = GpioOdEnable; ///< 端口开漏输出配置->开漏输出使能
    stcGpioCfg.bOutputVal = TRUE;

    Gpio_Init(GpioPortA, GpioPin11, &stcGpioCfg);
    Gpio_Init(GpioPortA, GpioPin12, &stcGpioCfg);

    Gpio_SetAfMode(GpioPortA, GpioPin11, GpioAf3);
    Gpio_SetAfMode(GpioPortA, GpioPin12, GpioAf3);
}

SENTENCE
initialize_i2c_driver_for_pcf8563(void)
{
    stc_i2c_cfg_t stcI2cCfg;

    DDL_ZERO_STRUCT(stcI2cCfg);

    Sysctrl_SetPeripheralGate(SysctrlPeripheralI2c1, TRUE);

    stcI2cCfg.u32Pclk = Sysctrl_GetPClkFreq();
    stcI2cCfg.u32Baud = 100000;
    stcI2cCfg.enMode = I2cMasterMode;
    I2C_Init(M0P_I2C1, &stcI2cCfg);
}

SENTENCE
initialize_gpio_pins_for_force_sensor(void)
{
    stc_gpio_cfg_t stcGpioCfg;

    DDL_ZERO_STRUCT(stcGpioCfg);

    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);

    stcGpioCfg.enDir = GpioDirOut;
    Gpio_Init(GpioPortB, GpioPin8, &stcGpioCfg);
    stcGpioCfg.enDir = GpioDirIn;
    Gpio_Init(GpioPortB, GpioPin9, &stcGpioCfg);

    Gpio_SetIO(GpioPortB, GpioPin9);

    Gpio_ClearIrq(GpioPortB, GpioPin9);
    Gpio_EnableIrq(GpioPortB, GpioPin9, GpioIrqFalling);
}

SENTENCE
initialize_gpio_pins_for_motor(void)
{
    stc_gpio_cfg_t stcGpioCfg;

    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);

    DDL_ZERO_STRUCT(stcGpioCfg);
    stcGpioCfg.enDir = GpioDirOut;

    Gpio_Init(GpioPortB, GpioPin1, &stcGpioCfg);
    Gpio_Init(GpioPortB, GpioPin2, &stcGpioCfg);

    Gpio_SetAfMode(GpioPortB, GpioPin1, GpioAf0);
    Gpio_SetAfMode(GpioPortB, GpioPin2, GpioAf4);
}

SENTENCE
initialize_timer4_for_motor()
{
    stc_adt_basecnt_cfg_t stcAdtBaseCntCfg;
    stc_adt_CHxX_port_cfg_t stcAdtTIM4ACfg;
    stc_adt_irq_trig_cfg_t stcAdtIrqTrigCfg;

    DDL_ZERO_STRUCT(stcAdtBaseCntCfg);
    DDL_ZERO_STRUCT(stcAdtTIM4ACfg);
    DDL_ZERO_STRUCT(stcAdtIrqTrigCfg);

    Sysctrl_SetPeripheralGate(
        SysctrlPeripheralAdvTim, TRUE
    ); // ADT外设时钟使能

    stcAdtBaseCntCfg.enCntMode = AdtSawtoothMode; // 锯齿波模式
    stcAdtBaseCntCfg.enCntDir = AdtCntUp;
    stcAdtBaseCntCfg.enCntClkDiv = AdtClkPClk0;
    Adt_Init(M0P_ADTIM4, &stcAdtBaseCntCfg);

    Adt_SetPeriod(M0P_ADTIM4, 0x4000); // 周期设置
    Adt_SetCompareValue(
        M0P_ADTIM4, AdtCompareA, 0x2000
    ); // 通用比较基准值寄存器A设置

    Adt_SetPeriodBuf(M0P_ADTIM4, 0x4000);
    Adt_SetCompareValue(M0P_ADTIM4, AdtCompareC, 0x2000);

    Adt_EnableValueBuf(M0P_ADTIM4, AdtCHxA, TRUE);

    stcAdtTIM4ACfg.enCap = AdtCHxCompareOutput; // 比较输出
    stcAdtTIM4ACfg.bOutEn = TRUE; // CHA输出使能
    stcAdtTIM4ACfg.enPerc =
        AdtCHxPeriodLow; // 计数值与周期匹配时CHA电平保持不变
    stcAdtTIM4ACfg.enCmpc =
        AdtCHxCompareHigh; // 计数值与比较值A匹配时，CHA电平翻转
    stcAdtTIM4ACfg.enStaStp =
        AdtCHxStateSelSS; // CHA起始结束电平由STACA与STPCA控制
    stcAdtTIM4ACfg.enStaOut = AdtCHxPortOutLow; // CHA起始电平为低
    stcAdtTIM4ACfg.enStpOut = AdtCHxPortOutLow; // CHA结束电平为低
    Adt_CHxXPortCfg(M0P_ADTIM4, AdtCHxA, &stcAdtTIM4ACfg); // 端口CHA配置

    stcAdtIrqTrigCfg.bAdtCntMatchATrigEn = 1;
    Adt_IrqTrigCfg(
        M0P_ADTIM4, &stcAdtIrqTrigCfg
    ); // TIM5 比较中断A触发AOS事件使能
}

SENTENCE
initialize_timer6_for_motor_pulse_counter(void)
{
    stc_adt_basecnt_cfg_t stcAdtBaseCntCfg;
    stc_adt_aos_trig_cfg_t stcAdtAosTrigCfg;

    DDL_ZERO_STRUCT(stcAdtBaseCntCfg);
    DDL_ZERO_STRUCT(stcAdtAosTrigCfg);

    Sysctrl_SetPeripheralGate(SysctrlPeripheralAdvTim, TRUE);

    stcAdtBaseCntCfg.enCntMode = AdtSawtoothMode;
    stcAdtBaseCntCfg.enCntDir = AdtCntUp;
    stcAdtBaseCntCfg.enCntClkDiv = AdtClkPClk0;
    Adt_Init(M0P_ADTIM6, &stcAdtBaseCntCfg);
    Adt_SetPeriod(M0P_ADTIM6, PULSE_COUNTER_PERIOD);

    stcAdtAosTrigCfg.enAos0TrigSrc = AdtAosxTrigSelTim4Int;
    Adt_AosTrigCfg(&stcAdtAosTrigCfg);

    Adt_CfgHwStart(M0P_ADTIM6, AdtHwTrigAos0);
    Adt_EnableHwStart(M0P_ADTIM6);
    Adt_CfgHwCntUp(M0P_ADTIM6, AdtHwCntAos0);

    Adt_ClearAllIrqFlag(M0P_ADTIM6);
    Adt_CfgIrq(M0P_ADTIM6, AdtOVFIrq, TRUE);
    EnableNvic(ADTIM6_IRQn, IrqLevel2, TRUE);
}

SENTENCE
initialize_gpio_pins_for_limiter(void)
{
    stc_gpio_cfg_t stcGpioCfg;

    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);

    DDL_ZERO_STRUCT(stcGpioCfg);
    stcGpioCfg.enDir = GpioDirIn;
    stcGpioCfg.enPu = TRUE;

    Gpio_Init(GpioPortB, GpioPin10, &stcGpioCfg);
    Gpio_Init(GpioPortB, GpioPin11, &stcGpioCfg);
}

SENTENCE
initialize_gpio_pins_for_usb()
{
    stc_gpio_cfg_t stcGpioCfg;

    DDL_ZERO_STRUCT(stcGpioCfg);

    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);

    stcGpioCfg.enDir = GpioDirOut;
    stcGpioCfg.bOutputVal = TRUE;
    Gpio_Init(GpioPortC, GpioPin4, &stcGpioCfg);
    Gpio_SetAfMode(GpioPortC, GpioPin4, GpioAf1);

    stcGpioCfg.enDir = GpioDirIn;
    Gpio_Init(GpioPortC, GpioPin5, &stcGpioCfg);
    Gpio_SetAfMode(GpioPortC, GpioPin5, GpioAf1);
}

SENTENCE
initialize_lpuart_driver_for_usb()
{
    stc_lpuart_cfg_t stcCfg;

    DDL_ZERO_STRUCT(stcCfg);

    Sysctrl_SetPeripheralGate(SysctrlPeripheralLpUart0, TRUE);

    ///< LPUART 初始化
    stcCfg.enStopBit = LPUart1bit;                   ///< 1停止位
    stcCfg.enMmdorCk = LPUartEven;                   ///< 偶校验
    stcCfg.stcBaud.enSclkSel = LPUartMskPclk;        ///< 传输时钟源
    stcCfg.stcBaud.u32Sclk = Sysctrl_GetPClkFreq();  ///< PCLK获取
    stcCfg.stcBaud.enSclkDiv = LPUartMsk4Or8Div;     ///< 采样分频
    stcCfg.stcBaud.u32Baud = 115200;                 ///< 波特率
    stcCfg.enRunMode = LPUartMskMode3;               ///< 工作模式
    LPUart_Init(M0P_LPUART0, &stcCfg);

    ///< LPUART 中断使能
    LPUart_ClrStatus(M0P_LPUART0, LPUartRC); ///< 清接收中断请求
    LPUart_ClrStatus(M0P_LPUART0, LPUartTC); ///< 清发送中断请求
    LPUart_DisableIrq(M0P_LPUART0, LPUartRxIrq); ///< 禁止接收中断
    // LPUart_EnableIrq(M0P_LPUART0, LPUartTxIrq);       ///<使能发送中断
    EnableNvic(LPUART0_IRQn, IrqLevel3, TRUE);      ///< 系统中断使能
}

int
main()
{
    OS_ERR err;

    initialize_clock();

    OSInit(&err);
    assert(err == OS_ERR_NONE);

    // map_tcb_to_impure_data(&AppTaskStartTCB, _impure_ptr);
    OSTaskCreate(
        (OS_TCB *)&AppTaskStartTCB,
        (CPU_CHAR *)"App Task Start",
        (OS_TASK_PTR)AppTaskStart,
        (void *)0,
        (OS_PRIO)5,
        (CPU_STK *)&AppTaskStartStk[0],
        (CPU_STK_SIZE)TASK_START_STK_SIZE / 10,
        (CPU_STK_SIZE)TASK_START_STK_SIZE,
        (OS_MSG_QTY)0,
        (OS_TICK)0,
        (void *)0,
        (OS_OPT)(OS_OPT_TASK_STK_CHK | OS_OPT_TASK_STK_CLR),
        (OS_ERR *)&err
    );

    assert(err == OS_ERR_NONE);
    OSStart(&err);
    assert(err == OS_ERR_NONE);
    return 0;
}

void
AppTaskStart(void *p_arg)
{
    OS_ERR err;

    do /* initialize hardware */
    {
        initialize_gpio_pins_for_printer();
        initialize_uart_driver_for_printer();
        initialize_gpio_pins_for_screen();
        initialize_uart_driver_for_screen();
        initialize_gpio_pins_for_eeprom();
        initialize_i2c_driver_for_eeprom();
        initialize_gpio_pins_for_pcf8563();
        initialize_i2c_driver_for_pcf8563();
        initialize_gpio_pins_for_force_sensor();
        initialize_gpio_pins_for_motor();
        initialize_timer4_for_motor();
        initialize_timer6_for_motor_pulse_counter();
        initialize_gpio_pins_for_limiter();
        initialize_gpio_pins_for_usb();
        initialize_lpuart_driver_for_usb();
    } while (0);
    CPU_Init();
    SysTick_Config(SystemCoreClock / OS_CFG_TICK_RATE_HZ);
    App_OS_SetAllHooks();

#if OS_CFG_STAT_TASK_EN > 0
    OSStatTaskCPUUsageInit(&err);
    assert(err == OS_ERR_NONE);
#endif

     create_tasks();

    EnableNvic(PORTB_IRQn, IrqLevel1, TRUE);

    OSTaskSuspend(NULL, &err);
}
