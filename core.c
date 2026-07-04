#include "core.h"

#include "devices.h"
#include "work.h"

volatile u32 system_ticks = 0;

u32 elapsed(u32 now, u32 ref)
{
	return now - ref;
}

void enable_irq()
{
	__asm__ volatile("mrs r0, cpsr\n"	   /* 读取CPSR寄存器的值到r0 */
					 "bic r0, r0, #0x80\n" /* 清除bit7（I位），bic是位清除指令，#0x80 = 128 = bit7 */
					 "msr cpsr_c, r0\n"	   /* 将r0的值写回CPSR的控制字段（cpsr_c） */
					 :
					 :
					 : "r0", "cc", "memory" /* 告知编译器：r0被修改，条件码可能改变，内存可能改变 */
	);
}

void do_irq()
{
	/* 判断中断来源是否为Timer0 */
	if (TINT_CSTAT & TIMER0_INT_PENDING)
	{
		TINT_CSTAT = TIMER0_INT_ENABLE | TIMER0_INT_PENDING; /* 写1清除中断挂起标志 */
		system_ticks++;										 /* 扫描按键（带消抖） */

		// work(system_ticks);
	}
	/* 通知VIC中断控制器：当前中断处理结束 */
	VIC0ADDRESS = 0;
	VIC1ADDRESS = 0;
}

void timer0_init()
{
	u32 value;

	/* ===== 配置VIC中断控制器（VIC = Vectored Interrupt Controller） ===== */
	VIC0INTENCLEAR = TIMER0_IRQ_MASK;  /* 先禁止Timer0中断（保险起见） */
	VIC0INTSELECT &= ~TIMER0_IRQ_MASK; /* 设为IRQ类型（不是FIQ），0=IRQ，1=FIQ */
	VIC0VECTADDR23 = (u32)do_irq;	   /* 设置第23号中断的处理函数地址（Timer0使用23号中断） */

	/* ===== 停止定时器（准备配置） ===== */
	TCON &= ~0xFu; /* 清除Timer0的控制位（bit0~3） */

	/* ===== 配置预分频器0：65+1=66分频 ===== */
	/* PCLK = 66MHz（典型值），66MHz/66 = 1MHz */
	value = TCFG0;
	value &= ~0xFFu;		   /* 清除预分频器0的配置位（bit0~7） */
	value |= TIMER0_PRESCALER; /* 设置为65（实际分频为66） */
	TCFG0 = value;

	/* ===== 配置MUX分频器：4 = 16分频 ===== */
	/* 1MHz / 16 = 62.5kHz = 62500Hz */
	value = TCFG1;
	value &= ~0xFu;			  /* 清除Timer0的MUX配置位（bit0~3） */
	value |= TIMER0_MUX_BITS; /* 设置为4（16分频） */
	TCFG1 = value;

	/* ===== 设置计数初值 ===== */
	/* 62500Hz / 625 = 100Hz = 10ms */
	TCNTB0 = TIMER0_RELOAD; /* 设置计数初始值 */
	TCMPB0 = 0;				/* 比较值设为0（本程序不使用PWM） */

	/* ===== 清除中断挂起标志，使能中断 ===== */
	TINT_CSTAT = TIMER0_INT_ENABLE | TIMER0_INT_PENDING; /* 写1清中断挂起，同时使能中断 */

	/* ===== 手动更新计数器 ===== */
	/* 手动更新会将TCNTB0的值装入计数器，同时清除计数器 */
	TCON = (TCON & ~0xFu) | TIMER0_MANUAL;

	/* ===== 启动定时器：自动重装 + 启动 ===== */
	TCON = (TCON & ~0xFu) | TIMER0_AUTO_RELOAD | TIMER0_START;

	/* ===== 清除VIC地址寄存器，使能中断 ===== */
	VIC0ADDRESS = 0;				 /* 清除VIC地址 */
	VIC1ADDRESS = 0;				 /* 清除VIC1地址 */
	VIC0INTENABLE = TIMER0_IRQ_MASK; /* 使能Timer0中断 */
}

void gpio_init()
{
	u32 value;

	WTCON = 0; /* 关闭看门狗定时器（防止程序运行中被复位） */

	/* ===== 配置GPK4~7为输出（LED1~LED4） ===== */
	value = GPKCON0;
	value &= ~(0xFFFFu << 16); /* 清除GPK4~7的配置位（每引脚占2位，共8个引脚，需要清除16位） */
	value |= (0x1111u << 16);  /* 设为输出模式（0x1，每个引脚2位，共4个引脚，所以是0x1111） */
	GPKCON0 = value;
	GPKPUD &= ~(0xFFu << 8); /* 禁止GPK4~7的上下拉电阻 */
	led_set(0);

	/* ===== 配置GPN0~3为输入（K1~K4），并启用上拉电阻 ===== */
	GPNCON &= (~0xFFu); /* 清除GPN0~3的配置位（每引脚2位，共4个引脚，需要清除8位） */
	GPNPUD &= ~0xFFu;	/* 先清除GPN0~3的上下拉配置（每引脚2位） */
	GPNPUD |= 0xAAu;	/* 设置为上拉模式（0b10，即2，0xAA = 0b10101010） */

	/* ===== 配置GPF14为输出（蜂鸣器） ===== */
	GPFCON &= ~(0x3u << 28); /* 清除GPF14的配置位（bit28~29） */
	GPFCON |= (0x1u << 28);	 /* 设为输出模式（0x1，即01） */
	GPFPUD &= ~(0x3u << 28); /* 禁止GPF14的上下拉电阻 */
	buzzer_set(0);			 /* 初始蜂鸣器关闭 */
}