/* hcsr04.c - Sensor de distancia HC-SR04 (TIM3: canal 2 en PWM para TRIG, canal 1 en captura).
 *
 * Un periodo de 100 ms:
 *   1. TIM3 vuelve a 0: el canal 2 pone TRIG en alto 12 us (6 cuentas) por hardware, y la
 *      interrupcion de desborde (Hcsr04_OnPeriod) cierra el periodo anterior y arma la captura
 *      esperando el flanco de subida.
 *   2. El sensor sube ECHO cuando termina de emitir y lo baja cuando regresa el sonido. El ancho
 *      del pulso es el viaje de ida y vuelta.
 *   3. La interrupcion de captura (Hcsr04_OnCapture) guarda la cuenta del flanco de subida, cambia
 *      el flanco que dispara la captura a bajada y, en el segundo flanco, guarda el ancho.
 *   4. En el siguiente desborde, OnPeriod valida el ancho y deja el resultado para Hcsr04_Poll.
 *      Si no llego el flanco de bajada, el resultado es "sin eco".
 * El eco empieza mas de 200 us despues del TRIG y dura menos de 38 ms, asi que siempre cabe dentro
 * del periodo y el contador no da la vuelta en medio del pulso. */
#include "hcsr04.h"
#include "app_config.h"
#include "stm32f4xx_hal.h"
#include "tim.h"            /* htim3 (lo genera CubeMX) */

typedef enum {
    CAP_IDLE = 0,       /* ignora capturas */
    CAP_WAIT_RISE,
    CAP_WAIT_FALL,
    CAP_DONE
} CapState;

/* Los escribe la ISR; main solo lee (en una seccion critica corta). */
static volatile CapState   s_cap;
static volatile uint16_t   s_tRise;     /* cuenta de TIM3 en el flanco de subida */
static volatile uint16_t   s_width;     /* ancho del eco en cuentas (valido con CAP_DONE) */
static volatile HcResult   s_result;
static volatile uint32_t   s_resultUs;

static void set_polarity(uint32_t polarity)
{
    __HAL_TIM_SET_CAPTUREPOLARITY(&htim3, TIM_CHANNEL_1, polarity);
}

bool Hcsr04_Init(void)
{
    bool ok = true;

    s_result   = HC_NONE;
    s_resultUs = 0U;
    s_cap      = CAP_WAIT_RISE;         /* el primer periodo ya mide */
    set_polarity(TIM_INPUTCHANNELPOLARITY_RISING);
    __HAL_TIM_CLEAR_FLAG(&htim3, TIM_FLAG_CC1 | TIM_FLAG_UPDATE);

    if (HAL_TIM_IC_Start_IT(&htim3, TIM_CHANNEL_1) != HAL_OK) {
        ok = false;
    }
    if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2) != HAL_OK) {
        ok = false;
    }
    __HAL_TIM_ENABLE_IT(&htim3, TIM_IT_UPDATE);     /* interrupcion de desborde (cierra el periodo) */
    return ok;
}

HcResult Hcsr04_Poll(uint32_t *echo_us)
{
    uint32_t pm = __get_PRIMASK();
    HcResult r;

    __disable_irq();
    r = s_result;
    if (r != HC_NONE) {
        *echo_us = s_resultUs;
        s_result = HC_NONE;
    }
    __set_PRIMASK(pm);
    return r;
}

/* ---- Contexto de interrupcion ---- */

void Hcsr04_OnCapture(uint16_t counter)
{
    if (s_cap == CAP_WAIT_RISE) {
        s_tRise = counter;
        s_cap = CAP_WAIT_FALL;
        set_polarity(TIM_INPUTCHANNELPOLARITY_FALLING);
    } else if (s_cap == CAP_WAIT_FALL) {
        s_width = (uint16_t)(counter - s_tRise);
        s_cap = CAP_DONE;
    } else {
        /* sin medida en curso: se ignora el flanco */
    }
}

void Hcsr04_OnPeriod(void)
{
    /* 1. Cierra el periodo que termina. */
    if (s_cap == CAP_DONE) {
        uint32_t us = (uint32_t)s_width * HC_TICK_US;

        if ((us >= HC_MIN_ECHO_US) && (us <= HC_MAX_ECHO_US)) {
            s_resultUs = us;
            s_result = HC_ECHO;
        } else {
            s_result = HC_NOECHO;
        }
    } else {
        s_result = HC_NOECHO;           /* no hubo flanco de bajada (o ni siquiera de subida) */
    }

    /* 2. Arma el periodo que empieza (TRIG ya salio por hardware con este mismo desborde). */
    set_polarity(TIM_INPUTCHANNELPOLARITY_RISING);
    __HAL_TIM_CLEAR_FLAG(&htim3, TIM_FLAG_CC1);     /* descarta una captura vieja */
    s_cap = CAP_WAIT_RISE;
}
