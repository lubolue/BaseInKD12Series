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
* File Name    : r_main.c
* Version      : CodeGenerator for RL78/G13 V2.05.07.02 [17 Nov 2023]
* Device(s)    : R5F100GG
* Tool-Chain   : CCRL
* Description  : This file implements main function.
* Creation Date: 2025/11/28
***********************************************************************************************************************/

/***********************************************************************************************************************
Includes
***********************************************************************************************************************/
#include "r_cg_macrodriver.h"
#include "r_cg_cgc.h"
#include "r_cg_port.h"
#include "r_cg_serial.h"
#include "r_cg_adc.h"
#include "r_cg_timer.h"
/* Start user code for include. Do not edit comment generated here */
#include <stdio.h>
extern volatile uint16_t g_uart1_tx_count;

uint8_t rx_buffer[250];
uint32_t j;
/* End user code. Do not edit comment generated here */
#include "r_cg_userdefine.h"

/***********************************************************************************************************************
Pragma directive
***********************************************************************************************************************/
/* Start user code for pragma. Do not edit comment generated here */
/* End user code. Do not edit comment generated here */

/***********************************************************************************************************************
Global variables and functions
***********************************************************************************************************************/
/* Start user code for global. Do not edit comment generated here */
volatile uint16_t g_adc_result = 0;    /* ADC 当前采样值（供其他模块 extern 使用） */
volatile uint8_t  g_adc_complete = 0;  /* ADC 完成标志（供其他模块 extern 使用） */

/* ISR -> main 通信变量（中断只写，主循环读取并发送 UART） */
volatile uint8_t  g_request_print = 0;
volatile uint16_t g_adc_snapshot  = 0;
volatile uint8_t  g_print_pct     = 0;

/* 软件 PWM 变量（用于 P1.7） */
volatile uint16_t g_pwm_counter = 0;
volatile uint16_t g_pwm_period  = 10;  /* 分辨率 10，对应约 7.69kHz（13us * 10） */
volatile uint16_t g_pwm_duty    = 0;
volatile uint8_t  g_pwm_enabled = 0;
/* End user code. Do not edit comment generated here */
void R_MAIN_UserInit(void);

/***********************************************************************************************************************
* Function Name: main
* Description  : This function implements main function.
* Arguments    : None
* Return Value : None
***********************************************************************************************************************/
void main(void)
{
    R_MAIN_UserInit();
    /* Start user code. Do not edit comment generated here */
    uint8_t duty_values[] = {0, 10, 20, 30, 40, 50, 60, 70, 80, 90, 99};
    uint16_t duty_value;
    float voltage;
    char msg_buffer[100];
    uint8_t i;
    uint32_t adc_sum;
    uint8_t sample;
    uint32_t timeout;

    /* 保证 P1.7 为推挽输出并初始拉低 */
   
    P1_bit.no7 = 0;

    P1_bit.no0 = 1;
    P4_bit.no1 = 1;

    /* Initialize UART */
    R_UART1_Start();
    R_TAU0_Channel0_Start();  /* Start 13us timer for PWM */

    Debug_Print("=== PWM & ADC Test ===\r\n");
    Debug_Print("PWM: ~7.7kHz on P17 (period=10 ticks)\r\n");
    Debug_Print("ADC: ANI04\r\n");
    Debug_Print("Duty | Voltage\r\n");
    Debug_Print("----------------\r\n");

    while(1U)
    {
        /* 如果 ISR 请求打印，在主循环安全发送 */
        if (g_request_print)
        {
            char buf[80];
            int len;
            uint16_t adc = g_adc_snapshot;
            uint8_t pct = g_print_pct;

            if (pct == 99) {
                len = sprintf(buf, "Duty 99%% | ANI4 ADC=%u\r\n", (unsigned)adc);
            } else {
                len = sprintf(buf, "Duty %2d%% | ANI4 ADC=%u\r\n", (int)pct, (unsigned)adc);
            }

            /* 等待 UART 空闲（按你的驱动逻辑） */
            while (g_uart1_tx_count != 0) { NOP(); }

            R_UART1_Send((uint8_t *)buf, (uint16_t)len);

            /* 清标志，等下一次变化再触发 */
            g_request_print = 0;
        }

        for(i = 0; i < sizeof(duty_values)/sizeof(duty_values[0]); i++){
            uint8_t pct = duty_values[i];

            /* Map百分比到 g_pwm_period 分辨率 */
            if (pct == 0) {
                g_pwm_duty = 0;
            } else if (pct == 99) {
                /* 99% 当作满占空（近似） */
                g_pwm_duty = g_pwm_period;
            } else {
                /* 四舍五入： duty = round(pct * period / 100) */
                g_pwm_duty = (uint16_t)((pct * (uint32_t)g_pwm_period + 50) / 100);
                if (g_pwm_duty > g_pwm_period) g_pwm_duty = g_pwm_period;
            }

            g_pwm_enabled = 1;
            g_pwm_counter = 0;

            /* 等待 100ms 以稳定输出 */
            for(timeout = 0; timeout < 100000UL; timeout++){ NOP(); }

            /* 连续采样 ADC 10 次并平均 */
            adc_sum = 0;
            for(sample = 0; sample < 10; sample++){
                R_ADC_Start();            /* 启动 ADC (采 ANI4) */
                timeout = 0;
                while(timeout < 100UL){ timeout++; } /* 等待采样完成的短延时 */
                R_ADC_Get_Result(&duty_value);
                adc_sum += duty_value;
                for(timeout = 0; timeout < 5000UL; timeout++){ NOP(); }
            }

            duty_value = (uint16_t)(adc_sum / 10U);
            voltage = (float)duty_value / 1023.0f * 3.00f;

            if (pct == 99) {
                sprintf(msg_buffer, "99.4%% | %.3fV\r\n", voltage);
            } else {
                sprintf(msg_buffer, " %2d%% | %.3fV\r\n", (int)pct, voltage);
            }

            Debug_Print(msg_buffer);

            /* 关闭 PWM 输出以免影响后续测量 */
            g_pwm_enabled = 0;
            for(timeout = 0; timeout < 5000UL; timeout++){ NOP(); }
        }

        Debug_Print("----------------\r\n");
        Debug_Print("Complete!\r\n");
        for(timeout = 0; timeout < 8000UL; timeout++){ NOP(); }
    }
    /* End user code. Do not edit comment generated here */
}

/***********************************************************************************************************************
* Function Name: R_MAIN_UserInit
* Description  : This function adds user code before implementing main function.
* Arguments    : None
* Return Value : None
***********************************************************************************************************************/
void R_MAIN_UserInit(void)
{
    /* Start user code. Do not edit comment generated here */
  EI();
  /* End user code. Do not edit comment generated here */
}

/* Start user code for adding. Do not edit comment generated here */
// Serial output function - Use R_UART0_Send function
void Debug_Print(const char *message) {
  // Calculate string length
  uint16_t len = 0;
  const char *temp = message;
  while (*temp++)
    len++;

  // Send string via UART0
  if (len > 0) {
    R_UART1_Send((uint8_t *)message, len);

    // Wait for transmission to complete
    while (g_uart1_tx_count > 0) {
      NOP();
    }
  }
}
/* End user code. Do not edit comment generated here */
