雷磊 这个板子SMT下单了 预计是4/2号贴好 4/3号到你手头上4/7号要寄给客户。
1、你先看下原理图 这个芯片之前用过 灯效（完全按照上次的灯效 简单流水）这块应该问题不大 
2、尾门信号这块 上次的样件没有调通 这次要实现 这批次是总成的T0样件了
3、快充的功能 我会下单买一个测试的仪器给你 到时候我们测下 测完了没问题 我申请7天无理由退货

# port分析

P1.1/PWM1N -> PWM1

P1.2/PWM2P -> PWM2

P1.3/PWM2N -> PWM3

P1.4/PWM3P -> PWM4

P1.5/PWM3N -> PWM5

P3.3/PWM4N 2 -> PWM6

P3.4/PWM8 2 -> PWM7

P1.0/PWM1P -> PWM8

P3.6 -> TOUCH_IO

P3.7 -> DOOR_SIG_MCU

# 灯效总结

24LEDS

上电后3颗为一组，间隔300ms，流水直至全部点亮

常亮时按键500ms渐灭

熄灭时按键触发同样的流水灯效

![image-20260328132621852](C:\Users\11475\AppData\Roaming\Typora\typora-user-images\image-20260328132621852.png)

![image-20260328132702390](C:\Users\11475\AppData\Roaming\Typora\typora-user-images\image-20260328132702390.png)

![image-20260328132827631](C:\Users\11475\AppData\Roaming\Typora\typora-user-images\image-20260328132827631.png)

![image-20260328133059305](C:\Users\11475\AppData\Roaming\Typora\typora-user-images\image-20260328133059305.png)