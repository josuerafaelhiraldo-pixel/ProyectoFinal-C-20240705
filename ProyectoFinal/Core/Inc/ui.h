/* ui.h - Interfaz de teclado y pantallas del LCD 16x2.
 * Funciones puras: no usan el HAL, por eso se prueban en el PC.
 *
 * Teclas:
 *   A   alterna el modo REAL / SIM
 *   B   calibra el tanque: pide la distancia con el tanque VACIO y luego con el tanque LLENO (cm)
 *   C   ajusta los umbrales de la bomba: pide el umbral BAJO y luego el ALTO (%)
 *   D   alterna entre la pantalla de medicion y la de configuracion
 *   0-9 digitos (hasta 3)       #  confirma (sin digitos, conserva el valor actual)
 *   *   cancela la edicion
 * Los dos valores de cada ajuste se validan juntos al confirmar el segundo: si no cumplen las reglas
 * de settings.h no cambia ninguno y se avisa en pantalla. */
#ifndef UI_H
#define UI_H

#include <stdint.h>
#include <stdbool.h>
#include "settings.h"
#include "control.h"

typedef enum {
    UI_MONITOR = 0,     /* nivel, distancia, bomba, modo y alarma */
    UI_CONFIG,          /* umbrales y calibracion actuales */
    UI_EDIT_EMPTY,
    UI_EDIT_FULL,
    UI_EDIT_LOW,
    UI_EDIT_HIGH
} UiState;

typedef struct {
    UiState     state;
    char        digits[4];
    uint8_t     nDigits;
    uint32_t    first;          /* primer valor de la pareja (vacio o bajo), ya tecleado */
    const char *msg;            /* mensaje corto, o NULL */
    uint32_t    msgUntil;       /* ms en que desaparece */
} Ui;

void Ui_Init(Ui *u);

/* Procesa una tecla. Devuelve true si cambio el modo REAL / SIM (la aplicacion reinicia el control). */
bool Ui_Key(Ui *u, char key, Settings *s, uint32_t now_ms);

/* Escribe las dos lineas de texto (16 caracteres, rellenas con espacios, mas el NUL). */
void Ui_Render(const Ui *u, const Settings *s, const Control *c, uint32_t now_ms,
               char line0[17], char line1[17]);

#endif /* UI_H */
