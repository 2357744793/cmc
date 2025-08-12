/******************************************************************************
 * @file     startup_ARMCM0plus.c
 * @brief    CMSIS-Core(M) Device Startup File for a Cortex-M0+ Device
 * @version  V3.0.0
 * @date     06. April 2023
 ******************************************************************************/
/*
 * Copyright (c) 2009-2023 Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the License); you may
 * not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an AS IS BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "hc32l19x.h"

/*----------------------------------------------------------------------------
  External References
 *----------------------------------------------------------------------------*/
extern uint32_t __INITIAL_SP;

extern __NO_RETURN void __PROGRAM_START(void);

/*----------------------------------------------------------------------------
  Internal References
 *----------------------------------------------------------------------------*/
__NO_RETURN void Reset_Handler(void);
void Default_Handler(void);

extern void OS_CPU_PendSVHandler(void);
extern void OS_CPU_SysTickHandler(void);

/*----------------------------------------------------------------------------
  Exception / Interrupt Handler
 *----------------------------------------------------------------------------*/
/* Exceptions */
void NMI_Handler(void) __attribute__((weak, alias("Default_Handler")));
void HardFault_Handler(void) __attribute__((weak));
void SVC_Handler(void) __attribute__((weak, alias("Default_Handler")));

void PORTA_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void PORTB_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void PORTC_E_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void PORTD_F_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void DMAC_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void TIM3_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void UART0_2_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void UART1_3_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void LPUART0_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void LPUART1_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void SPI0_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void SPI1_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void I2C0_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void I2C1_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void TIM0_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void TIM1_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void TIM2_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void LPTIM0_1_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void TIM4_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void TIM5_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void TIM6_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void PCA_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void WDT_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void RTC_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void ADC_DAC_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void PCNT_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void VC0_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void VC1_2_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void LVD_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void LCD_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void FLASH_RAM_IRQHandler(void)
    __attribute__((weak, alias("Default_Handler")));
void CLKTRIM_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));

/*----------------------------------------------------------------------------
  Exception / Interrupt Vector table
 *----------------------------------------------------------------------------*/

#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpedantic"
#endif

extern const VECTOR_TABLE_Type __VECTOR_TABLE[48];
const VECTOR_TABLE_Type __VECTOR_TABLE[48] __VECTOR_TABLE_ATTRIBUTE = {
    (VECTOR_TABLE_Type)(&__INITIAL_SP), /*     Initial Stack Pointer */
    Reset_Handler, /*     Reset Handler */
    NMI_Handler, /* -14 NMI Handler */
    HardFault_Handler, /* -13 Hard Fault Handler */
    0, /*     Reserved */
    0, /*     Reserved */
    0, /*     Reserved */
    0, /*     Reserved */
    0, /*     Reserved */
    0, /*     Reserved */
    0, /*     Reserved */
    SVC_Handler, /*  -5 SVCall Handler */
    0, /*     Reserved */
    0, /*     Reserved */
    OS_CPU_PendSVHandler, /*  -2 PendSV Handler */
    OS_CPU_SysTickHandler, /*  -1 SysTick Handler */

    PORTA_IRQHandler,
    PORTB_IRQHandler,
    PORTC_E_IRQHandler,
    PORTD_F_IRQHandler,
    DMAC_IRQHandler,
    TIM3_IRQHandler,
    UART0_2_IRQHandler,
    UART1_3_IRQHandler,
    LPUART0_IRQHandler,
    LPUART1_IRQHandler,
    SPI0_IRQHandler,
    SPI1_IRQHandler,
    I2C0_IRQHandler,
    I2C1_IRQHandler,
    TIM0_IRQHandler,
    TIM1_IRQHandler,
    TIM2_IRQHandler,
    LPTIM0_1_IRQHandler,
    TIM4_IRQHandler,
    TIM5_IRQHandler,
    TIM6_IRQHandler,
    PCA_IRQHandler,
    WDT_IRQHandler,
    RTC_IRQHandler,
    ADC_DAC_IRQHandler,
    PCNT_IRQHandler,
    VC0_IRQHandler,
    VC1_2_IRQHandler,
    LVD_IRQHandler,
    LCD_IRQHandler,
    FLASH_RAM_IRQHandler,
    CLKTRIM_IRQHandler,
};

#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

/*----------------------------------------------------------------------------
  Reset Handler called on controller reset
 *----------------------------------------------------------------------------*/
__NO_RETURN void
Reset_Handler(void)
{
    SystemInit(); /* CMSIS System Initialization */
    __PROGRAM_START(); /* Enter PreMain (C library entry point) */
}

#if defined(__ARMCC_VERSION) && (__ARMCC_VERSION >= 6010050)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wmissing-noreturn"
#endif

/*----------------------------------------------------------------------------
  Hard Fault Handler
 *----------------------------------------------------------------------------*/
void
HardFault_Handler(void)
{
    while (1)
        ;
}

/*----------------------------------------------------------------------------
  Default Handler for Exceptions / Interrupts
 *----------------------------------------------------------------------------*/
void
Default_Handler(void)
{
    while (1)
        ;
}

#if defined(__ARMCC_VERSION) && (__ARMCC_VERSION >= 6010050)
#pragma clang diagnostic pop
#endif
