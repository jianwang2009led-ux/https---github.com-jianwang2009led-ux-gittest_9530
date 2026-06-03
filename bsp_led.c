/*
 * @Author: ChipTool Auto Generated
 * @Date: 2026-06-02 20:31:14
 * @FilePath: bsp_led.c
 * @Description: LED驱动代码。通过PWM占空比控制LED关闭、常亮、渐亮和渐灭。
 *
 * Copyright (c) 2025 by ChipTool, All Rights Reserved.
 */
#include "bsp_led.h"

/*
 * 函数功能：
 * 根据mode更新LED PWM占空比。
 * LED_OFF      ：熄灭
 * LED_ON       ：常亮
 * LED_FADE_OFF ：逐步减小占空比，实现渐灭
 * LED_FADE_ON  ：逐步增大占空比，实现渐亮
 */
void bsp_led_ctrl(uint8_t mode)
{
    g_data8 = LED_PWM_GET_REG();
    if (mode == LED_OFF)
    {
        g_data8 = 0;
    }
    else if (mode == LED_ON)
    {
        g_data8 = LED_PWM_MAX;
    }
#if (LED_SOFT_START == 1)
    else if (mode == LED_FADE_OFF)
    {
        if (g_data8 > LED_PWM_FADE_AWAY_SPLIT)
        {
            g_data8 -= 3;
        }
        else if (g_data8 >= 2)
        {
            g_data8 -= 2;
        }
        else if (g_data8)
        {
            g_data8 = 0;
        }
    }
    else if (mode == LED_FADE_ON)
    {
        if (g_data8 < LED_PWM_FADE_IN_SPLIT * 2)
        {
            g_data8 += 2;
        }
        else if (g_data8 < LED_PWM_MAX)
        {
            g_data8++;
        }
    }
#endif
    LED_PWM_SET_REG(g_data8);
}
