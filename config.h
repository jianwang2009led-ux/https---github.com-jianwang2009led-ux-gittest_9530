/*
 * @Author: ChipTool Auto Generated
 * @Date: 2026-06-02 20:31:14
 * @FilePath: config.h.template
 * @Description: 配置头文件。集中定义引脚、时间参数、触发阈值和功能开关。
 *
 * Copyright (c) 2025 by ChipTool, All Rights Reserved.
 */
#ifndef _CONFIG_H_
#define _CONFIG_H_

#include "mcu.h"

//==========================================================================
//
//  引脚定义和硬件连接说明
//
//==========================================================================
/*
 * XC8P9530 SOP8 引脚图（按当前程序功能标注）
 *
 *              +------------+
 * VDD      1  |            |  8  GND
 * P65/PIR  2  |            |  7  P60/UART调试
 * P64/CDS  3  |  XC8P9530  |  6  P61/备用
 * P63/备用 4  |            |  5  P62/LED PWM
 *              +------------+
 *
 * Pin1/VDD : 电源正
 * Pin2/P65 : PIR信号，双向IO；读取PIR完成标志和串行数据，也输出读取时序
 * Pin3/P64 : CDS光敏输入，比较器正输入，结果通过CMPOUT读取
 * Pin4/P63 : 备用；同时复用RST/VPP，当前程序未使用
 * Pin5/P62 : LED PWM输出，TC1硬件PWM，PWMDTL控制亮度
 * Pin6/P61 : 备用，当前程序未使用
 * Pin7/P60 : UART调试输出，UART_EN=true时启用
 * Pin8/GND : 电源地
 *
 * GPIO方向配置见mcu.c的gpio_init()；比较器配置见cmp_init()；PWM配置见pwm_init()。
 */

#define Model_233C 0
#define Model_233F 1
#define Model_233L 2

// ----- PIR引脚相关宏定义 -------------------------------------------------------
#define PIR_MODEL Model_233C
#if (PIR_MODEL == Model_233F)
#undef SYSTEM_TIME_UPDATE
#define SYSTEM_TIME_UPDATE() TC0C += 139
#endif
#define PIR_GPIO_NO (uint8_t)5
#define PIR_IN_REG() PORT6_5
#define PIR_OUT_REG(x) PORT6_5 = x
#define PIR_DIR_IN(bit) IOCP_W_OR(P6CON, bit)
#define PIR_DIR_OUT(bit) IOCP_W_AND(P6CON, bit)
#define PIR_DIR_IN_RAM(x) bit_set(x, PIR_GPIO_NO)
#define PIR_DIR_OUT_RAM(x) bit_reset(x, PIR_GPIO_NO)

// ----- 光敏引脚相关宏定义 -------------------------------------------------------
#define PS_IN_REG() CMPOUT
#define PS_LEVEL_MODE 0  // 0=低电平使能（黑夜），1=高电平使能（黑夜）

// ----- LED引脚/PWM相关宏定义 ----------------------------------------------------
#define LED_PWM_GET_REG() PWMDTL

#define LED_PWM_SET_REG(x)                                                                                             \
    if (PWMDTL != x)                                                                                                   \
    {                                                                                                                  \
        PWMDTL = x;                                                                                                    \
    }

// ----- 串口调试引脚相关宏定义 ----------------------------------------------------
#define UART_OUT_REG(x) PORT6_0 = x /* 用于调试 */

//==========================================================================
//
//  功能参数配置
//
//==========================================================================

// ----- 时间参数宏定义 -------------------------------------------------------
#define LED_WORK_TIME (uint16_t)(30 * SYSTEM_BASE_FREQUENCY)       // LED工作时间
#define LED_LOCK_TIME (uint8_t)(3 * SYSTEM_BASE_FREQUENCY)         // LED封锁时间
#define PS_CHECK_TIME (uint8_t)(1 * SYSTEM_BASE_FREQUENCY)         // 光敏确认时间
#define PIR_LOST_WINDOWS_TIME (uint8_t)(3 * SYSTEM_BASE_FREQUENCY) // PIR窗口时间
#define LED_PREHEAT_TIME (uint16_t)(10 * SYSTEM_BASE_FREQUENCY)     // LED上电预热时间

// ----- 触发阈值相关宏定义 --------------------------------------------------------
#define PIR_THRESHOLD (int16_t)15   // PIR正/负一级触发阈值
#define PIR_THRESHOLD_2 (int16_t)30 // PIR正/负二级强触发阈值，超过后直接满足触发次数
#define PIR_COUNT 1                // 达到该脉冲数后触发LED逻辑

// ----- LED参数相关宏定义 -------------------------------------------------------
#define LED_PWM_PERIOD 250
#define LED_PWM_MAX 250
#define LED_SOFT_START false     // 渐亮渐灭使能
#define LED_SOFT_CLOSE 0
#define LED_SOFT_RISE 1
#define LED_SOFT_HOLD 2
#define LED_SOFT_FALL 3
#define LED_PREHEAT_ENABLE true // LED预热使能
#define LED_OFF 0
#define LED_ON 1
#define LED_FADE_OFF 2 // LED渐灭
#define LED_FADE_ON 3  // LED渐亮
#define LED_PWM_FADE_IN_TIME (uint8_t)(2.5 * SYSTEM_BASE_FREQUENCY)
#define LED_PWM_FADE_AWAY_TIME (uint8_t)(1.5 * SYSTEM_BASE_FREQUENCY)
#define LED_PWM_FADE_IN_SPLIT (uint8_t)(LED_PWM_FADE_IN_TIME / 2)
#define LED_PWM_FADE_AWAY_SPLIT (uint8_t)(LED_PWM_FADE_AWAY_TIME / 2)

// ----- 串口参数相关宏定义 --------------------------------------------------------
#define UART_EN false

// ----- 逻辑控制参数宏定义 --------------------------------------------------------
#define RESET_TIMER_ON_TRIGGER true // 每次感应后重新计时
#define IGNORE_PHOTOSENSOR true     // LED输出时忽略光敏检测

//==========================================================================
//
//  休眠函数操作
//
//==========================================================================
#if (PIR_MODEL == Model_233F)
#define MCU_SLEEP()                                                                                                    \
    {                                                                                                                  \
    }
#else
#define MCU_SLEEP()                                                                                                    \
    if ((LED_PWM_GET_REG() == 0) && (PIR_IN_REG() == GPIO_PIN_LOW))                                                    \
    {                                                                                                                  \
        CMPEN = 0;                                                                                                     \
        CMPEN = 0;                                                                                                     \
        CMPEN = 0;                                                                                                     \
        sleep();                                                                                                       \
        CMPEN = 1;                                                                                                     \
    }
#endif
#endif /* _CONFIG_H_ */
