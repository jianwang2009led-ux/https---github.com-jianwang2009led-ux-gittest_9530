/*
 * @Author: ChipTool Auto Generated
 * @Date: 2026-06-02 20:31:14
 * @FilePath: app.c.template
 * @Description: 主程序代码。负责PIR触发判断、光敏判定、LED点亮/关闭计时和休眠调度。
 *
 * Copyright (c) 2025 by ChipTool, All Rights Reserved.
 */
#include "app.h"

//测试GIT  //TOdo 2026.6.3
//----- 前向声明 -----------------------------------------------------
//
void app_system_time(void);
void app_process(void);
void app_pir_process(void);

//
//----- 全局变量 -----------------------------------------------------
//
uint8_t g_pir_sign;                  // PIR方向标记：0=无方向，1=正方向，2=负方向
uint8_t g_pir_count = 0;             // PIR有效脉冲计数
uint8_t g_pir_lost_windows_time = 0; // PIR丢失窗口时间计数
uint8_t g_led_lock_time;             // LED关闭后的封锁时间
uint16_t g_led_work_time;            // LED满亮工作时间
uint16_t g_led_preheat_time;         // LED上电预热时间
#if (LED_SOFT_START == true)
uint8_t g_led_fade_time;             // LED渐亮/渐灭时间计数
uint8_t g_led_state;                 // LED状态：0=关闭，1=渐亮中，2=满亮，3=渐灭中
#endif

//
//----- 主函数 -----------------------------------------------------
//

/*
 * 函数功能：
 * 1. 初始化MCU、GPIO、定时器、比较器和PWM。
 * 2. 按配置执行LED上电预热或设置初始封锁时间。
 * 3. 主循环中等待PIR采样有效，再依次处理PIR、应用逻辑、系统计时和休眠。
 */
void main(void)
{
    mcu_init();
#if (LED_PREHEAT_ENABLE == true) // 是否开启上电预热
    g_led_preheat_time = LED_PREHEAT_TIME;
#if (LED_SOFT_START == true)
    bsp_led_ctrl(LED_FADE_ON);
#else
    bsp_led_ctrl(LED_ON);
#endif
#else
#if (PIR_MODEL != Model_233F)
    g_led_lock_time = LED_LOCK_TIME;
#else
    g_led_lock_time = 0;
#endif
#endif
    for (;;)
    {
        if (drv_pir_get_data())
        {
            cwdt();
            app_pir_process();
            app_process();
            app_system_time();
            MCU_SLEEP();
        }
    }
}

//
//----- 系统时间处理 -----------------------------------------------------
//

/*
 * 函数功能：
 * 1. 每个系统节拍递减预热、封锁、点亮和渐变计时。
 * 2. 预热阶段保持LED点亮，并在预热结束时关闭或渐灭。
 * 3. LED工作时间到期后关闭LED，并重新进入封锁时间。
 */
void app_system_time(void)
{
    // LED预热时间处理
    if (g_led_preheat_time)
    {
        g_led_preheat_time--;
        g_led_lock_time = LED_LOCK_TIME;
#if (LED_SOFT_START == true)
        if (g_led_preheat_time <= LED_PWM_FADE_AWAY_TIME)
        {
            bsp_led_ctrl(LED_FADE_OFF);
        }
        else
        {
            bsp_led_ctrl(LED_FADE_ON);
        }
#else
        if (g_led_preheat_time == 0)
        {
            bsp_led_ctrl(LED_OFF);
        }
#endif
        return;
    }

    // LED封锁时间处理
    if (g_led_lock_time)
    {
        g_led_lock_time--;
    }

#if (LED_SOFT_START == true)
    switch (g_led_state)
    {
        case LED_SOFT_RISE: // 渐亮中
            if (g_led_fade_time)
            {
                g_led_fade_time--;
                bsp_led_ctrl(LED_FADE_ON);
            }
            else
            {
                // 渐亮完成，进入满亮阶段。
                bsp_led_ctrl(LED_ON);
                g_led_state = LED_SOFT_HOLD;
            }
            break;

        case LED_SOFT_HOLD: // 满亮中
            if (g_led_work_time)
            {
                g_led_work_time--;
            }
            else
            {
                // 满亮时间结束，进入渐灭阶段。
                g_led_fade_time = LED_PWM_FADE_AWAY_TIME;
                g_led_state = LED_SOFT_FALL;
            }
            break;

        case LED_SOFT_FALL: // 渐灭中
            if (g_led_fade_time)
            {
                g_led_fade_time--;
                bsp_led_ctrl(LED_FADE_OFF);
            }
            else
            {
                // 渐灭完成，关闭LED并进入封锁时间。
                bsp_led_ctrl(LED_OFF);
                g_led_state = LED_SOFT_CLOSE;
                g_led_lock_time = LED_LOCK_TIME;
            }
            break;

        default: // LED关闭状态
            break;
    }
#else
    if (g_led_work_time)
    {
        g_led_work_time--;
        if (g_led_work_time == 0)
        {
            bsp_led_ctrl(LED_OFF);
            g_led_lock_time = LED_LOCK_TIME;
        }
    }
#endif
}

//
//----- 应用逻辑处理 -----------------------------------------------------
//

