#include "pch.h"

extern volatile u32 system_ticks;

u32 elapsed(u32 now, u32 ref);
void timer0_init();
void enable_irq();
void do_irq();
void gpio_init();