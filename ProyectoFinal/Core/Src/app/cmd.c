/* cmd.c - Analisis estricto de comandos y formato de la linea de estado. */
#include "cmd.h"
#include "fmt.h"

static bool str_equal(const char *a, const char *b)
{
    while ((*a != '\0') && (*a == *b)) {
        a++;
        b++;
    }
    return (*a == *b);
}

/* Compara la palabra de n caracteres que empieza en w con un texto completo. */
static bool word_is(const char *w, uint8_t n, const char *text)
{
    uint8_t i;

    for (i = 0U; i < n; i++) {
        if ((text[i] == '\0') || (text[i] != w[i])) {
            return false;
        }
    }
    return (text[n] == '\0');
}

/* De 1 a 3 digitos y nada mas. Devuelve false si el texto no es asi. */
static bool parse_number(const char *s, uint32_t *out)
{
    uint32_t v = 0U;
    uint8_t  digits = 0U;

    while ((*s >= '0') && (*s <= '9')) {
        if (digits >= 3U) {
            return false;
        }
        v = (v * 10U) + (uint32_t)(*s - '0');
        digits++;
        s++;
    }
    if ((digits == 0U) || (*s != '\0')) {
        return false;
    }
    *out = v;
    return true;
}

/* Comando con un numero como argumento: sin argumento o con texto raro es ERR 2. */
static void numeric(Cmd *out, CmdType t, bool hasArg, const char *arg)
{
    uint32_t v;

    out->type = CMD_ERR_VALUE;
    if (hasArg && parse_number(arg, &v)) {
        out->value = v;
        out->type = t;
    }
}

void Cmd_Parse(const char *line, Cmd *out)
{
    uint8_t     n = 0U;
    const char *arg;
    bool        hasArg;

    out->type  = CMD_ERR_UNKNOWN;
    out->mode  = MODE_REAL;
    out->value = 0U;

    while ((line[n] != '\0') && (line[n] != ' ')) {
        n++;
    }
    hasArg = (line[n] == ' ');
    arg = hasArg ? &line[n + 1U] : &line[n];

    if (word_is(line, n, "STATUS")) {
        out->type = hasArg ? CMD_ERR_VALUE : CMD_STATUS;
    } else if (word_is(line, n, "MODE")) {
        out->type = CMD_ERR_VALUE;
        if (hasArg && str_equal(arg, "REAL")) {
            out->mode = MODE_REAL;
            out->type = CMD_MODE;
        } else if (hasArg && str_equal(arg, "SIM")) {
            out->mode = MODE_SIM;
            out->type = CMD_MODE;
        } else {
            /* argumento ausente o desconocido: ERR 2 */
        }
    } else if (word_is(line, n, "LOW")) {
        numeric(out, CMD_LOW, hasArg, arg);
    } else if (word_is(line, n, "HIGH")) {
        numeric(out, CMD_HIGH, hasArg, arg);
    } else if (word_is(line, n, "EMPTY")) {
        numeric(out, CMD_EMPTY, hasArg, arg);
    } else if (word_is(line, n, "FULL")) {
        numeric(out, CMD_FULL, hasArg, arg);
    } else {
        /* cualquier otra palabra se queda en CMD_ERR_UNKNOWN */
    }
}

uint16_t Cmd_FormatStatus(char *buf, uint16_t size, uint32_t t_ms, int32_t distTenths,
                          uint8_t levelPct, bool pumpOn, RunMode mode, uint8_t alm)
{
    FmtOut o;

    Fmt_Init(&o, buf, size);
    Fmt_Str(&o, "t=");
    Fmt_U32(&o, t_ms);
    Fmt_Str(&o, ";DIST=");
    if (distTenths < 0) {
        Fmt_Str(&o, "---");
    } else {
        Fmt_Tenths(&o, distTenths, 1U);
    }
    Fmt_Str(&o, ";LVL=");
    Fmt_U32(&o, levelPct);
    Fmt_Str(&o, ";PUMP=");
    Fmt_Str(&o, pumpOn ? "ON" : "OFF");
    Fmt_Str(&o, ";MODE=");
    Fmt_Str(&o, Settings_ModeName(mode));
    Fmt_Str(&o, ";ALM=");
    Fmt_U32(&o, alm);
    Fmt_Char(&o, '\r');
    Fmt_Char(&o, '\n');
    return Fmt_Ok(&o) ? Fmt_Len(&o) : 0U;
}
