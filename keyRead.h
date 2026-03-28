#ifndef KEYREAD_H__
#define KEYREAD_H__

#include "config.h"
#define KEY_NULL_VALUE 0x0000
#define KEY_BTN1_VALUE 0x1001



static uint32_t Key_Scan(void);
static uint32_t Key_Read(uint32_t keyLongTimes);
#endif