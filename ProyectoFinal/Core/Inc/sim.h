/* sim.h - Modelo del tanque para el modo SIM.
 * Funciones puras: no usan el HAL, por eso se prueban en el PC.
 *
 * El nivel sube con un caudal fijo mientras la bomba esta encendida y baja con un consumo que
 * fija el potenciometro. De ese nivel se calcula la distancia que mediria el sensor, y esa
 * distancia entra al mismo control que usa el modo REAL (mediana, histeresis, alarmas). */
#ifndef SIM_H
#define SIM_H

#include <stdint.h>
#include <stdbool.h>
#include "settings.h"

typedef struct {
    uint16_t level;     /* nivel en centesimas de porcentaje: de 0 a 10000 */
} Sim;

void     Sim_Init(Sim *m, uint8_t startPct);

/* Un paso de SIM_PERIOD_MS: suma la entrada si la bomba esta encendida y resta el consumo. */
void     Sim_Step(Sim *m, bool pumpOn, uint16_t potRaw);

/* Distancia que mediria el sensor, en decimas de cm, segun la calibracion actual. */
uint16_t Sim_DistTenths(const Sim *m, const Settings *s);

/* Consumo de un paso (en centesimas de porcentaje) para una lectura del potenciometro. */
uint16_t Sim_OutflowStep(uint16_t potRaw);

#endif /* SIM_H */
