/* app.c - Aplicacion del control de nivel de un tanque (bucle cooperativo, sin esperas).
 *
 * Etapa actual: consola por UART con todos los comandos y sus validaciones. Los datos de
 * nivel (distancia, bomba, alarmas) todavia no existen: STATUS los informa como "sin lectura". */
#include "app.h"
#include "app_config.h"
#include "cmd.h"
#include "console.h"
#include "line.h"
#include "settings.h"
#include "tick.h"

static Settings   s_set;
static LineReader s_line;
static uint32_t   s_rxFaults;       /* ultimo valor visto de Console_RxFaultCount */

static void reply(const char *s)
{
    (void)Console_Write(s);
}

static void send_status(void)
{
    char     out[APP_LINE_OUT_MAX];
    uint16_t n;

    /* Sin sensor todavia: distancia -1 (---), nivel 0, bomba apagada, alarma 3 (sin lectura). */
    n = Cmd_FormatStatus(out, (uint16_t)(sizeof(out) - 1U), Tick_Ms(), -1, 0U, false, s_set.mode, 3U);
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
        s_set.mode = c.mode;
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

void App_Init(void)
{
    Settings_Init(&s_set);
    Line_Init(&s_line);
    Tick_Init();
    Console_Init();
    s_rxFaults = Console_RxFaultCount();
    reply("# Control de nivel de tanque listo. Escribe STATUS\r\n");
}

void App_Run(void)
{
    Console_Service();
    serve_console();
}
