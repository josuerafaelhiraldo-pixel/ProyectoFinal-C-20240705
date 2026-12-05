/* servo.c - Servo de la valvula en PA5 (TIM2 canal 1, PWM de 20 ms). */
#include "servo.h"
#include "stm32f4xx_hal.h"
#include "tim.h"
#include "app_config.h"

static bool s_open;

bool Servo_Init(void)
{
    s_open = false;
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, SERVO_CLOSED_US);     /* antes de arrancar: nace cerrada */
    return HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1) == HAL_OK;
}

void Servo_Set(bool open)
{
    if (open != s_open) {
        s_open = open;
        __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, open ? SERVO_OPEN_US : SERVO_CLOSED_US);
    }
}

bool Servo_IsOpen(void)
{
    return s_open;
}
