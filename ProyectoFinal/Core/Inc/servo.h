/* servo.h - Servo de la valvula en PA5 (TIM2 canal 1, PWM de 20 ms).
 * TIM2 cuenta a 1 MHz (1 us por cuenta): el registro de comparacion es el ancho del pulso en us.
 * Solo se usa desde main. */
#ifndef SERVO_H
#define SERVO_H

#include <stdbool.h>

bool Servo_Init(void);                  /* despues de MX_TIM2_Init; arranca con la valvula cerrada */
void Servo_Set(bool open);              /* abierta (bomba encendida) o cerrada (bomba apagada) */
bool Servo_IsOpen(void);

#endif /* SERVO_H */