/*
 * 函数功能：
 * 1. 读取光敏状态，判断当前是否允许点灯。
 * 2. PIR有效触发后，根据LED当前状态启动点亮或刷新满亮计时。
 * 3. 支持“触发后重新计时”和“LED亮时忽略光敏”的配置。
 */
void app_process(void)
{
    g_i = bsp_ps_get_data(); // 读取光敏：1=黑夜，0=临界，2=白天

    if (g_pir_count >= PIR_COUNT) // PIR触发
    {
        g_pir_count = 0;
#if (LED_SOFT_START == true)
        // 渐亮渐灭模式
        if (g_led_state == LED_SOFT_HOLD) // LED正在满亮
        {
#if (RESET_TIMER_ON_TRIGGER == true)
#if (IGNORE_PHOTOSENSOR == true)
            g_i = 1; // LED已亮时忽略光敏，允许刷新计时。
#endif
            if (g_i == 1)
            {
                g_led_work_time = LED_WORK_TIME; // 重置满亮时间
            }
#endif
        }
        else if (g_led_state == LED_SOFT_CLOSE) // LED关闭
        {
            if (g_i == 1) // 光敏判定为黑夜
            {
                if (g_led_lock_time == 0) // 封锁时间已结束
                {
                    // 启动渐亮，设置渐亮时间和满亮时间。
                    g_led_fade_time = LED_PWM_FADE_IN_TIME;
                    g_led_work_time = LED_WORK_TIME;
                    g_led_state = LED_SOFT_RISE;
                    bsp_led_ctrl(LED_FADE_ON);
                }
            }
        }
#else
        // 非渐亮渐灭模式
        if (g_led_work_time) // LED正在点亮
        {
#if (RESET_TIMER_ON_TRIGGER == true)
#if (IGNORE_PHOTOSENSOR == true)
            g_i = 1; // LED已亮时忽略光敏，允许刷新计时。
#endif
            if (g_i == 1)
            {
                g_led_work_time = LED_WORK_TIME; // 重置满亮时间
            }
#endif
        }
        else // LED关闭
        {
            if (g_i == 1) // 光敏判定为黑夜
            {
                if (g_led_lock_time == 0) // 封锁时间已结束
                {
                    g_led_work_time = LED_WORK_TIME;
                    bsp_led_ctrl(LED_ON);
                }
            }
        }
#endif
    }
}

//
//----- PIR处理 -----------------------------------------------------
//

/*
 * 函数功能：
 * 1. 根据PIR采样值和阈值判断正/负方向脉冲。
 * 2. 在窗口时间内累计不同方向的有效脉冲，达到PIR_COUNT后触发应用逻辑。
 * 3. 封锁时间内清除PIR计数，避免LED刚熄灭后立即再次触发。
 */
void app_pir_process(void)
{
    // 每次超过正/负阈值都会刷新窗口时间；没有超过阈值则递减窗口时间。
    // 使用方向标记判断是否出现正负方向变化。
    // 如果处于LED封锁时间内，则清除所有PIR计数。
#if (PIR_MODEL == Model_233F)
    if (DRV_PIR_DATA() > PIR_THRESHOLD)
    {
        g_pir_lost_windows_time = PIR_LOST_WINDOWS_TIME;
        g_pir_count = PIR_COUNT;
        g_pir_sign = 1;
    }
    else
    {
        if (g_pir_lost_windows_time)
        {
            g_pir_lost_windows_time--;
        }
        else
        {
            g_pir_count = 0;
            g_pir_sign = 0;
        }
    }
#else
    if (DRV_PIR_DATA() > PIR_THRESHOLD) // PIR数据大于正阈值
    {
        g_pir_lost_windows_time = PIR_LOST_WINDOWS_TIME; // 重置窗口时间
        if (DRV_PIR_DATA() > PIR_THRESHOLD_2)             // 强正向信号直接满足触发次数
        {
            g_pir_count = PIR_COUNT;
        }
        if (g_pir_sign != 1)                             // 判断方向
        {
            g_pir_count++;  // 脉冲计数
            g_pir_sign = 1; // 标记正方向
        }
    }
    else if (DRV_PIR_DATA() < -PIR_THRESHOLD) // PIR数据小于负阈值
    {
        g_pir_lost_windows_time = PIR_LOST_WINDOWS_TIME; // 重置窗口时间
        if (DRV_PIR_DATA() < -PIR_THRESHOLD_2)            // 强负向信号直接满足触发次数
        {
            g_pir_count = PIR_COUNT;
        }
        if (g_pir_sign != 2)                             // 判断极性或方向
        {
            g_pir_count++;  // 脉冲计数
            g_pir_sign = 2; // 标记负方向
        }
    }
    else // PIR数据未超过正负阈值
    {
        if (g_pir_lost_windows_time) // 窗口时间未结束
        {
            g_pir_lost_windows_time--;
        }
        else // 窗口时间结束
        {
            g_pir_count = 0; // 清零脉冲计数
            g_pir_sign = 0;  // 清除方向标记
        }
    }
#endif
    if (g_led_lock_time) // LED处于封锁时间
    {
        g_pir_count = 0; // 清零脉冲计数
        g_pir_sign = 0;  // 清除方向标记
    }
}
