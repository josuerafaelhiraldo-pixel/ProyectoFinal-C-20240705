/* tim_callbacks.c - Reparte los callbacks de temporizador del HAL entre los modulos.
 * El HAL llama a un solo HAL_TIM_PeriodElapsedCallback y a un solo HAL_TIM_IC_CaptureCallback
 * para todos los temporizadores: aqui se decide a quien le toca cada uno. */
#include "stm32f4xx_hal.h"
#include "tim.h"
#include "tick.h"
#include "hcsr04.h"

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM6) {
        Tick_OnIrq();                   /* base de tiempo de 1 ms */
    } else if (htim->Instance == TIM3) {
        Hcsr04_OnPeriod();              /* fin del periodo de 100 ms del HC-SR04 */
    } else {
        /* otros temporizadores no usan este callback */
    }
}

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
    if ((htim->Instance == TIM3) && (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1)) {
        Hcsr04_OnCapture((uint16_t)HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1));
    }
}
