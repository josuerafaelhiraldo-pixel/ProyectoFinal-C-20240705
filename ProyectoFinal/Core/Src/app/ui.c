/* ui.c - Interfaz de teclado y pantallas del LCD 16x2. */
#include "ui.h"
#include "app_config.h"
#include "fmt.h"

void Ui_Init(Ui *u)
{
    u->state    = UI_MONITOR;
    u->digits[0] = '\0';
    u->nDigits  = 0U;
    u->first    = 0U;
    u->msg      = 0;
    u->msgUntil = 0U;
}

static void digits_clear(Ui *u)
{
    u->nDigits = 0U;
    u->digits[0] = '\0';
}

static void show_msg(Ui *u, const char *text, uint32_t now)
{
    u->msg = text;
    u->msgUntil = now + APP_MSG_MS;
}

static bool msg_active(const Ui *u, uint32_t now)
{
    /* resta sin signo: sigue valido aunque el contador de ms de la vuelta */
    return (u->msg != 0) && ((uint32_t)(u->msgUntil - now) < 0x80000000UL) && (u->msgUntil != now);
}

static uint32_t digits_value(const Ui *u)
{
    uint32_t v = 0U;
    uint8_t  i;

    for (i = 0U; i < u->nDigits; i++) {
        v = (v * 10U) + (uint32_t)(u->digits[i] - '0');
    }
    return v;
}

static bool is_edit(UiState st)
{
    return (st == UI_EDIT_EMPTY) || (st == UI_EDIT_FULL) || (st == UI_EDIT_LOW) || (st == UI_EDIT_HIGH);
}

/* Valor que se usa si se confirma sin teclear nada: el actual. */
static uint32_t current_value(const Ui *u, const Settings *s)
{
    switch (u->state) {
    case UI_EDIT_EMPTY: return s->emptyCm;
    case UI_EDIT_FULL:  return s->fullCm;
    case UI_EDIT_LOW:   return s->lowPct;
    default:            return s->highPct;
    }
}

static void start_edit(Ui *u, UiState st)
{
    u->state = st;
    u->msg = 0;
    digits_clear(u);
}

static void confirm(Ui *u, Settings *s, uint32_t now)
{
    uint32_t v = (u->nDigits > 0U) ? digits_value(u) : current_value(u, s);

    switch (u->state) {
    case UI_EDIT_EMPTY:
        u->first = v;
        start_edit(u, UI_EDIT_FULL);
        break;
    case UI_EDIT_FULL:
        show_msg(u, Settings_SetCal(s, u->first, v) ? "CALIBRADO" : "VALOR INVALIDO", now);
        u->state = UI_MONITOR;
        digits_clear(u);
        break;
    case UI_EDIT_LOW:
        u->first = v;
        start_edit(u, UI_EDIT_HIGH);
        break;
    default:    /* UI_EDIT_HIGH */
        show_msg(u, Settings_SetThr(s, u->first, v) ? "UMBRALES OK" : "VALOR INVALIDO", now);
        u->state = UI_MONITOR;
        digits_clear(u);
        break;
    }
}

bool Ui_Key(Ui *u, char key, Settings *s, uint32_t now_ms)
{
    if (is_edit(u->state)) {
        if ((key >= '0') && (key <= '9')) {
            if (u->nDigits < 3U) {
                u->digits[u->nDigits] = key;
                u->nDigits++;
                u->digits[u->nDigits] = '\0';
            }
        } else if (key == '#') {
            confirm(u, s, now_ms);
        } else if (key == '*') {
            u->state = UI_MONITOR;
            digits_clear(u);
            show_msg(u, "CANCELADO", now_ms);
        } else {
            /* A, B, C y D no hacen nada mientras se edita */
        }
        return false;
    }

    switch (key) {
    case 'A':
        s->mode = (s->mode == MODE_REAL) ? MODE_SIM : MODE_REAL;
        u->msg = 0;
        return true;
    case 'B':
        start_edit(u, UI_EDIT_EMPTY);
        break;
    case 'C':
        start_edit(u, UI_EDIT_LOW);
        break;
    case 'D':
        u->state = (u->state == UI_MONITOR) ? UI_CONFIG : UI_MONITOR;
        u->msg = 0;
        break;
    default:
        break;      /* digitos, # y * fuera de una edicion no hacen nada */
    }
    return false;
}

