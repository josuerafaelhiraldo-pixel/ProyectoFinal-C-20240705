/* app.c - Aplicacion del control de nivel de un tanque (bucle cooperativo, sin esperas).
 *
 * Modo REAL: la distancia la mide el HC-SR04. Modo SIM: el nivel lo calcula sim.c (entra caudal
 * fijo con la bomba encendida y sale el consumo que fija el potenciometro) y se convierte en la
 * distancia que mediria el sensor. En los dos modos esa distancia entra al mismo control
 * (mediana, histeresis y alarmas) y la bomba gobierna el LED y la valvula del servo. */
#include "app.h"
#include "app_config.h"
#include "cmd.h"
#include "console.h"
#include "control.h"
#include "fmt.h"
#include "hcsr04.h"
#include "keypad.h"
#include "lcd.h"
#include "line.h"
#include "pot.h"
#include "rgb.h"
#include "sched.h"
#include "servo.h"
#include "settings.h"
#include "sim.h"
#include "tick.h"
#include "ui.h"

static Settings   s_set;
static Control    s_ctl;
static LineReader s_line;
static uint32_t   s_rxFaults;       /* ultimo valor visto de Console_RxFaultCount */
static uint32_t   s_tTel;           /* proximo instante de la telemetria */
static uint32_t   s_t1ms;           /* proximo instante de la tarea de 1 ms (teclado y LCD) */
static uint32_t   s_tUi;            /* proximo refresco de pantalla */
static Ui         s_ui;
static Sim        s_sim;
static uint32_t   s_tSim;           /* proximo paso de la simulacion */
#if APP_DEBUG
static LcdState   s_lcdSeen;
#endif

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

/* Otro origen de datos: el control empieza sin lectura y, en SIM, el tanque parte del nivel inicial. */
static void mode_changed(void)
{
    Control_Init(&s_ctl);
    if (s_set.mode == MODE_SIM) {
        Sim_Init(&s_sim, SIM_START_PCT);
        s_tSim = Tick_Ms();
        Control_Sample(&s_ctl, &s_set, Sim_DistTenths(&s_sim, &s_set));     /* arranca con lectura, sin esperar 100 ms */
    }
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
            mode_changed();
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

/* Un resultado nuevo del sensor (cada 100 ms). En modo SIM se descarta y el paso de simulacion
 * ocupa su lugar con el mismo ritmo. */
static void serve_sensor(uint32_t now)
{
    uint32_t us;
    HcResult r = Hcsr04_Poll(&us);

    if (s_set.mode == MODE_SIM) {
        if (Sched_Due(&s_tSim, SIM_PERIOD_MS, now) != 0U) {
            Sim_Step(&s_sim, s_ctl.pumpOn, Pot_Get());
            Control_Sample(&s_ctl, &s_set, Sim_DistTenths(&s_sim, &s_set));
        }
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

/* LED RGB: rojo con cualquier alarma, azul con la bomba encendida, verde en reposo.
 * La valvula del servo sigue a la bomba: abierta con la bomba encendida. */
static void show_led(void)
{
    Servo_Set(s_ctl.pumpOn);
    if (s_ctl.alarm != ALM_NONE) {
        Rgb_Set(RGB_RED);
    } else if (s_ctl.pumpOn) {
        Rgb_Set(RGB_BLUE);
    } else {
        Rgb_Set(RGB_GREEN);
    }
}

#if APP_DEBUG
/* Avisos para quien lee la UART. Empiezan con '#': son comentarios, no parte del protocolo. */
static void debug_line(const char *a, const char *b)
{
    if (Console_TxFree() >= APP_LINE_OUT_MAX) {
        (void)Console_Write(a);
        (void)Console_Write(b);
        (void)Console_Write("\r\n");
    }
}
#endif

static void serve_keys(uint32_t now)
{
    char k;

    while (Keypad_GetKey(&k)) {
#if APP_DEBUG
        {
            char t[2];

            t[0] = k;
            t[1] = '\0';
            debug_line("# KEY ", t);
        }
#endif
        if (Ui_Key(&s_ui, k, &s_set, now)) {
            mode_changed();
        }
    }
}

static void refresh_lcd(uint32_t now)
{
    char l0[17];
    char l1[17];

    Ui_Render(&s_ui, &s_set, &s_ctl, now, l0, l1);
    Lcd_SetLine(0U, l0);
    Lcd_SetLine(1U, l1);
}

static void serve_telemetry(uint32_t now)
{
    if (Sched_Due(&s_tTel, APP_TELEMETRY_MS, now) && (Console_TxFree() >= APP_LINE_OUT_MAX)) {
        send_status();
#if APP_DEBUG
        if (s_set.mode == MODE_SIM) {
            char     t[12];
            FmtOut   o;

            Fmt_Init(&o, t, (uint16_t)(sizeof(t) - 1U));
            Fmt_U32(&o, Pot_Get());
            Fmt_Terminate(&o);
            debug_line("# POT ", t);
        }
#endif
    }
}

void App_Init(void)
{
    Settings_Init(&s_set);
    Control_Init(&s_ctl);
    Line_Init(&s_line);
    Tick_Init();
    Rgb_Init();
    Pot_Init();
    Keypad_Init();
    Lcd_Init();
    Ui_Init(&s_ui);
    Console_Init();
    s_rxFaults = Console_RxFaultCount();
    s_tTel = Tick_Ms();
    s_t1ms = s_tTel;
    s_tUi = s_tTel;
#if APP_DEBUG
    s_lcdSeen = LCD_INIT;
#endif
    reply("# Control de nivel de tanque listo. Escribe STATUS\r\n");
    if (!Hcsr04_Init()) {
        reply("# ERROR: no arranco el temporizador del sensor\r\n");
    }
    if (!Servo_Init()) {
        reply("# ERROR: no arranco el PWM del servo\r\n");
    }
}

void App_Run(void)
{
    uint32_t now = Tick_Ms();

    Console_Service();

    /* Tarea de 1 ms: una fila del teclado y, como maximo, una transferencia del LCD. */
    if (Sched_Due(&s_t1ms, APP_TICK_MS_PERIOD, now) != 0U) {
        Keypad_Service();
        Lcd_Service();
    }

    Pot_Service(now);
    serve_console();
    serve_sensor(now);
    serve_keys(now);
    show_led();

    if (Sched_Due(&s_tUi, APP_UI_PERIOD_MS, now) != 0U) {
        refresh_lcd(now);
    }
    serve_telemetry(now);

#if APP_DEBUG
    /* LCD_INIT no se informa: con el LCD en falla, cada reintento pasa por INIT y volveria a avisar
     * una vez por segundo. Asi FAILED sale una sola vez hasta que haya READY. */
    {
        LcdState st = Lcd_GetState();

        if ((st != LCD_INIT) && (st != s_lcdSeen)) {
            s_lcdSeen = st;
            if (st == LCD_READY) {
                debug_line("# LCD READY", (Lcd_GetAddr() == LCD_ADDR_A) ? " 0x27" : " 0x3F");
            } else {
                debug_line("# LCD FAILED", "");
            }
        }
    }
#endif
}
