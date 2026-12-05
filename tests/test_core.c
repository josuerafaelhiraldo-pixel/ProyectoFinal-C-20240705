/* test_core.c - Pruebas en el PC de los modulos puros: fmt, line, cmd, settings y control.
 * Compilar y correr:  gcc -std=c11 -Wall -Wextra -Werror -I ProyectoFinal/Core/Inc ... (ver tests/README.md) */
#include <stdio.h>
#include <string.h>
#include "cmd.h"
#include "line.h"
#include "fmt.h"
#include "settings.h"
#include "control.h"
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

    /* ---- control: distancia, nivel, bomba, alarmas, mediana ---- */
    CHECK(Dist_FromEchoUs(1160U) == 200U);                      /* 20,0 cm */
    CHECK(Dist_FromEchoUs(580U) == 100U);                       /* 10,0 cm */
    CHECK(Dist_FromEchoUs(116U) == 20U);                        /* 2,0 cm */
    CHECK(Dist_FromEchoUs(23200U) == 4000U);                    /* 400,0 cm */

    CHECK(Tank_LevelPct(300, 30U, 5U) == 0U);                   /* vacio */
    CHECK(Tank_LevelPct(50, 30U, 5U) == 100U);                  /* lleno */
    CHECK(Tank_LevelPct(175, 30U, 5U) == 50U);
    CHECK(Tank_LevelPct(30, 30U, 5U) == 100U);                  /* 3 cm: mas cerca que lleno */
    CHECK(Tank_LevelPct(20, 30U, 5U) == 100U);                  /* mas cerca que lleno: 100 */
    CHECK(Tank_LevelPct(400, 30U, 5U) == 0U);                   /* mas lejos que vacio: 0 */
    CHECK(Tank_LevelPct(2000, 30U, 5U) == 0U);
    CHECK(Tank_LevelPct(250, 30U, 5U) == 20U);                  /* 25 cm: (30-25)/25 = 20 % */
    CHECK(Tank_LevelPct(100, 10U, 2U) == 0U);                   /* justo en Dvacio */
    CHECK(Tank_LevelPct(20, 10U, 2U) == 100U);                  /* justo en Dlleno */
    CHECK(Tank_LevelPct(100, 5U, 5U) == 0U);                    /* calibracion invalida */

    /* histeresis (low 30, high 80) */
    CHECK(Pump_Next(false, 31U, 30U, 80U) == false);            /* entre umbrales y apagada: sigue apagada */
    CHECK(Pump_Next(false, 30U, 30U, 80U) == true);             /* <= low: enciende */
    CHECK(Pump_Next(true, 31U, 30U, 80U) == true);              /* entre umbrales y encendida: sigue */
    CHECK(Pump_Next(true, 79U, 30U, 80U) == true);
    CHECK(Pump_Next(true, 80U, 30U, 80U) == false);             /* >= high: apaga */
    CHECK(Pump_Next(false, 79U, 30U, 80U) == false);

    CHECK(Alarm_Code(false, 50U) == ALM_NO_READING);
    CHECK(Alarm_Code(true, 9U) == ALM_CRITICAL);
    CHECK(Alarm_Code(true, 10U) == ALM_NONE);                   /* critico es < 10 */
    CHECK(Alarm_Code(true, 95U) == ALM_NONE);                   /* desborde es > 95 */
    CHECK(Alarm_Code(true, 96U) == ALM_OVERFLOW);
    CHECK(Alarm_Code(true, 100U) == ALM_OVERFLOW);

    { uint16_t a[5] = { 100, 300, 200, 500, 400 };
      uint16_t b2[2] = { 100, 200 };
      uint16_t c1[1] = { 77 };
      uint16_t d[5] = { 200, 200, 900, 200, 200 };              /* un valor aislado no pasa */
      CHECK(Median_U16(a, 5) == 300U);
      CHECK(Median_U16(b2, 2) == 150U);
      CHECK(Median_U16(c1, 1) == 77U);
      CHECK(Median_U16(d, 5) == 200U);
      CHECK(Median_U16(a, 0) == 0U);
    }

    /* flujo completo con los valores por defecto: vacio 30 cm, lleno 5 cm */
    { Control ct; int i;
      Settings_Init(&s);
      Control_Init(&ct);
      CHECK(!ct.valid && ct.alarm == ALM_NO_READING && ct.distTenths < 0 && !ct.pumpOn);

      for (i = 0; i < 5; i++) { Control_Sample(&ct, &s, 290U); }   /* 29 cm: casi vacio, 4 % */
      CHECK(ct.valid && ct.levelPct == 4U && ct.pumpOn && ct.alarm == ALM_CRITICAL);

      for (i = 0; i < 5; i++) { Control_Sample(&ct, &s, 200U); }   /* 20 cm: 40 %, entre umbrales */
      CHECK(ct.levelPct == 40U && ct.pumpOn && ct.alarm == ALM_NONE);    /* la bomba sigue encendida */

      for (i = 0; i < 5; i++) { Control_Sample(&ct, &s, 100U); }   /* 10 cm: 80 % */
      CHECK(ct.levelPct == 80U && !ct.pumpOn);                      /* apaga */

      for (i = 0; i < 5; i++) { Control_Sample(&ct, &s, 150U); }   /* 15 cm: 60 %, entre umbrales */
      CHECK(ct.levelPct == 60U && !ct.pumpOn);                      /* sigue apagada */

      for (i = 0; i < 5; i++) { Control_Sample(&ct, &s, 60U); }    /* 6 cm: 96 % */
      CHECK(ct.levelPct == 96U && ct.alarm == ALM_OVERFLOW && !ct.pumpOn);

      /* sin eco: con menos de HC_MISS_LIMIT periodos perdidos se conserva la lectura */
      Control_Miss(&ct); Control_Miss(&ct);
      CHECK(ct.valid && ct.levelPct == 96U);
      Control_Sample(&ct, &s, 60U);                                 /* un eco bueno reinicia la cuenta */
      Control_Miss(&ct); Control_Miss(&ct);
      CHECK(ct.valid);
      Control_Miss(&ct);                                            /* tercer periodo seguido */
      CHECK(!ct.valid && ct.alarm == ALM_NO_READING && ct.distTenths < 0 && ct.levelPct == 0U && !ct.pumpOn);

      /* recuperacion: con la bomba apagada y nivel entre umbrales, sigue apagada */
      Control_Sample(&ct, &s, 150U);
      CHECK(ct.valid && ct.levelPct == 60U && !ct.pumpOn && ct.alarm == ALM_NONE);

      /* sin lectura mientras la bomba estaba encendida: se apaga */
      Control_Init(&ct);
      for (i = 0; i < 5; i++) { Control_Sample(&ct, &s, 280U); }
      CHECK(ct.pumpOn);
      Control_Miss(&ct); Control_Miss(&ct); Control_Miss(&ct);
      CHECK(!ct.pumpOn && !ct.valid);

      /* la mediana quita un valor falso aislado */
      Control_Init(&ct);
      Control_Sample(&ct, &s, 150U); Control_Sample(&ct, &s, 150U); Control_Sample(&ct, &s, 40U);
      Control_Sample(&ct, &s, 150U); Control_Sample(&ct, &s, 150U);
      CHECK(ct.distTenths == 150);
    }

    printf(fails ? "RESULTADO: %d fallas\n" : "RESULTADO: todo bien (%d fallas)\n", fails);
    return fails != 0;
}
