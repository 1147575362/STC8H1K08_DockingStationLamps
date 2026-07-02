#include "keyRead.h"

#define TOUCH_KEY_DISABLE 1


static uint32_t Key_Scan(void)
{
#if TOUCH_KEY_DISABLE
  return KEY_NULL_VALUE;
#else
  uint32_t keyTemp;

  if (PIN_TOUCH_IO == 1)
  {
    keyTemp = KEY_BTN1_VALUE;
  }
  else
  {
    keyTemp = KEY_NULL_VALUE;
  }

  return keyTemp;
#endif
}

//读取独立按键键值
uint32_t Key_Read(uint32_t keyLongTimes)
{
  static uint32_t keyValue = 0;    //键值
  static uint32_t keyState = 0;    //键盘状态
  static uint32_t keyTemp = 0;     //中间量
  static uint32_t keyOldValue = 0; //上一次键值

  static uint32_t keyDelay = 0; //长按键延时参数
  static uint32_t keyFlag = 0;  //长按键标志位

  keyTemp = Key_Scan(); //读取键值

  switch (keyState)
  {
  case 0:
    if (keyTemp == 0) //按键没有按下,所以读取到是0
    {
      keyValue = 0; //保存键值为0
    }
    else
    {
      keyOldValue = keyTemp; //保存此次键值
      keyState = 1;          //跳转到消抖
    }
    break;

  case 1:
    keyState = 2; //跳转到读取第二此键值
    break;

  case 2:
    if (keyTemp == keyOldValue) //如果两次键值相等
    {
      keyState = 3; //跳转到检测按键释放状态
    }
    else
    {
      keyValue = 0; //错误键值
      keyState = 0; //跳转到重新检测按键是否按下
    }
    break;

  case 3:
    if (keyTemp == 0) //如果按键释放
    {
      keyState = 4; //跳转到消抖释放按键
      keyDelay = 0;
    }
    else
    {
      keyDelay++;
      if (keyDelay >= 100) //长按键如果有 KEY_LONG_TIME
      {
        keyFlag = 1; //置长按键标志
      }
      //if((keyFlag == 1) && (keyDelay >= KEY_LONG_ENABLE_TIME))	//每隔 KEY_LONG_ENABLE_TIME 发送一次长按键键值
      if ((keyFlag == 1) && (keyDelay >= keyLongTimes))
      {
        keyDelay = 0;
        keyValue =  0x1000 + keyTemp; //组合成长按键连续值
      }
      else
      {                    //zhangwen modify 2011.10.12 修改0->0xFFFF
        keyValue = 0xFFFF; //表征按键仍长按, 未释放
      }
    }
    break;

  case 4:
    keyState = 5; //消抖
    break;

  case 5:
    if (keyTemp == 0)
    {
      if (keyFlag == 0)
      {
        keyValue = keyOldValue; //保存键值
      }
      else
      {
        keyFlag = 0;
        //keyValue = 0;			//zhangwen modify 2012.05.28  修改0->0xAAAA
        //keyValue = 0xAAAA;	//表征长按键被释放
        keyValue = 0x8000 + keyOldValue; //组合成长按键释放值
      }
      keyState = 0;
    }
    else
    {
      keyState = 3;
    }
    break;

  default:
    keyState = 0;
    break;
  }
  return keyValue; //返回键值
}
