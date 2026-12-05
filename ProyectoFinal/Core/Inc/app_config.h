/* app_config.h - Configuracion del control de nivel de un tanque (NUCLEO-F446RE).
 * Periodos, limites y valores por defecto en un solo lugar. No incluye el HAL: asi los
 * modulos puros (cmd, line, fmt, settings) se pueden probar en el PC. Los pines estan en
 * main.h (los genera CubeMX). */
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* ---- Tiempos. Base de tiempo: SysTick a 1 kHz (HAL_GetTick) ---- */
#define APP_TELEMETRY_MS        1000U   /* una linea de telemetria por segundo */

/* ---- Tanque: nivel en porcentaje, distancias del sensor en cm ----
 * El sensor mira hacia abajo desde arriba del tanque: mas cerca = mas lleno.
 *   EMPTY_CM = distancia con el tanque vacio (0 %)    FULL_CM = distancia con el tanque lleno (100 %) */
#define TANK_EMPTY_DEFAULT_CM   30U
#define TANK_FULL_DEFAULT_CM    5U
#define TANK_EMPTY_MIN_CM       10U
#define TANK_EMPTY_MAX_CM       200U
#define TANK_FULL_MIN_CM        2U

/* ---- Bomba con histeresis: se enciende en LOW o menos, se apaga en HIGH o mas ---- */
#define PUMP_LOW_DEFAULT_PCT    30U
#define PUMP_HIGH_DEFAULT_PCT   80U

/* ---- Alarmas por nivel ---- */
#define ALM_CRITICAL_PCT        10U     /* nivel critico: por debajo de este valor */
#define ALM_OVERFLOW_PCT        95U     /* riesgo de desborde: por encima de este valor */

/* LOW debe quedar por encima de la alarma critica y HIGH por debajo de la de desborde; asi la
 * bomba trabaja siempre dentro del rango sin alarma. */
#define PUMP_LOW_MIN_PCT        ALM_CRITICAL_PCT
#define PUMP_HIGH_MAX_PCT       ALM_OVERFLOW_PCT

/* ---- UART: USART2 (puerto serie virtual del ST-LINK), 115200 8N1 ---- */
#define APP_LINE_MAX            32U     /* caracteres por linea, sin el terminador */
#define APP_RX_BUF_SIZE         128U    /* potencia de 2 */
#define APP_TX_BUF_SIZE         512U    /* potencia de 2 */
#define APP_LINE_OUT_MAX        96U     /* mayor linea de salida (telemetria o respuesta) */

/* ---- Comprobaciones en tiempo de compilacion ---- */
_Static_assert((APP_RX_BUF_SIZE & (APP_RX_BUF_SIZE - 1U)) == 0U, "APP_RX_BUF_SIZE debe ser potencia de 2");
_Static_assert((APP_TX_BUF_SIZE & (APP_TX_BUF_SIZE - 1U)) == 0U, "APP_TX_BUF_SIZE debe ser potencia de 2");
_Static_assert(TANK_FULL_DEFAULT_CM < TANK_EMPTY_DEFAULT_CM, "lleno debe estar mas cerca del sensor que vacio");
_Static_assert(TANK_FULL_DEFAULT_CM >= TANK_FULL_MIN_CM, "FULL por defecto fuera de rango");
_Static_assert((TANK_EMPTY_DEFAULT_CM >= TANK_EMPTY_MIN_CM) && (TANK_EMPTY_DEFAULT_CM <= TANK_EMPTY_MAX_CM),
               "EMPTY por defecto fuera de rango");
_Static_assert(PUMP_LOW_DEFAULT_PCT < PUMP_HIGH_DEFAULT_PCT, "la histeresis necesita LOW < HIGH");
_Static_assert(PUMP_LOW_DEFAULT_PCT >= PUMP_LOW_MIN_PCT, "LOW por defecto debajo del limite");
_Static_assert(PUMP_HIGH_DEFAULT_PCT <= PUMP_HIGH_MAX_PCT, "HIGH por defecto encima del limite");
_Static_assert(ALM_CRITICAL_PCT < ALM_OVERFLOW_PCT, "rango de alarmas");

#endif /* APP_CONFIG_H */
