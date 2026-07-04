#pragma once

typedef unsigned int u32;	/* 无符号32位整数，用于寄存器操作、时间计数等 */
typedef unsigned short u16; /* 无符号16位整数 */
typedef unsigned char u8;	/* 无符号8位整数，用于位掩码、小数值等 */

/* ---------- 寄存器访问宏：把地址转成指针，直接读写寄存器 ---------- */
/* 使用宏定义将物理地址转换为指向volatile的指针，确保编译器不会优化掉寄存器读写
 */
#define REG32(addr) (*(volatile u32 *)(addr))

/* ---------- 看门狗寄存器 ---------- */
/* 看门狗定时器控制寄存器，写入0可关闭看门狗，避免系统复位 */
#define WTCON REG32(0x7E004000)

/* ---------- GPF 端口（蜂鸣器接 GPF14） ---------- */
#define GPFCON REG32(0x7F0080A0) /* 配置寄存器：设置引脚为输入/输出模式 */
#define GPFDAT REG32(0x7F0080A4) /* 数据寄存器：读写引脚电平值 */
#define GPFPUD REG32(0x7F0080A8) /* 上下拉电阻配置寄存器 */

/* ---------- GPK 端口（LED1~LED4 接 GPK4~GPK7） ---------- */
#define GPKCON0 REG32(0x7F008800) /* 配置寄存器（低16位控制GPK0~3，高16位控制GPK4~7） */
#define GPKDAT REG32(0x7F008808)  /* 数据寄存器 */
#define GPKPUD REG32(0x7F00880C)  /* 上下拉电阻配置寄存器 */

/* ---------- GPN 端口（K1~K4 接 GPN0~GPN3） ---------- */
#define GPNCON REG32(0x7F008830) /* 配置寄存器 */
#define GPNDAT REG32(0x7F008834) /* 数据寄存器 */
#define GPNPUD REG32(0x7F008838) /* 上下拉电阻配置寄存器 */

/* ---------- Timer0 定时器寄存器 ---------- */
#define TCFG0                                                                                                          \
	REG32(0x7F006000)			 /* 预分频器配置寄存器（Timer0使用预分频器0）                         \
								  */
#define TCFG1 REG32(0x7F006004)	 /* MUX分频器配置寄存器（选择Timer0的时钟分频倍数） */
#define TCON REG32(0x7F006008)	 /* 定时器控制寄存器（启动/停止/手动更新/自动重装等） */
#define TCNTB0 REG32(0x7F00600C) /* 计数初始值寄存器（写入后会在手动更新时装入计数器） */
#define TCMPB0                                                                                                         \
	REG32(0x7F006010)				 /* 比较值寄存器（用于PWM输出，本程序不使用）                   \
									  */
#define TINT_CSTAT REG32(0x7F006044) /* 定时器中断控制和状态寄存器 */

/* ---------- VIC 中断控制器 ---------- */
#define VIC0INTSELECT                                                                                                  \
	REG32(0x7120000C)					 /* 中断类型选择寄存器（0=IRQ，1=FIQ）                             \
										  */
#define VIC0INTENABLE REG32(0x71200010)	 /* 中断使能寄存器（写1使能中断） */
#define VIC0INTENCLEAR REG32(0x71200014) /* 中断禁止寄存器（写1禁止中断） */
#define VIC0ADDRESS                                                                                                    \
	REG32(0x71200F00)					 /* 中断向量地址寄存器（读取得到中断服务函数地址，写0结束中断）              \
										  */
#define VIC1ADDRESS REG32(0x71300F00)	 /* VIC1的中断向量地址寄存器（本程序不使用VIC1） */
#define VIC0VECTADDR23 REG32(0x7120015C) /* 第23号中断的向量地址寄存器（Timer0使用23号中断） */

/* ============================================================
 *  LED 掩码定义
 *  用bit0~bit3分别代表LED1~LED4，方便位运算
 * ============================================================ */
#define LED1_MASK 0x01u												 /* LED1 = bit0，对应GPK4 */
#define LED2_MASK 0x02u												 /* LED2 = bit1，对应GPK5 */
#define LED3_MASK 0x04u												 /* LED3 = bit2，对应GPK6 */
#define LED4_MASK 0x08u												 /* LED4 = bit3，对应GPK7 */
#define LED_ALL_MASK (LED1_MASK | LED2_MASK | LED3_MASK | LED4_MASK) /* 全部LED = 0x0F，bit0~3全1 */
#define LED_GPIO_MASK (0xFu << 4) /* GPK4~GPK7对应的硬件引脚掩码 = 0xF0，对应GPKDAT的bit4~7 */

/* ============================================================
 *  按键掩码定义
 * ============================================================ */
#define KEY1_MASK 0x01u												 /* K1 = bit0，对应GPN0 */
#define KEY2_MASK 0x02u												 /* K2 = bit1，对应GPN1 */
#define KEY3_MASK 0x04u												 /* K3 = bit2，对应GPN2 */
#define KEY4_MASK 0x08u												 /* K4 = bit3，对应GPN3 */
#define KEY_ALL_MASK (KEY1_MASK | KEY2_MASK | KEY3_MASK | KEY4_MASK) /* 所有按键 = 0x0F */

/* 蜂鸣器引脚位 */
#define BUZZER_BIT (1u << 14) /* GPF14 = bit14 */

/* ============================================================
 *  Timer0 配置常量
 * ============================================================ */
#define TIMER0_IRQ_BIT 23u					   /* Timer0中断号是23（ARM中断控制器中的中断号） */
#define TIMER0_IRQ_MASK (1u << TIMER0_IRQ_BIT) /* 中断掩码 = 1<<23 */
#define TIMER0_INT_ENABLE (1u << 0)			   /* 中断使能位 = bit0 */
#define TIMER0_INT_PENDING (1u << 5)		   /* 中断挂起标志位 = bit5（写1清中断） */
#define TIMER0_START (1u << 0)				   /* 启动位 = bit0（用于TCON寄存器） */
#define TIMER0_MANUAL (1u << 1)				   /* 手动更新位 = bit1（将TCNTB0的值加载到计数器） */
#define TIMER0_AUTO_RELOAD (1u << 3)		   /* 自动重装位 = bit3（计数器减到0后自动重装初始值） */
#define TIMER0_PRESCALER 65u				   /* 预分频值：65+1=66分频（PCLK=66MHz，分频后=1MHz） */
#define TIMER0_MUX_BITS 4u					   /* MUX分频：4 = 16分频（1MHz / 16 = 62.5kHz） */
#define TIMER0_RELOAD 625u					   /* 计数初值：62500Hz / 625 = 100Hz = 10ms（每10ms触发一次中断） */

#define K1_MASK (1 << 0)
#define K2_MASK (1 << 1)
#define K3_MASK (1 << 2)
#define K4_MASK (1 << 3)
#define KEY_RELEASED 0
#define KEY_PRESSED 1
#define KEY_LONG_PRESSED 2

#define INPUT_DONE_TICKS 300
#define KEY_BOUNCE_TICKS 2
#define KEY_LONG_PRESSED_TICKS 200

#define HALF_SECOND_TICKS 50
#define ONE_SECOND_TICKS 100
#define TWO_SECONDS_TICKS 200

#define LED_ACTION_TICKS 75
#define BUZZER_ACTION_TICKS 75

#define MODE_INPUT 0
#define MODE_RESPONSE 1

#define ACTION_IDLE 0
#define ACTION_DELAY 1
#define ACTION_LED 2
#define ACTION_BUZZER 3
#define ACTION_DISABLED 4