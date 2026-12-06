/* app_config.h - Configuracion del control de nivel de un tanque (NUCLEO-F446RE).
 * Periodos, limites y valores por defecto en un solo lugar. No incluye el HAL: asi los
 * modulos puros (cmd, line, fmt, settings) se pueden probar en el PC. Los pines estan en
 * main.h (los genera CubeMX). */
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* ---- Tiempos. Base de tiempo: TIM6 a 1 kHz ---- */
#define APP_TICK_MS_PERIOD      1U      /* las tareas de 1 ms (teclado y LCD) corren cada 1 ms */
#define APP_TELEMETRY_MS        1000U   /* una linea de telemetria por segundo */
#define APP_UI_PERIOD_MS        100U    /* el LCD se refresca desde la aplicacion cada 100 ms */
#define APP_MSG_MS              1500U   /* mensajes cortos en el LCD (guardado, valor invalido) */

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

/* ---- Modo SIM: el nivel lo calcula el programa, no el sensor ---- */
#define SIM_PERIOD_MS           100U    /* un paso de simulacion cada 100 ms, igual que el sensor */
#define SIM_START_PCT           50U     /* nivel con que arranca al entrar en SIM */
#define SIM_INFLOW_X100_PER_S   400U    /* bomba encendida: entran 4,00 % del tanque por segundo */
#define SIM_OUTFLOW_X100_PER_S  800U    /* consumo con el potenciometro al maximo: 8,00 % por segundo */
#define SIM_POT_MAX_RAW         4095U   /* ADC de 12 bits */

/* ---- Potenciometro (ADC1, canal 0, PA0) ---- */
#define POT_PERIOD_MS           50U     /* una conversion cada 50 ms, por interrupcion */
#define POT_TIMEOUT_MS          5U      /* una conversion tarda microsegundos: si pasa de esto, se reinicia */

/* ---- Servo de la valvula (TIM2 canal 1, PA5): periodo de 20 ms, ancho en microsegundos ---- */
#define SERVO_CLOSED_US         1000U   /* bomba apagada: valvula cerrada */
#define SERVO_OPEN_US           2000U   /* bomba encendida: valvula abierta */

/* ---- Teclado 4x4 ----
 * Se mira una fila por llamada de 1 ms: un barrido completo dura 4 ms. Una tecla se acepta
 * cuando KP_STABLE_SCANS barridos seguidos dan lo mismo: (7 - 1) * 4 ms = 24 ms >= 20 ms. */
#define KP_ROWS                 4U
#define KP_COLS                 4U
#define KP_ROW_PERIOD_MS        1U
#define KP_STABLE_SCANS         7U
#define KP_QUEUE_SIZE           8U      /* teclas pendientes de leer */
#define KP_MIN_DEBOUNCE_MS      20U

/* Mapa fila x columna. Fila 1 = KP_R1 ... columna 1 = KP_C1. Si el teclado queda
 * conectado en otro orden, solo se cambia esta tabla. */
#define KP_KEYMAP \
    { { '1', '2', '3', 'A' }, \
      { '4', '5', '6', 'B' }, \
      { '7', '8', '9', 'C' }, \
      { '*', '0', '#', 'D' } }

/* ---- LCD 16x2 HD44780 con modulo PCF8574 por I2C ---- */
#define LCD_COLS                16U
#define LCD_ROWS                2U
#define LCD_ADDR_A              0x27U   /* direccion de 7 bits mas comun del PCF8574 */
#define LCD_ADDR_B              0x3FU   /* direccion de 7 bits del PCF8574A */
#define LCD_POWERON_MS          50U     /* espera inicial antes de la secuencia de arranque */
#define LCD_MAX_ERR             4U      /* errores I2C seguidos antes de declarar FALLA del LCD */
#define LCD_XFER_TIMEOUT_MS     20U     /* una transferencia no puede tardar mas que esto */
#define LCD_RETRY_MS            1000U   /* con el LCD en falla, se reintenta cada 1 s */

/* ---- Depuracion por UART ----
 * Con 1, el programa escribe lineas que empiezan con '#' (comentarios para humanos): la tecla
 * pulsada y los cambios de estado del LCD. Pasar a 0 antes de la entrega: asi la UART solo
 * habla el protocolo. */
#ifndef APP_DEBUG
#define APP_DEBUG               0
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
_Static_assert(((KP_STABLE_SCANS - 1U) * KP_ROWS * KP_ROW_PERIOD_MS) >= KP_MIN_DEBOUNCE_MS,
               "el antirrebote del teclado debe ser de al menos 20 ms");
_Static_assert((KP_QUEUE_SIZE & (KP_QUEUE_SIZE - 1U)) == 0U, "KP_QUEUE_SIZE debe ser potencia de 2");
_Static_assert(KP_ROWS * KP_COLS <= 16U, "la matriz del teclado cabe en 16 bits");
_Static_assert(HC_MIN_ECHO_US < HC_MAX_ECHO_US, "rango del eco");
_Static_assert(HC_MAX_ECHO_US < (HC_TIMEOUT_MS * 1000U), "el eco mas largo valido cabe en el tiempo limite");
_Static_assert(HC_TIMEOUT_MS < HC_PERIOD_MS, "el eco debe terminar antes del siguiente disparo");
_Static_assert(((HC_PERIOD_MS * 1000U) / HC_TICK_US) <= 65536U, "el contador de 16 bits de TIM3 debe contar el periodo");
_Static_assert(((SIM_INFLOW_X100_PER_S * SIM_PERIOD_MS) % 1000U) == 0U, "el caudal de entrada debe dar pasos enteros");
_Static_assert(((SIM_OUTFLOW_X100_PER_S * SIM_PERIOD_MS) % 1000U) == 0U, "el consumo maximo debe dar pasos enteros");
_Static_assert(SERVO_CLOSED_US < SERVO_OPEN_US, "la valvula abre con un pulso mas ancho");
_Static_assert(SERVO_OPEN_US < 20000U, "el pulso debe caber en el periodo de 20 ms de TIM2");
_Static_assert(SIM_START_PCT <= 100U, "nivel inicial de la simulacion");
_Static_assert(HC_MISS_LIMIT >= 1U, "al menos un periodo sin eco");
_Static_assert((CTL_WINDOW >= 1U) && (CTL_WINDOW <= 9U), "ventana de la mediana");

#endif /* APP_CONFIG_H */
