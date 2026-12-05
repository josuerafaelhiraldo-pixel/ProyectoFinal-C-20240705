/* control.c - Nivel del tanque, bomba con histeresis y alarmas. */
#include "control.h"

uint32_t Dist_FromEchoUs(uint32_t echo_us)
{
    return ((echo_us * 10U) + 29U) / 58U;       /* decimas de cm, redondeado */
}

uint8_t Tank_LevelPct(int32_t distTenths, uint16_t emptyCm, uint16_t fullCm)
{
    int32_t span;
    int32_t num;

    if (emptyCm <= fullCm) {
        return 0U;                              /* calibracion invalida: no se divide entre 0 */
    }
    span = ((int32_t)emptyCm - (int32_t)fullCm) * 10;
    num  = (((int32_t)emptyCm * 10) - distTenths) * 100;
    if (num <= 0) {
        return 0U;                              /* a Dvacio o mas lejos */
    }
    if (num >= (span * 100)) {
        return 100U;                            /* a Dlleno o mas cerca */
    }
    return (uint8_t)((num + (span / 2)) / span);
}

bool Pump_Next(bool on, uint8_t level, uint8_t low, uint8_t high)
{
    if (level <= low) {
        return true;
    }
    if (level >= high) {
        return false;
    }
    return on;                                  /* entre los dos umbrales conserva su estado */
}

uint8_t Alarm_Code(bool valid, uint8_t level)
{
    if (!valid) {
        return ALM_NO_READING;
    }
    if (level < ALM_CRITICAL_PCT) {
        return ALM_CRITICAL;
    }
    if (level > ALM_OVERFLOW_PCT) {
        return ALM_OVERFLOW;
    }
    return ALM_NONE;
}

const char *Alarm_Name(uint8_t alarm)
{
    switch (alarm) {
    case ALM_CRITICAL:   return "CRITICO";
    case ALM_OVERFLOW:   return "DESBORDE";
    case ALM_NO_READING: return "SIN LECT";
    default:             return "";
    }
}

uint16_t Median_U16(const uint16_t *v, uint8_t n)
{
    uint16_t t[9];
    uint8_t  i;
    uint8_t  j;

    if ((n == 0U) || (n > 9U)) {
        return 0U;
    }
    for (i = 0U; i < n; i++) {
        t[i] = v[i];
    }
    for (i = 1U; i < n; i++) {                  /* ordenamiento por insercion */
        uint16_t x = t[i];

        j = i;
        while ((j > 0U) && (t[j - 1U] > x)) {
            t[j] = t[j - 1U];
            j--;
        }
        t[j] = x;
    }
    if ((n % 2U) == 1U) {
        return t[n / 2U];
    }
    return (uint16_t)(((uint32_t)t[(n / 2U) - 1U] + (uint32_t)t[n / 2U]) / 2U);
}

void Control_Init(Control *c)
{
    uint8_t i;

    for (i = 0U; i < CTL_WINDOW; i++) {
        c->win[i] = 0U;
    }
    c->count      = 0U;
    c->next       = 0U;
    c->misses     = 0U;
    c->valid      = false;
    c->distTenths = -1;
    c->levelPct   = 0U;
    c->pumpOn     = false;
    c->alarm      = ALM_NO_READING;
}

void Control_Sample(Control *c, const Settings *s, uint16_t distTenths)
{
    c->misses = 0U;
    c->win[c->next] = distTenths;
    c->next = (uint8_t)((c->next + 1U) % CTL_WINDOW);
    if (c->count < CTL_WINDOW) {
        c->count++;
    }

    c->valid      = true;
    c->distTenths = (int32_t)Median_U16(c->win, c->count);
    c->levelPct   = Tank_LevelPct(c->distTenths, s->emptyCm, s->fullCm);
    c->pumpOn     = Pump_Next(c->pumpOn, c->levelPct, s->lowPct, s->highPct);
    c->alarm      = Alarm_Code(true, c->levelPct);
}

void Control_Miss(Control *c)
{
    if (c->misses < 255U) {
        c->misses++;
    }
    if (c->misses >= HC_MISS_LIMIT) {
        /* SIN LECTURA: la bomba se apaga y la ventana se vacia, pero el sistema sigue. */
        c->count      = 0U;
        c->next       = 0U;
        c->valid      = false;
        c->distTenths = -1;
        c->levelPct   = 0U;
        c->pumpOn     = false;
        c->alarm      = ALM_NO_READING;
    }
    /* con menos periodos perdidos se conserva la ultima lectura */
}
