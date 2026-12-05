/* settings.h - Parametros ajustables del control de nivel y sus reglas de validacion.
 * Funciones puras: no usan el HAL, por eso se prueban en el PC.
 *
 * Reglas (cada Set devuelve false y no cambia nada si no se cumplen):
 *   LOW   de PUMP_LOW_MIN_PCT a PUMP_HIGH_MAX_PCT - 1, y menor que HIGH
 *   HIGH  de PUMP_LOW_MIN_PCT + 1 a PUMP_HIGH_MAX_PCT, y mayor que LOW
 *   EMPTY de TANK_EMPTY_MIN_CM a TANK_EMPTY_MAX_CM, y mayor que FULL
 *   FULL  de TANK_FULL_MIN_CM hasta EMPTY - 1 */
#ifndef SETTINGS_H
#define SETTINGS_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    MODE_REAL = 0,      /* la distancia sale del sensor HC-SR04 */
    MODE_SIM            /* la distancia sale del potenciometro (para probar sin agua) */
} RunMode;

typedef struct {
    uint8_t  lowPct;    /* la bomba se enciende con nivel menor o igual a este */
    uint8_t  highPct;   /* la bomba se apaga con nivel mayor o igual a este */
    uint16_t emptyCm;   /* distancia del sensor con el tanque vacio (0 %) */
    uint16_t fullCm;    /* distancia del sensor con el tanque lleno (100 %) */
    RunMode  mode;
} Settings;

void Settings_Init(Settings *s);                    /* valores por defecto de app_config.h */
bool Settings_SetLow(Settings *s, uint32_t v);
bool Settings_SetHigh(Settings *s, uint32_t v);
bool Settings_SetEmpty(Settings *s, uint32_t v);
bool Settings_SetFull(Settings *s, uint32_t v);

/* Cambian los dos valores a la vez (teclado): se validan juntos y, si algo falla, no cambia ninguno.
 *   Cal: empty de TANK_EMPTY_MIN_CM a TANK_EMPTY_MAX_CM, full de TANK_FULL_MIN_CM hasta empty - 1
 *   Thr: low de PUMP_LOW_MIN_PCT, high hasta PUMP_HIGH_MAX_PCT, y low < high */
bool Settings_SetCal(Settings *s, uint32_t emptyCm, uint32_t fullCm);
bool Settings_SetThr(Settings *s, uint32_t lowPct, uint32_t highPct);

const char *Settings_ModeName(RunMode m);           /* "REAL" o "SIM" */

#endif /* SETTINGS_H */
