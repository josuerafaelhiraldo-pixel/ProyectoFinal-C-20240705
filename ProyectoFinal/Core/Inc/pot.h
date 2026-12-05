/* pot.h - Potenciometro en PA0 (ADC1 canal 0), leido por interrupcion.
 *
 * Cada POT_PERIOD_MS se arranca una conversion con HAL_ADC_Start_IT. Al terminar, la interrupcion
 * guarda el valor y avisa; el programa principal nunca espera al ADC.
 *
 * Contextos:
 *   main : Pot_Init, Pot_Service, Pot_Get
 *   ISR  : el callback de fin de conversion del HAL (solo guarda el valor). */
#ifndef POT_H
#define POT_H

#include <stdint.h>

void     Pot_Init(void);                    /* despues de MX_ADC1_Init */
void     Pot_Service(uint32_t now_ms);      /* arranca la siguiente conversion cuando toca */
uint16_t Pot_Get(void);                     /* ultima lectura de 12 bits (0 hasta la primera) */

#endif /* POT_H */
