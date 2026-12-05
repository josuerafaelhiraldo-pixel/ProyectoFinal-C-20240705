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

/* ---- HC-SR04 (distancia): TRIG por PWM de TIM3 canal 2, ECHO por captura de TIM3 canal 1 ----
 * TIM3 cuenta a 500 kHz (PSC = 167: una cuenta = 2 us) y se reinicia cada 100 ms (ARR = 49999).
 * El canal 2 en modo PWM1 con pulso de 6 cuentas da 12 us de TRIG al comienzo de cada periodo.
 * Estos valores salen de la configuracion de CubeMX (ProyectoFinal.ioc): si se cambian alla, hay
 * que cambiarlos aqui. */
#define HC_PERIOD_MS            100U    /* entre disparos; el periodo de TIM3 */
#define HC_TICK_US              2U      /* microsegundos por cuenta de TIM3 */
#define HC_TIMEOUT_MS           38U     /* sin eco en este tiempo: sin lectura (el sensor lo da si no ve nada) */
#define HC_MIN_ECHO_US          116U    /* 2 cm: un eco mas corto no es una lectura valida */
#define HC_MAX_ECHO_US          23200U  /* 4 m, el alcance del sensor: un eco mas largo no es valido */
#define HC_MISS_LIMIT           3U      /* periodos seguidos sin eco valido para declarar SIN LECTURA */

/* ---- Filtro: mediana de las ultimas CTL_WINDOW distancias validas ---- */
#define CTL_WINDOW              5U

/* ---- LED RGB externo (una resistencia por color) ----
 * Verde = normal, azul = bomba encendida, rojo = alarma. */
#ifndef RGB_COMMON_ANODE
#define RGB_COMMON_ANODE        0       /* 1 si el LED RGB es de anodo comun (se enciende con nivel bajo) */
#endif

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
_Static_assert(HC_MIN_ECHO_US < HC_MAX_ECHO_US, "rango del eco");
_Static_assert(HC_MAX_ECHO_US < (HC_TIMEOUT_MS * 1000U), "el eco mas largo valido cabe en el tiempo limite");
_Static_assert(HC_TIMEOUT_MS < HC_PERIOD_MS, "el eco debe terminar antes del siguiente disparo");
_Static_assert(((HC_PERIOD_MS * 1000U) / HC_TICK_US) <= 65536U, "el contador de 16 bits de TIM3 debe contar el periodo");
_Static_assert(HC_MISS_LIMIT >= 1U, "al menos un periodo sin eco");
_Static_assert((CTL_WINDOW >= 1U) && (CTL_WINDOW <= 9U), "ventana de la mediana");

#endif /* APP_CONFIG_H */
