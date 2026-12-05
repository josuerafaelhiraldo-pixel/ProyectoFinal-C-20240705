/* test_core.c - Pruebas en el PC de los modulos puros: fmt, line, cmd, settings y control.
 * Compilar y correr:  gcc -std=c11 -Wall -Wextra -Werror -I ProyectoFinal/Core/Inc ... (ver tests/README.md) */
#include <stdio.h>
#include <string.h>
#include "cmd.h"
#include "line.h"
#include "fmt.h"
#include "settings.h"
#include "control.h"
#include "ui.h"
#include "sim.h"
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

    /* ---- settings: ajustes en pareja ---- */
    Settings_Init(&s);
    CHECK(Settings_SetCal(&s, 40U, 8U) && s.emptyCm == 40U && s.fullCm == 8U);
    CHECK(!Settings_SetCal(&s, 8U, 40U) && s.emptyCm == 40U && s.fullCm == 8U);   /* invertidos: no cambia nada */
    CHECK(!Settings_SetCal(&s, 9U, 2U) && s.emptyCm == 40U);                       /* vacio menor que 10 */
    CHECK(!Settings_SetCal(&s, 201U, 5U));
    CHECK(!Settings_SetCal(&s, 30U, 1U));                                          /* lleno menor que 2 */
    CHECK(!Settings_SetCal(&s, 30U, 30U));
    CHECK(Settings_SetCal(&s, 10U, 2U) && Settings_SetCal(&s, 200U, 199U));
    CHECK(Settings_SetThr(&s, 20U, 60U) && s.lowPct == 20U && s.highPct == 60U);
    CHECK(!Settings_SetThr(&s, 60U, 20U) && s.lowPct == 20U && s.highPct == 60U);
    CHECK(!Settings_SetThr(&s, 9U, 60U));
    CHECK(!Settings_SetThr(&s, 20U, 96U));
    CHECK(!Settings_SetThr(&s, 50U, 50U));
    CHECK(Settings_SetThr(&s, 10U, 95U));
    CHECK(!strcmp(Alarm_Name(ALM_NONE), "") && !strcmp(Alarm_Name(ALM_CRITICAL), "CRITICO") &&
          !strcmp(Alarm_Name(ALM_OVERFLOW), "DESBORDE") && !strcmp(Alarm_Name(ALM_NO_READING), "SIN LECT"));

    /* ---- ui: teclas y pantallas ---- */
    { Ui u; Control ct; char l0[17], l1[17]; uint32_t now = 1000U; int i;
      Settings_Init(&s);
      Control_Init(&ct);
      Ui_Init(&u);

      /* sin lectura */
      Ui_Render(&u, &s, &ct, now, l0, l1);
      CHECK(!strcmp(l0, "N:--% D:---     ") && !strcmp(l1, "B:OFF R SIN LECT"));

      /* con lectura: 29 cm = 4 %, bomba ON, nivel critico */
      for (i = 0; i < 5; i++) { Control_Sample(&ct, &s, 290U); }
      Ui_Render(&u, &s, &ct, now, l0, l1);
      CHECK(!strcmp(l0, "N:4% D:29.0cm   ") && !strcmp(l1, "B:ON R CRITICO  "));
      for (i = 0; i < 5; i++) { Control_Sample(&ct, &s, 60U); }
      Ui_Render(&u, &s, &ct, now, l0, l1);
      CHECK(!strcmp(l0, "N:96% D:6.0cm   ") && !strcmp(l1, "B:OFF R DESBORDE"));
      for (i = 0; i < 5; i++) { Control_Sample(&ct, &s, 175U); }
      Ui_Render(&u, &s, &ct, now, l0, l1);
      CHECK(!strcmp(l0, "N:50% D:17.5cm  "));

      /* A alterna el modo y avisa */
      CHECK(Ui_Key(&u, 'A', &s, now) == true && s.mode == MODE_SIM);
      Ui_Render(&u, &s, &ct, now, l0, l1);
      CHECK(l1[6] == 'S');
      CHECK(Ui_Key(&u, 'A', &s, now) == true && s.mode == MODE_REAL);

      /* D alterna la pantalla de configuracion */
      CHECK(Ui_Key(&u, 'D', &s, now) == false && u.state == UI_CONFIG);
      Ui_Render(&u, &s, &ct, now, l0, l1);
      CHECK(!strcmp(l0, "Vac:30 Lle:5    ") && !strcmp(l1, "Bajo:30 Alto:80 "));
      CHECK(Ui_Key(&u, 'D', &s, now) == false && u.state == UI_MONITOR);
      CHECK(Ui_Key(&u, '5', &s, now) == false && u.state == UI_MONITOR);          /* digito fuera de edicion */

      /* calibracion correcta: B, 4 0 #, 1 0 # */
      Ui_Key(&u, 'B', &s, now); CHECK(u.state == UI_EDIT_EMPTY);
      Ui_Render(&u, &s, &ct, now, l0, l1);
      CHECK(!strcmp(l0, "VACIO cm 10-200 ") && !strcmp(l1, "> _     #OK *ESC"));
      Ui_Key(&u, '4', &s, now); Ui_Key(&u, '0', &s, now);
      Ui_Render(&u, &s, &ct, now, l0, l1);
      CHECK(!strcmp(l1, "> 40_   #OK *ESC"));
      Ui_Key(&u, 'A', &s, now); Ui_Key(&u, 'D', &s, now);                          /* se ignoran al editar */
      CHECK(u.state == UI_EDIT_EMPTY && s.mode == MODE_REAL);
      Ui_Key(&u, '#', &s, now); CHECK(u.state == UI_EDIT_FULL && u.first == 40U);
      Ui_Render(&u, &s, &ct, now, l0, l1);
      CHECK(!strcmp(l0, "LLENO cm 2-39   "));
      Ui_Key(&u, '1', &s, now); Ui_Key(&u, '0', &s, now); Ui_Key(&u, '#', &s, now);
      CHECK(u.state == UI_MONITOR && s.emptyCm == 40U && s.fullCm == 10U);
      Ui_Render(&u, &s, &ct, now, l0, l1);
      CHECK(!strcmp(l0, "CALIBRADO       "));                                       /* el mensaje dura APP_MSG_MS */
      Ui_Render(&u, &s, &ct, now + APP_MSG_MS - 1U, l0, l1);
      CHECK(!strcmp(l0, "CALIBRADO       "));
      Ui_Render(&u, &s, &ct, now + APP_MSG_MS, l0, l1);
      CHECK(l0[0] == 'N');                                                         /* ya volvio a la medicion */

      /* calibracion invalida: lleno >= vacio, no cambia nada */
      Ui_Key(&u, 'B', &s, now); Ui_Key(&u, '2', &s, now); Ui_Key(&u, '0', &s, now); Ui_Key(&u, '#', &s, now);
      Ui_Key(&u, '2', &s, now); Ui_Key(&u, '5', &s, now); Ui_Key(&u, '#', &s, now);
      CHECK(u.state == UI_MONITOR && s.emptyCm == 40U && s.fullCm == 10U);
      Ui_Render(&u, &s, &ct, now, l0, l1);
      CHECK(!strcmp(l0, "VALOR INVALIDO  "));

      /* confirmar sin teclear conserva el valor actual */
      Ui_Key(&u, 'B', &s, now); Ui_Key(&u, '#', &s, now); Ui_Key(&u, '#', &s, now);
      CHECK(s.emptyCm == 40U && s.fullCm == 10U);
      Ui_Render(&u, &s, &ct, now, l0, l1);
      CHECK(!strcmp(l0, "CALIBRADO       "));

      /* mas de 3 digitos: se ignoran los que sobran */
      Ui_Key(&u, 'B', &s, now);
      Ui_Key(&u, '1', &s, now); Ui_Key(&u, '2', &s, now); Ui_Key(&u, '3', &s, now); Ui_Key(&u, '4', &s, now);
      Ui_Render(&u, &s, &ct, now, l0, l1);
      CHECK(!strcmp(l1, "> 123_  #OK *ESC"));
      Ui_Key(&u, '*', &s, now);                                                    /* cancelar */
      CHECK(u.state == UI_MONITOR && s.emptyCm == 40U);
      Ui_Render(&u, &s, &ct, now, l0, l1);
      CHECK(!strcmp(l0, "CANCELADO       "));

      /* umbrales: C, 2 0 #, 7 0 # */
      Ui_Key(&u, 'C', &s, now); CHECK(u.state == UI_EDIT_LOW);
      Ui_Key(&u, '2', &s, now); Ui_Key(&u, '0', &s, now); Ui_Key(&u, '#', &s, now);
      CHECK(u.state == UI_EDIT_HIGH);
      Ui_Key(&u, '7', &s, now); Ui_Key(&u, '0', &s, now); Ui_Key(&u, '#', &s, now);
      CHECK(u.state == UI_MONITOR && s.lowPct == 20U && s.highPct == 70U);
      Ui_Render(&u, &s, &ct, now, l0, l1);
      CHECK(!strcmp(l0, "UMBRALES OK     "));

      /* umbrales invalidos: bajo mayor que alto, o alto fuera de rango */
      Ui_Key(&u, 'C', &s, now); Ui_Key(&u, '9', &s, now); Ui_Key(&u, '0', &s, now); Ui_Key(&u, '#', &s, now);
      Ui_Key(&u, '5', &s, now); Ui_Key(&u, '0', &s, now); Ui_Key(&u, '#', &s, now);
      CHECK(s.lowPct == 20U && s.highPct == 70U);
      Ui_Key(&u, 'C', &s, now); Ui_Key(&u, '2', &s, now); Ui_Key(&u, '0', &s, now); Ui_Key(&u, '#', &s, now);
      Ui_Key(&u, '9', &s, now); Ui_Key(&u, '9', &s, now); Ui_Key(&u, '#', &s, now);
      CHECK(s.lowPct == 20U && s.highPct == 70U);

      /* el mensaje vuelve a tiempo aunque el contador de ms de la vuelta */
      Ui_Init(&u);
      Ui_Key(&u, 'B', &s, 0xFFFFFF00U); Ui_Key(&u, '*', &s, 0xFFFFFF00U);
      Ui_Render(&u, &s, &ct, 0xFFFFFF00U + 100U, l0, l1);
      CHECK(!strcmp(l0, "CANCELADO       "));
      Ui_Render(&u, &s, &ct, 0xFFFFFF00U + APP_MSG_MS + 5U, l0, l1);   /* ya paso el mensaje (cruzando el cero) */
      CHECK(l0[0] == 'N');
    }

    /* ---- sim: modelo del tanque ---- */
    { Sim m; Control ct; int i; uint32_t steps;
      Settings_Init(&s);
      Sim_Init(&m, 50U);
      CHECK(m.level == 5000U);
      Sim_Init(&m, 200U);
      CHECK(m.level == 10000U);                                     /* se limita a 100 % */

      CHECK(Sim_OutflowStep(0U) == 0U);
      CHECK(Sim_OutflowStep(4095U) == 80U);
      CHECK(Sim_OutflowStep(60000U) == 80U);                        /* lectura fuera de rango */
      CHECK(Sim_OutflowStep(2048U) == 40U);

      /* bomba encendida sin consumo: sube 0,40 % por paso */
      Sim_Init(&m, 50U);
      Sim_Step(&m, true, 0U);
      CHECK(m.level == 5040U);
      /* bomba apagada con consumo maximo: baja 0,80 % por paso */
      Sim_Step(&m, false, 4095U);
      CHECK(m.level == 4960U);
      /* con la bomba encendida y consumo maximo baja el neto: -0,40 % */
      Sim_Step(&m, true, 4095U);
      CHECK(m.level == 4920U);

      /* limites */
      Sim_Init(&m, 0U);
      Sim_Step(&m, false, 4095U);
      CHECK(m.level == 0U);
      Sim_Init(&m, 100U);
      Sim_Step(&m, true, 0U);
      CHECK(m.level == 10000U);

      /* distancia: 100 % es lleno, 0 % es vacio, 50 % es la mitad (30 y 5 cm: 17,5 cm) */
      Sim_Init(&m, 100U); CHECK(Sim_DistTenths(&m, &s) == 50U);
      Sim_Init(&m, 0U);   CHECK(Sim_DistTenths(&m, &s) == 300U);
      Sim_Init(&m, 50U);  CHECK(Sim_DistTenths(&m, &s) == 175U);
      Settings_SetCal(&s, 40U, 8U);
      Sim_Init(&m, 50U);  CHECK(Sim_DistTenths(&m, &s) == 240U);
      Settings_Init(&s);

      /* la distancia simulada, pasada por el control, da el mismo nivel: ida y vuelta para 0..100 % */
      for (i = 0; i <= 100; i++) {
          uint32_t k;
          Sim_Init(&m, (uint8_t)i);
          Control_Init(&ct);
          for (k = 0; k < CTL_WINDOW; k++) { Control_Sample(&ct, &s, Sim_DistTenths(&m, &s)); }
          CHECK(ct.levelPct >= (uint8_t)((i > 0) ? i - 1 : 0));
          CHECK(ct.levelPct <= (uint8_t)((i < 100) ? i + 1 : 100));
      }

      /* ciclo completo con consumo de 2 %/s: la bomba enciende cerca de 30 % y apaga cerca de 80 % */
      Sim_Init(&m, 50U);
      Control_Init(&ct);
      steps = 0U;
      for (i = 0; i < 200000; i++) {
          Control_Sample(&ct, &s, Sim_DistTenths(&m, &s));
          Sim_Step(&m, ct.pumpOn, 1024U);                            /* consumo ~2 % por segundo */
          steps++;
          if (ct.pumpOn) { break; }
      }
      CHECK(ct.pumpOn == true);                                       /* bajo hasta encender la bomba */
      CHECK(steps > 90U && steps < 120U);                             /* de 50 % a 30 % a 2 %/s: unos 10 s = 100 pasos */
      for (i = 0; i < 200000; i++) {
          Control_Sample(&ct, &s, Sim_DistTenths(&m, &s));
          Sim_Step(&m, ct.pumpOn, 1024U);
          if (!ct.pumpOn) { break; }
      }
      CHECK(ct.pumpOn == false && ct.levelPct >= 80U && ct.levelPct <= 84U);
    }

    printf(fails ? "RESULTADO: %d fallas\n" : "RESULTADO: todo bien (%d fallas)\n", fails);
    return fails != 0;
}
