#ifndef KEYREAD_H__
#define KEYREAD_H__

#include "config.h"

#define KEY_NULL_VALUE        0x0000U
#define KEY_BTN1_VALUE        0x1001U  /* 短按释放 */
#define KEY_HOLDING_VALUE     0xFFFFU  /* 按住中，未达长按阈值 */
#define KEY_BTN1_LONG_HOLD    (0x1000U + KEY_BTN1_VALUE)  /* 0x2001，长按达到阈值 */
#define KEY_BTN1_LONG_RELEASE (0x8000U + KEY_BTN1_VALUE)  /* 0x9001，长按后释放 */

uint32_t Key_Read(uint32_t keyLongTimes);

#endif