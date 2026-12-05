/* hcsr04.h - Sensor de distancia HC-SR04 con TIM3.
 *
 * TIM3 cuenta a 500 kHz (2 us por cuenta) y se reinicia cada 100 ms. El canal 2 (PA7) en modo
 * PWM genera el pulso de TRIG de 12 us al comienzo de cada periodo, sin intervencion del
 * programa. El canal 1 (PA6) esta en captura de entrada y mide el ancho del pulso de ECHO.
 *
 * Contextos:
 *   main : Hcsr04_Init, Hcsr04_Poll
 *   ISR  : Hcsr04_OnCapture y Hcsr04_OnPeriod (las llama tim_callbacks.c desde TIM3_IRQHandler).
 *          Solo guardan datos: el calculo de distancia y el nivel se hacen en main. */
#ifndef HCSR04_H
#define HCSR04_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    HC_NONE = 0,    /* todavia no hay resultado nuevo */
    HC_ECHO,        /* eco valido: *echo_us trae el ancho en microsegundos */
    HC_NOECHO       /* sin eco, o fuera de rango (ver HC_MIN_ECHO_US y HC_MAX_ECHO_US) */
} HcResult;

/* Arranca el PWM de TRIG, la captura de ECHO y la interrupcion de periodo. Despues de
 * MX_TIM3_Init. Devuelve false si el HAL no pudo arrancar algun canal. */
bool Hcsr04_Init(void);

/* Devuelve el resultado del ultimo periodo terminado, una sola vez; despues HC_NONE hasta que
 * termine el siguiente (cada 100 ms). */
HcResult Hcsr04_Poll(uint32_t *echo_us);

/* Solo para la interrupcion de TIM3. */
void Hcsr04_OnCapture(uint16_t counter);    /* flanco capturado en el canal 1 */
void Hcsr04_OnPeriod(void);                 /* desborde de TIM3: cierra el periodo y arma el siguiente */

#endif /* HCSR04_H */
