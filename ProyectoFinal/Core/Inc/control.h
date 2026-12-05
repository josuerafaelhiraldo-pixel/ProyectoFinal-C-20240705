/* control.h - Nivel del tanque, bomba con histeresis y alarmas.
 * Funciones puras: no usan el HAL, por eso se prueban en el PC.
 *
 * Flujo: cada distancia valida entra con Control_Sample (mediana de las ultimas CTL_WINDOW), se
 * convierte a nivel en porcentaje, la bomba cambia de estado con histeresis y se calcula la
 * alarma. Cada periodo sin eco valido entra con Control_Miss; tras HC_MISS_LIMIT seguidos el
 * sistema queda SIN LECTURA: bomba apagada y alarma 3, pero sigue funcionando. */
#ifndef CONTROL_H
#define CONTROL_H

#include <stdint.h>
#include <stdbool.h>
#include "app_config.h"
#include "settings.h"

/* Codigos de alarma (campo ALM de la telemetria) */
#define ALM_NONE        0U
#define ALM_CRITICAL    1U      /* nivel por debajo de ALM_CRITICAL_PCT */
#define ALM_OVERFLOW    2U      /* nivel por encima de ALM_OVERFLOW_PCT */
#define ALM_NO_READING  3U      /* el sensor no da lectura */

typedef struct {
    uint16_t win[CTL_WINDOW];   /* ultimas distancias validas, en decimas de cm */
    uint8_t  count;             /* cuantas hay guardadas (hasta CTL_WINDOW) */
    uint8_t  next;              /* posicion donde entra la siguiente */
    uint8_t  misses;            /* periodos seguidos sin eco valido */
    bool     valid;             /* hay lectura */
    int32_t  distTenths;        /* mediana en decimas de cm; -1 si no hay lectura */
    uint8_t  levelPct;          /* 0 si no hay lectura */
    bool     pumpOn;
    uint8_t  alarm;
} Control;

void Control_Init(Control *c);                                          /* arranca SIN LECTURA */
void Control_Sample(Control *c, const Settings *s, uint16_t distTenths);
void Control_Miss(Control *c);

/* ---- Piezas puras, visibles para las pruebas ---- */

/* Distancia en decimas de cm a partir del ancho del eco en us (58 us por cm), redondeada. */
uint32_t Dist_FromEchoUs(uint32_t echo_us);

/* Nivel = (Dvacio - d) / (Dvacio - Dlleno), de 0 a 100, redondeado al entero mas cercano. */
uint8_t  Tank_LevelPct(int32_t distTenths, uint16_t emptyCm, uint16_t fullCm);

/* Histeresis: se enciende con nivel <= low, se apaga con nivel >= high y entre ambos conserva. */
bool     Pump_Next(bool on, uint8_t level, uint8_t low, uint8_t high);

uint8_t  Alarm_Code(bool valid, uint8_t level);
const char *Alarm_Name(uint8_t alarm);      /* texto de 8 caracteres o menos para el LCD; "" sin alarma */

/* Mediana de n valores (n de 1 a 9). Con n par, el promedio de los dos centrales. */
uint16_t Median_U16(const uint16_t *v, uint8_t n);

#endif /* CONTROL_H */