/* ---------------- Pantallas ---------------- */

static void finish(FmtOut *o, char *line)
{
    Fmt_PadTo(o, 16U);
    Fmt_Terminate(o);
    line[16] = '\0';
}

static void render_monitor(const Settings *s, const Control *c, char *l0, char *l1)
{
    FmtOut o;

    Fmt_Init(&o, l0, 16U);
    if (c->valid) {
        Fmt_Str(&o, "N:");
        Fmt_U32(&o, c->levelPct);
        Fmt_Str(&o, "% D:");
        Fmt_Tenths(&o, c->distTenths, 1U);
        Fmt_Str(&o, "cm");
    } else {
        Fmt_Str(&o, "N:--% D:---");
    }
    finish(&o, l0);

    Fmt_Init(&o, l1, 16U);
    Fmt_Str(&o, c->pumpOn ? "B:ON" : "B:OFF");
    Fmt_Char(&o, ' ');
    Fmt_Char(&o, (s->mode == MODE_SIM) ? 'S' : 'R');
    Fmt_Char(&o, ' ');
    Fmt_Str(&o, Alarm_Name(c->alarm));
    finish(&o, l1);
}

static void render_config(const Settings *s, char *l0, char *l1)
{
    FmtOut o;

    Fmt_Init(&o, l0, 16U);
    Fmt_Str(&o, "Vac:");
    Fmt_U32(&o, s->emptyCm);
    Fmt_Str(&o, " Lle:");
    Fmt_U32(&o, s->fullCm);
    finish(&o, l0);

    Fmt_Init(&o, l1, 16U);
    Fmt_Str(&o, "Bajo:");
    Fmt_U32(&o, s->lowPct);
    Fmt_Str(&o, " Alto:");
    Fmt_U32(&o, s->highPct);
    finish(&o, l1);
}

static void render_edit(const Ui *u, char *l0, char *l1)
{
    FmtOut o;

    Fmt_Init(&o, l0, 16U);
    switch (u->state) {
    case UI_EDIT_EMPTY:
        Fmt_Str(&o, "VACIO cm 10-200");
        break;
    case UI_EDIT_FULL:
        Fmt_Str(&o, "LLENO cm 2-");
        Fmt_U32(&o, (u->first > 0U) ? (u->first - 1U) : 0U);
        break;
    case UI_EDIT_LOW:
        Fmt_Str(&o, "BAJO % 10-94");
        break;
    default:
        Fmt_Str(&o, "ALTO % 11-95");
        break;
    }
    finish(&o, l0);

    Fmt_Init(&o, l1, 16U);
    Fmt_Str(&o, "> ");
    Fmt_Str(&o, u->digits);
    Fmt_Char(&o, '_');
    Fmt_PadTo(&o, 8U);
    Fmt_Str(&o, "#OK *ESC");
    finish(&o, l1);
}

void Ui_Render(const Ui *u, const Settings *s, const Control *c, uint32_t now_ms,
               char line0[17], char line1[17])
{
    FmtOut o;

    if (msg_active(u, now_ms) && !is_edit(u->state)) {
        Fmt_Init(&o, line0, 16U);
        Fmt_Str(&o, u->msg);
        finish(&o, line0);
        Fmt_Init(&o, line1, 16U);
        finish(&o, line1);
        return;
    }
    if (is_edit(u->state)) {
        render_edit(u, line0, line1);
    } else if (u->state == UI_CONFIG) {
        render_config(s, line0, line1);
    } else {
        render_monitor(s, c, line0, line1);
    }
}
