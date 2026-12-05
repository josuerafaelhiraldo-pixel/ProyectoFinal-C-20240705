/* cmd.h - Analisis de comandos y formato de la linea de estado.
 * Funciones puras: no usan el HAL ni la UART, por eso se prueban en el PC.
 *
 * Comandos (ASCII, mayusculas, un solo espacio entre palabra y valor):
 *   STATUS            responde con la linea de estado
 *   MODE REAL | MODE SIM
 *   LOW <n>   HIGH <n>   (porcentaje)      EMPTY <n>   FULL <n>   (cm)
 * <n> son de 1 a 3 digitos, solo cifras. Respuestas: OK, o ERR 1 (comando desconocido),
 * o ERR 2 (valor fuera de rango, que rompe una regla de settings.h, o argumentos que sobran). */
#ifndef CMD_H
#define CMD_H

#include <stdint.h>
#include <stdbool.h>
#include "settings.h"

typedef enum {
    CMD_STATUS = 0,
    CMD_MODE,           /* mode = modo pedido */
    CMD_LOW,            /* value = numero pedido (la regla de rango la aplica Settings_Set*) */
    CMD_HIGH,
    CMD_EMPTY,
    CMD_FULL,
    CMD_ERR_UNKNOWN,    /* responder ERR 1 */
    CMD_ERR_VALUE       /* responder ERR 2 */
} CmdType;

typedef struct {
    CmdType  type;
    RunMode  mode;
    uint32_t value;
} Cmd;

/* Analiza una linea (sin terminador). Solo se aceptan, escritos exactamente, los comandos de
 * arriba: minusculas, espacios de mas o texto extra dan error. */
void Cmd_Parse(const char *line, Cmd *out);

/* Escribe la linea de estado y telemetria, terminada en CRLF, y devuelve su largo (0 si no cabe):
 *   t=<ms>;DIST=<cm con un decimal o --->;LVL=<porcentaje>;PUMP=ON|OFF;MODE=REAL|SIM;ALM=<codigo>
 * distTenths negativo significa "sin lectura" y se escribe ---. alm: 0 sin alarma, 1 nivel
 * critico, 2 riesgo de desborde, 3 sin lectura del sensor. */
uint16_t Cmd_FormatStatus(char *buf, uint16_t size, uint32_t t_ms, int32_t distTenths,
                          uint8_t levelPct, bool pumpOn, RunMode mode, uint8_t alm);

#define CMD_REPLY_OK        "OK\r\n"
#define CMD_REPLY_ERR1      "ERR 1\r\n"
#define CMD_REPLY_ERR2      "ERR 2\r\n"

#endif /* CMD_H */
