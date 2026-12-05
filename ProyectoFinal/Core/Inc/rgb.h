/* rgb.h - LED RGB externo (tres salidas, una resistencia por color).
 * Verde = normal, azul = bomba encendida, rojo = alarma. */
#ifndef RGB_H
#define RGB_H

typedef enum {
    RGB_OFF = 0,
    RGB_GREEN,
    RGB_BLUE,
    RGB_RED
} RgbColor;

void Rgb_Init(void);            /* apaga el LED; despues de MX_GPIO_Init */
void Rgb_Set(RgbColor c);

#endif /* RGB_H */
