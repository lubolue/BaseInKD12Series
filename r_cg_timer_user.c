/***********************************************************************************************************************
* DISCLAIMER
* This software is supplied by Renesas Electronics Corporation and is only intended for use with Renesas products.
* No other uses are authorized. This software is owned by Renesas Electronics Corporation and is protected under all
* applicable laws, including copyright laws. 
* THIS SOFTWARE IS PROVIDED "AS IS" AND RENESAS MAKES NO WARRANTIES REGARDING THIS SOFTWARE, WHETHER EXPRESS, IMPLIED
* OR STATUTORY, INCLUDING BUT NOT LIMITED TO WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
* NON-INFRINGEMENT.  ALL SUCH WARRANTIES ARE EXPRESSLY DISCLAIMED.TO THE MAXIMUM EXTENT PERMITTED NOT PROHIBITED BY
* LAW, NEITHER RENESAS ELECTRONICS CORPORATION NOR ANY OF ITS AFFILIATED COMPANIES SHALL BE LIABLE FOR ANY DIRECT,
* INDIRECT, SPECIAL, INCIDENTAL OR CONSEQUENTIAL DAMAGES FOR ANY REASON RELATED TO THIS SOFTWARE, EVEN IF RENESAS OR
* ITS AFFILIATES HAVE BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES.
* Renesas reserves the right, without notice, to make changes to this software and to discontinue the availability 
* of this software. By using this software, you agree to the additional terms and conditions found by accessing the 
* following link:
* http://www.renesas.com/disclaimer
*
* Copyright (C) 2011, 2023 Renesas Electronics Corporation. All rights reserved.
***********************************************************************************************************************/

/***********************************************************************************************************************
* File Name    : r_cg_timer_user.c
* Version      : CodeGenerator for RL78/G13 V2.05.07.02 [17 Nov 2023]
* Device(s)    : R5F100GG
* Tool-Chain   : CCRL
* Description  : This file implements device driver for TAU module.
* Creation Date: 2025/11/28
***********************************************************************************************************************/

/***********************************************************************************************************************
Includes
***********************************************************************************************************************/
#include "r_cg_macrodriver.h"
#include "r_cg_timer.h"
/* Start user code for include. Do not edit comment generated here */

extern volatile uint16_t g_pwm_counter;
extern volatile uint16_t g_pwm_period;
extern volatile uint16_t g_pwm_duty;
extern volatile uint8_t g_pwm_enabled;
/* End user code. Do not edit comment generated here */
#include "r_cg_userdefine.h"

/***********************************************************************************************************************
Pragma directive
***********************************************************************************************************************/
#pragma interrupt r_tau0_channel0_interrupt(vect=INTTM00)
#pragma interrupt r_tau0_channel2_interrupt(vect=INTTM02)
#pragma interrupt r_tau0_channel3_interrupt(vect=INTTM03)
/* Start user code for pragma. Do not edit comment generated here */
/* End user code. Do not edit comment generated here */

/***********************************************************************************************************************
Global variables and functions
***********************************************************************************************************************/
/* Start user code for global. Do not edit comment generated here */

extern volatile uint16_t g_pwm_counter;
extern volatile uint16_t g_pwm_period;
extern volatile uint16_t g_pwm_duty;
extern volatile uint8_t g_pwm_enabled;
extern volatile uint16_t  g_uart1_tx_count; 

extern uint16_t g_adc_result;

/* 新增：与主循环通信的标志与快照 */
extern volatile uint8_t  g_request_print;   /* ISR -> main 请求打印 */
extern volatile uint16_t g_adc_snapshot;    /* 截取当前 ADC 值 */
extern volatile uint8_t  g_print_pct;       /* 要打印的百分比 (0,10,..90,99) */

static uint16_t g_prev_duty = 0xFFFF;
static const uint16_t g_duty_table[10] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
/* End user code. Do not edit comment generated here */

/***********************************************************************************************************************
* Function Name: r_tau0_channel0_interrupt
* Description  : This function is INTTM00 interrupt service routine.
* Arguments    : None
* Return Value : None
***********************************************************************************************************************/
static void __near r_tau0_channel0_interrupt(void)
{
    /* Start user code. Do not edit comment generated here */
  
    /* Software PWM generation on P17 (13us interrupt) */
    if(g_pwm_enabled)
    {
        g_pwm_counter++;
        if(g_pwm_counter >= g_pwm_period)
        {
            g_pwm_counter = 0;
        }
        
        /* Set P17 based on duty cycle */
        if(g_pwm_counter < g_pwm_duty)
        {
            P1_bit.no7 = 1;  /* P17 = HIGH */
        }
        else
        {
            P1_bit.no7 = 0;  /* P17 = LOW */
        }
    }
    else
    {
        P1_bit.no7 = 0;  /* PWM disabled, output LOW */
    }
    
    /* 当占空比变化且匹配我们关心的步进时，只设置打印请求（不在 ISR 中发送串口） */
    if (g_prev_duty != g_pwm_duty)
    {
        g_prev_duty = g_pwm_duty;

        /* 99% 特判为满占空 */
        if (g_pwm_duty == g_pwm_period)
        {
            g_adc_snapshot = g_adc_result;
            g_print_pct = 99;
            g_request_print = 1;
        }
        else
        {
            for (uint8_t idx = 0; idx < 10; idx++)
            {
                if (g_pwm_duty == g_duty_table[idx])
                {
                    g_adc_snapshot = g_adc_result;
                    g_print_pct = (uint8_t)(idx * 10); /* 0,10,20,...,90 */
                    g_request_print = 1;
                    break;
                }
            }
        }
    }

    /* End user code. Do not edit comment generated here */
}

/***********************************************************************************************************************
* Function Name: r_tau0_channel2_interrupt
* Description  : This function is INTTM02 interrupt service routine.
* Arguments    : None
* Return Value : None
***********************************************************************************************************************/
static void __near r_tau0_channel2_interrupt(void)
{
    /* Start user code. Do not edit comment generated here */
    /* End user code. Do not edit comment generated here */
}

/***********************************************************************************************************************
* Function Name: r_tau0_channel3_interrupt
* Description  : This function is INTTM03 interrupt service routine.
* Arguments    : None
* Return Value : None
***********************************************************************************************************************/
static void __near r_tau0_channel3_interrupt(void)
{
    /* Start user code. Do not edit comment generated here */
    /* End user code. Do not edit comment generated here */
}

/* Start user code for adding. Do not edit comment generated here */
/* End user code. Do not edit comment generated here */
