#ifndef APP_LIGHT_H
#define APP_LIGHT_H

#include "config.h"

#define LIGHT_STATE_OFF    0U
#define LIGHT_STATE_ON     1U

void App_LightInit(void);
void App_LightTask(void);

#endif
