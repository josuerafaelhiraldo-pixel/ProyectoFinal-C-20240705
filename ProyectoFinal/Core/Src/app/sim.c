/* sim.c - Modelo del tanque para el modo SIM. */
#include "sim.h"
#include "app_config.h"

#define SIM_FULL_X100       10000L
#define SIM_INFLOW_STEP     ((SIM_INFLOW_X100_PER_S * SIM_PERIOD_MS) / 1000U)
#define SIM_OUTFLOW_MAX_STEP ((SIM_OUTFLOW_X100_PER_S * SIM_PERIOD_MS) / 1000U)

void Sim_Init(Sim *m, uint8_t startPct)
{
    uint32_t pct = (startPct > 100U) ? 100U : startPct;

    m->level = (uint16_t)(pct * 100U);
}

uint16_t Sim_OutflowStep(uint16_t potRaw)
{
    uint32_t raw = (potRaw > SIM_POT_MAX_RAW) ? SIM_POT_MAX_RAW : potRaw;

    /* proporcional al potenciometro, redondeado al entero mas cercano */
    return (uint16_t)(((raw * SIM_OUTFLOW_MAX_STEP) + (SIM_POT_MAX_RAW / 2U)) / SIM_POT_MAX_RAW);
}

void Sim_Step(Sim *m, bool pumpOn, uint16_t potRaw)
{
    int32_t v = (int32_t)m->level;

    if (pumpOn) {
        v += (int32_t)SIM_INFLOW_STEP;
    }
    v -= (int32_t)Sim_OutflowStep(potRaw);

    if (v < 0) {
        v = 0;
    }
    if (v > SIM_FULL_X100) {
        v = SIM_FULL_X100;
    }
    m->level = (uint16_t)v;
}

uint16_t Sim_DistTenths(const Sim *m, const Settings *s)
{
    uint32_t emptyT = (uint32_t)s->emptyCm * 10U;
    uint32_t spanT  = ((uint32_t)s->emptyCm - (uint32_t)s->fullCm) * 10U;
    uint32_t drop   = (((uint32_t)m->level * spanT) + 5000U) / 10000U;     /* decimas de cm acercadas al sensor */

    return (uint16_t)(emptyT - drop);
}
