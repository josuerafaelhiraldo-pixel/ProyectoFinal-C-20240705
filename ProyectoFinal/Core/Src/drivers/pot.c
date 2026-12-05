/* pot.c - Potenciometro en PA0 (ADC1 canal 0), leido por interrupcion. */
#include "pot.h"
#include <stdbool.h>
#include "stm32f4xx_hal.h"
#include "adc.h"
#include "app_config.h"
#include "sched.h"

static volatile uint16_t s_raw;     /* ISR escribe, main lee: el acceso de 16 bits es atomico */
static volatile bool     s_done;    /* la ISR lo sube al terminar una conversion; main lo baja */
static volatile bool     s_err;     /* la ISR lo sube si el ADC reporta un error */
static bool              s_busy;    /* solo main: hay una conversion en curso */
static uint32_t          s_tStart;  /* instante en que se arranco la conversion en curso */
static uint32_t          s_tNext;   /* proximo instante para arrancar una */

void Pot_Init(void)
{
    s_raw = 0U;
    s_done = false;
    s_err = false;
    s_busy = false;
    s_tStart = 0U;
    s_tNext = HAL_GetTick();
}

void Pot_Service(uint32_t now_ms)
{
    if (s_busy) {
        if (s_done) {
            s_done = false;
            s_busy = false;
        } else if (s_err || ((uint32_t)(now_ms - s_tStart) > POT_TIMEOUT_MS)) {
            /* no termino: se cancela y se vuelve a intentar en el siguiente turno */
            (void)HAL_ADC_Stop_IT(&hadc1);
            s_err = false;
            s_busy = false;
        } else {
            return;     /* todavia convirtiendo */
        }
    }

    if (Sched_Due(&s_tNext, POT_PERIOD_MS, now_ms) != 0U) {
        if (HAL_ADC_Start_IT(&hadc1) == HAL_OK) {
            s_busy = true;
            s_tStart = now_ms;
        }
    }
}

uint16_t Pot_Get(void)
{
    return s_raw;
}

/* ---- Interrupciones del ADC (las llama HAL_ADC_IRQHandler) ---- */

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1) {
        s_raw = (uint16_t)HAL_ADC_GetValue(hadc);
        s_done = true;
    }
}

void HAL_ADC_ErrorCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1) {
        s_err = true;
    }
}
