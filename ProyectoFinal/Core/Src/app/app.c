/* app.c - Aplicacion del control de nivel de un tanque (bucle cooperativo, sin esperas).
 *
 * Etapa actual: modo REAL completo (sensor, nivel, bomba con histeresis, alarmas, LED RGB,
 * telemetria y comandos por UART). En modo SIM el control queda detenido: se agrega despues. */
#include "app.h"
#include "app_config.h"
#include "cmd.h"
#include "console.h"
#include "control.h"
#include "hcsr04.h"
#include "line.h"
#include "rgb.h"
#include "sched.h"
#include "settings.h"
#include "tick.h"

static Settings   s_set;
static Control    s_ctl;
static LineReader s_line;
static uint32_t   s_rxFaults;       /* ultimo valor visto de Console_RxFaultCount */
static uint32_t   s_tTel;           /* proximo instante de la telemetria */

static void reply(const char *s)
{
    (void)Console_Write(s);
}

static void send_status(void)
{
    char     out[APP_LINE_OUT_MAX];
    uint16_t n;

    n = Cmd_FormatStatus(out, (uint16_t)(sizeof(out) - 1U), Tick_Ms(), s_ctl.distTenths,
                         s_ctl.levelPct, s_ctl.pumpOn, s_set.mode, s_ctl.alarm);
    if (n > 0U) {
        (void)Console_WriteBytes((const uint8_t *)out, n);
    }
}

/* Responde OK si la regla de settings.c se cumple y ERR 2 si no. */
static void reply_set(bool ok)
{
    reply(ok ? CMD_REPLY_OK : CMD_REPLY_ERR2);
}

static void run_command(const char *text)
{
    Cmd c;

    Cmd_Parse(text, &c);
    switch (c.type) {
    case CMD_STATUS:
        send_status();
        reply(CMD_REPLY_OK);
        break;
    case CMD_MODE:
        if (c.mode != s_set.mode) {
            s_set.mode = c.mode;
            Control_Init(&s_ctl);           /* otro origen de datos: empieza sin lectura */
        }
        reply(CMD_REPLY_OK);
        break;
    case CMD_LOW:
        reply_set(Settings_SetLow(&s_set, c.value));
        break;
    case CMD_HIGH:
        reply_set(Settings_SetHigh(&s_set, c.value));
        break;
    case CMD_EMPTY:
        reply_set(Settings_SetEmpty(&s_set, c.value));
        break;
    case CMD_FULL:
        reply_set(Settings_SetFull(&s_set, c.value));
        break;
    case CMD_ERR_VALUE:
        reply(CMD_REPLY_ERR2);
        break;
    default:
        reply(CMD_REPLY_ERR1);
        break;
    }
}

/* Lee los bytes recibidos. Antes de leer cada uno comprueba que cabe en la cola de TX la mayor
 * respuesta posible: asi ninguna respuesta se pierde, y si la cola esta llena el byte espera
 * en el buffer de RX. */
static void serve_console(void)
{
    uint32_t faults = Console_RxFaultCount();
    uint8_t  b;

    if (faults != s_rxFaults) {
        s_rxFaults = faults;
        Line_Poison(&s_line);               /* se perdieron bytes: la linea en curso no es confiable */
    }

    while ((Console_TxFree() >= APP_LINE_OUT_MAX) && (Console_ReadByte(&b) != false)) {
        switch (Line_Feed(&s_line, b)) {
        case LINE_READY:
            run_command(Line_Text(&s_line));
            break;
        case LINE_ERROR:
            reply(CMD_REPLY_ERR1);
            break;
        default:                            /* LINE_NONE y LINE_EMPTY: no hay nada que responder */
            break;
        }
    }
}

/* Un resultado nuevo del sensor (cada 100 ms). En modo SIM se descarta. */
static void serve_sensor(void)
{
    uint32_t us;
    HcResult r = Hcsr04_Poll(&us);

    if (s_set.mode != MODE_REAL) {
        return;
    }
    if (r == HC_ECHO) {
        Control_Sample(&s_ctl, &s_set, (uint16_t)Dist_FromEchoUs(us));
    } else if (r == HC_NOECHO) {
        Control_Miss(&s_ctl);
    } else {
        /* HC_NONE: todavia no termina el periodo */
    }
}

/* LED RGB: rojo con cualquier alarma, azul con la bomba encendida, verde en reposo. */
static void show_led(void)
{
    if (s_ctl.alarm != ALM_NONE) {
        Rgb_Set(RGB_RED);
    } else if (s_ctl.pumpOn) {
        Rgb_Set(RGB_BLUE);
    } else {
        Rgb_Set(RGB_GREEN);
    }
}

static void serve_telemetry(uint32_t now)
{
    if (Sched_Due(&s_tTel, APP_TELEMETRY_MS, now) && (Console_TxFree() >= APP_LINE_OUT_MAX)) {
        send_status();
    }
}

void App_Init(void)
{
    Settings_Init(&s_set);
    Control_Init(&s_ctl);
    Line_Init(&s_line);
    Tick_Init();
    Rgb_Init();
    Console_Init();
    s_rxFaults = Console_RxFaultCount();
    s_tTel = Tick_Ms();
    reply("# Control de nivel de tanque listo. Escribe STATUS\r\n");
    if (!Hcsr04_Init()) {
        reply("# ERROR: no arranco el temporizador del sensor\r\n");
    }
}

void App_Run(void)
{
    uint32_t now = Tick_Ms();

    Console_Service();
    serve_console();
    serve_sensor();
    show_led();
    serve_telemetry(now);
}
