/* test_core.c - Pruebas en el PC de los modulos puros: fmt, line, cmd y settings.
 * Compilar y correr:  gcc -std=c11 -Wall -Wextra -Werror -I ProyectoFinal/Core/Inc ... (ver tests/README.md) */
#include <stdio.h>
#include <string.h>
#include "cmd.h"
#include "line.h"
#include "fmt.h"
#include "settings.h"
#include "app_config.h"

static int fails;
#define CHECK(c) do { if (!(c)) { printf("FALLA l.%d: %s\n", __LINE__, #c); fails++; } } while (0)

static CmdType parse(const char *s, Cmd *c) { Cmd_Parse(s, c); return c->type; }

/* Alimenta una cadena a Line_Feed; devuelve el ultimo evento distinto de NONE y copia el texto. */
static LineEvent feed(LineReader *lr, const char *s, char *text)
{
    LineEvent last = LINE_NONE;
    for (; *s; s++) {
        LineEvent e = Line_Feed(lr, (uint8_t)*s);
        if (e != LINE_NONE) { last = e; if (e == LINE_READY) strcpy(text, Line_Text(lr)); }
    }
    return last;
}

int main(void)
{
    Cmd c;
    char b[APP_LINE_OUT_MAX];
    char t[APP_LINE_MAX + 2];
    uint16_t n;
    Settings s;
    LineReader lr;

    /* ---- fmt ---- */
    { FmtOut o; char x[20];
      Fmt_Init(&o, x, 19); Fmt_Tenths(&o, 123, 1); Fmt_Terminate(&o); CHECK(!strcmp(x, "12.3"));
      Fmt_Init(&o, x, 19); Fmt_Tenths(&o, 0, 1);   Fmt_Terminate(&o); CHECK(!strcmp(x, "0.0"));
      Fmt_Init(&o, x, 19); Fmt_Tenths(&o, 5, 1);   Fmt_Terminate(&o); CHECK(!strcmp(x, "0.5"));
      Fmt_Init(&o, x, 19); Fmt_U32(&o, 4294967295u); Fmt_Terminate(&o); CHECK(!strcmp(x, "4294967295"));
      Fmt_Init(&o, x, 3);  Fmt_Str(&o, "ABCD"); CHECK(!Fmt_Ok(&o)); Fmt_Terminate(&o); CHECK(!strcmp(x, "ABC"));
    }

    /* ---- line ---- */
    Line_Init(&lr);
    CHECK(feed(&lr, "STATUS\r", t) == LINE_READY && !strcmp(t, "STATUS"));     /* CR */
    CHECK(Line_Feed(&lr, '\n') == LINE_EMPTY);                                 /* CR LF: el LF llega como linea vacia */
    Line_Init(&lr);
    CHECK(feed(&lr, "\r", t) == LINE_EMPTY);
    Line_Init(&lr);
    CHECK(feed(&lr, "12345678901234567890123456789012\r", t) == LINE_READY);    /* 32 caracteres: cabe */
    Line_Init(&lr);
    CHECK(feed(&lr, "123456789012345678901234567890123\r", t) == LINE_ERROR);   /* 33: se descarta */
    CHECK(feed(&lr, "STATUS\r", t) == LINE_READY && !strcmp(t, "STATUS"));      /* la siguiente empieza limpia */
    Line_Init(&lr);
    CHECK(feed(&lr, "ST\tATUS\r", t) == LINE_ERROR);                            /* tabulador */
    Line_Init(&lr);
    Line_Feed(&lr, 'S'); Line_Poison(&lr);
    CHECK(feed(&lr, "TATUS\r", t) == LINE_ERROR);                               /* RX perdio bytes */

    /* ---- cmd: validos ---- */
    CHECK(parse("STATUS", &c) == CMD_STATUS);
    CHECK(parse("MODE REAL", &c) == CMD_MODE && c.mode == MODE_REAL);
    CHECK(parse("MODE SIM", &c) == CMD_MODE && c.mode == MODE_SIM);
    CHECK(parse("LOW 25", &c) == CMD_LOW && c.value == 25U);
    CHECK(parse("HIGH 90", &c) == CMD_HIGH && c.value == 90U);
    CHECK(parse("EMPTY 40", &c) == CMD_EMPTY && c.value == 40U);
    CHECK(parse("FULL 8", &c) == CMD_FULL && c.value == 8U);
    CHECK(parse("LOW 007", &c) == CMD_LOW && c.value == 7U);

    /* ---- cmd: invalidos ---- */
    CHECK(parse("HOLA", &c) == CMD_ERR_UNKNOWN);
    CHECK(parse("status", &c) == CMD_ERR_UNKNOWN);
    CHECK(parse("123", &c) == CMD_ERR_UNKNOWN);
    CHECK(parse("STATUS 1", &c) == CMD_ERR_VALUE);
    CHECK(parse("MODE", &c) == CMD_ERR_VALUE);
    CHECK(parse("MODE XYZ", &c) == CMD_ERR_VALUE);
    CHECK(parse("MODE sim", &c) == CMD_ERR_VALUE);
    CHECK(parse("LOW", &c) == CMD_ERR_VALUE);
    CHECK(parse("LOW abc", &c) == CMD_ERR_VALUE);
    CHECK(parse("LOW -5", &c) == CMD_ERR_VALUE);
    CHECK(parse("LOW 1000", &c) == CMD_ERR_VALUE);
    CHECK(parse("LOW 25 30", &c) == CMD_ERR_VALUE);
    CHECK(parse("LOW  25", &c) == CMD_ERR_VALUE);
    CHECK(parse("LOW 2.5", &c) == CMD_ERR_VALUE);
    CHECK(parse("LOWER 25", &c) == CMD_ERR_UNKNOWN);
    CHECK(parse("", &c) == CMD_ERR_UNKNOWN);

    /* ---- settings: valores por defecto ---- */
    Settings_Init(&s);
    CHECK(s.lowPct == 30U && s.highPct == 80U && s.emptyCm == 30U && s.fullCm == 5U && s.mode == MODE_REAL);

    /* LOW: de 10 a HIGH-1 */
    CHECK(Settings_SetLow(&s, 9U) == false && s.lowPct == 30U);
    CHECK(Settings_SetLow(&s, 10U) == true && s.lowPct == 10U);
    CHECK(Settings_SetLow(&s, 79U) == true && s.lowPct == 79U);
    CHECK(Settings_SetLow(&s, 80U) == false && s.lowPct == 79U);               /* igual a HIGH */
    CHECK(Settings_SetLow(&s, 100U) == false);
    /* HIGH: de LOW+1 a 95 */
    CHECK(Settings_SetHigh(&s, 79U) == false && s.highPct == 80U);             /* igual a LOW */
    CHECK(Settings_SetHigh(&s, 80U) == true);
    CHECK(Settings_SetHigh(&s, 95U) == true && s.highPct == 95U);
    CHECK(Settings_SetHigh(&s, 96U) == false && s.highPct == 95U);
    Settings_Init(&s);
    /* EMPTY: de 10 a 200 y mayor que FULL */
    CHECK(Settings_SetEmpty(&s, 5U) == false && s.emptyCm == 30U);
    CHECK(Settings_SetEmpty(&s, 201U) == false);
    CHECK(Settings_SetEmpty(&s, 200U) == true && s.emptyCm == 200U);
    CHECK(Settings_SetEmpty(&s, 10U) == true && s.emptyCm == 10U);
    CHECK(Settings_SetEmpty(&s, 5U) == false);
    /* FULL: de 2 a EMPTY-1 */
    CHECK(Settings_SetFull(&s, 10U) == false && s.fullCm == 5U);               /* igual a EMPTY */
    CHECK(Settings_SetFull(&s, 9U) == true && s.fullCm == 9U);
    CHECK(Settings_SetFull(&s, 1U) == false && s.fullCm == 9U);
    CHECK(Settings_SetFull(&s, 2U) == true && s.fullCm == 2U);
    CHECK(!strcmp(Settings_ModeName(MODE_REAL), "REAL") && !strcmp(Settings_ModeName(MODE_SIM), "SIM"));

    /* ---- linea de estado ---- */
    n = Cmd_FormatStatus(b, (uint16_t)(sizeof b - 1U), 1234U, 123, 45U, true, MODE_REAL, 0U);
    { const char *e = "t=1234;DIST=12.3;LVL=45;PUMP=ON;MODE=REAL;ALM=0\r\n";
      CHECK(n == strlen(e) && !strncmp(b, e, n)); }
    n = Cmd_FormatStatus(b, (uint16_t)(sizeof b - 1U), 0U, -1, 0U, false, MODE_SIM, 3U);
    { const char *e = "t=0;DIST=---;LVL=0;PUMP=OFF;MODE=SIM;ALM=3\r\n";
      CHECK(n == strlen(e) && !strncmp(b, e, n)); }
    n = Cmd_FormatStatus(b, (uint16_t)(sizeof b - 1U), 4294967295U, 2000, 100U, true, MODE_SIM, 2U);
    CHECK(n > 0U && n < APP_LINE_OUT_MAX);                                      /* la linea mas larga cabe */
    n = Cmd_FormatStatus(b, 10U, 1234U, 123, 45U, true, MODE_REAL, 0U);
    CHECK(n == 0U);                                                             /* no cabe: devuelve 0 */

    printf(fails ? "RESULTADO: %d fallas\n" : "RESULTADO: todo bien (%d fallas)\n", fails);
    return fails != 0;
}
