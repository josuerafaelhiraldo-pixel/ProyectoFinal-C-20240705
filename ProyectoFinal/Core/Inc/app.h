/* app.h - Aplicacion del control de nivel de un tanque. main.c solo llama a estas dos. */
#ifndef APP_H
#define APP_H

void App_Init(void);    /* una vez, despues de todos los MX_*_Init() */
void App_Run(void);     /* en cada vuelta del while(1) de main: no espera nunca */

#endif /* APP_H */
