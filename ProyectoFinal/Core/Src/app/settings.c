/* settings.c - Parametros ajustables del control de nivel y sus reglas de validacion. */
#include "settings.h"
#include "app_config.h"

void Settings_Init(Settings *s)
{
    s->lowPct  = (uint8_t)PUMP_LOW_DEFAULT_PCT;
    s->highPct = (uint8_t)PUMP_HIGH_DEFAULT_PCT;
    s->emptyCm = (uint16_t)TANK_EMPTY_DEFAULT_CM;
    s->fullCm  = (uint16_t)TANK_FULL_DEFAULT_CM;
    s->mode    = MODE_REAL;
}

bool Settings_SetLow(Settings *s, uint32_t v)
{
    if ((v < PUMP_LOW_MIN_PCT) || (v >= (uint32_t)s->highPct)) {
        return false;
    }
    s->lowPct = (uint8_t)v;
    return true;
}

bool Settings_SetHigh(Settings *s, uint32_t v)
{
    if ((v > PUMP_HIGH_MAX_PCT) || (v <= (uint32_t)s->lowPct)) {
        return false;
    }
    s->highPct = (uint8_t)v;
    return true;
}

bool Settings_SetEmpty(Settings *s, uint32_t v)
{
    if ((v < TANK_EMPTY_MIN_CM) || (v > TANK_EMPTY_MAX_CM) || (v <= (uint32_t)s->fullCm)) {
        return false;
    }
    s->emptyCm = (uint16_t)v;
    return true;
}

bool Settings_SetFull(Settings *s, uint32_t v)
{
    if ((v < TANK_FULL_MIN_CM) || (v >= (uint32_t)s->emptyCm)) {
        return false;
    }
    s->fullCm = (uint16_t)v;
    return true;
}

bool Settings_SetCal(Settings *s, uint32_t emptyCm, uint32_t fullCm)
{
    if ((emptyCm < TANK_EMPTY_MIN_CM) || (emptyCm > TANK_EMPTY_MAX_CM) ||
        (fullCm < TANK_FULL_MIN_CM) || (fullCm >= emptyCm)) {
        return false;
    }
    s->emptyCm = (uint16_t)emptyCm;
    s->fullCm  = (uint16_t)fullCm;
    return true;
}

bool Settings_SetThr(Settings *s, uint32_t lowPct, uint32_t highPct)
{
    if ((lowPct < PUMP_LOW_MIN_PCT) || (highPct > PUMP_HIGH_MAX_PCT) || (lowPct >= highPct)) {
        return false;
    }
    s->lowPct  = (uint8_t)lowPct;
    s->highPct = (uint8_t)highPct;
    return true;
}

const char *Settings_ModeName(RunMode m)
{
    return (m == MODE_SIM) ? "SIM" : "REAL";
}
