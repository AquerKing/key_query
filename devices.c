#include "pch.h"

#include "devices.h"
#include "core.h"

void reset_devices()
{
	led_set(0);
	buzzer_set(0);
}

void led_set(u8 mask)
{
	u32 dat = GPKDAT;		  /* 读取当前GPKDAT的值（保留其他引脚状态） */
	dat |= LED_GPIO_MASK;	  /* 先把GPK4~7全部置1（熄灭所有LED），因为低电平点亮，置1就是熄灭 */
	dat &= ~((u32)mask << 4); /* 再把需要亮的位清0（左移4位是因为LED对应GPK4~7） */
	GPKDAT = dat;			  /* 写回GPKDAT寄存器 */
}

void led_unset(u8 mask)
{
	u32 dat = GPKDAT;
	dat |= ((u32)mask << 4);
	GPKDAT = dat;
}

void led_flip(u8 mask)
{
	u32 dat = GPKDAT;
	dat ^= (mask << 4);
	GPKDAT = dat;
}

void buzzer_set(u8 on)
{
	if (on)
		GPFDAT |= BUZZER_BIT; /* 设置GPF14为高电平，蜂鸣器鸣叫 */
	else
		GPFDAT &= ~BUZZER_BIT; /* 清除GPF14为低电平，蜂鸣器关闭 */
}

void buzzer_stop()
{
	buzzer_set(0);
}

#define DEFINE_KEY_PRESSED_RELEASE_FUNCTIONS(x)                                                                        \
	u8 k##x##_released(u32 now)                                                                                        \
	{                                                                                                                  \
		static volatile u8 last_state = 0;                                                                             \
		u8 current_state = read_k##x(now);                                                                             \
		if (last_state == 1 && current_state == 0)                                                                     \
		{                                                                                                              \
			last_state = current_state;                                                                                \
			return 1;                                                                                                  \
		}                                                                                                              \
		else                                                                                                           \
		{                                                                                                              \
			last_state = current_state;                                                                                \
			return 0;                                                                                                  \
		}                                                                                                              \
	}                                                                                                                  \
	u8 k##x##_pressed(u32 now)                                                                                         \
	{                                                                                                                  \
		static volatile u8 last_state = 0;                                                                             \
		u8 current_state = read_k##x(now);                                                                             \
		if (last_state == 0 && current_state == 1)                                                                     \
		{                                                                                                              \
			last_state = current_state;                                                                                \
			return 1;                                                                                                  \
		}                                                                                                              \
		else                                                                                                           \
		{                                                                                                              \
			last_state = current_state;                                                                                \
			return 0;                                                                                                  \
		}                                                                                                              \
	}

DEFINE_KEY_PRESSED_RELEASE_FUNCTIONS(1);
DEFINE_KEY_PRESSED_RELEASE_FUNCTIONS(2);
DEFINE_KEY_PRESSED_RELEASE_FUNCTIONS(3);
DEFINE_KEY_PRESSED_RELEASE_FUNCTIONS(4);

#define DEFINE_READ_KEY(x)                                                                                             \
	u8 read_k##x(u32 now)                                                                                              \
	{                                                                                                                  \
		static volatile u8 last_state = 0;                                                                             \
		static volatile u32 last_change_tick = 0;                                                                      \
                                                                                                                       \
		/*u8 current_state = (GPNDAT & K##x##_MASK) ? 1 : 0;*/                                                         \
		u8 current_state = (GPNDAT & K##x##_MASK) ? 0 : 1;                                                             \
                                                                                                                       \
		if (current_state == last_state)                                                                               \
		{                                                                                                              \
			return current_state;                                                                                      \
		}                                                                                                              \
                                                                                                                       \
		if (elapsed(now, last_change_tick) > KEY_BOUNCE_TICKS)                                                         \
		{                                                                                                              \
			last_change_tick = now;                                                                                    \
			last_state = current_state;                                                                                \
			return current_state;                                                                                      \
		}                                                                                                              \
		else                                                                                                           \
		{                                                                                                              \
			return last_state;                                                                                         \
		}                                                                                                              \
	}

DEFINE_READ_KEY(1);
DEFINE_READ_KEY(2);
DEFINE_READ_KEY(3);
DEFINE_READ_KEY(4);

#define DEFINE_LONG_PRESSED_KEY(x)                                                                                     \
	u8 k##x##_long_pressed(u32 now)                                                                                    \
	{                                                                                                                  \
		static volatile u32 first_pressed_tick = 0;                                                                    \
		static volatile u8 in_detecting = 0;                                                                           \
                                                                                                                       \
		if (k##x##_pressed(now))                                                                                       \
		{                                                                                                              \
			if (!in_detecting)                                                                                         \
			{                                                                                                          \
				first_pressed_tick = now;                                                                              \
				in_detecting = 1;                                                                                      \
			}                                                                                                          \
			return 0;                                                                                                  \
		}                                                                                                              \
                                                                                                                       \
		if (k##x##_released(now))                                                                                      \
		{                                                                                                              \
			if (in_detecting && elapsed(now, first_pressed_tick) > KEY_LONG_PRESSED_TICKS)                             \
			{                                                                                                          \
				in_detecting = 0;                                                                                      \
				return 1;                                                                                              \
			}                                                                                                          \
			in_detecting = 0;                                                                                          \
			return 0;                                                                                                  \
		}                                                                                                              \
                                                                                                                       \
		if (in_detecting && elapsed(now, first_pressed_tick) > KEY_LONG_PRESSED_TICKS)                                 \
		{                                                                                                              \
			return 1;                                                                                                  \
		}                                                                                                              \
                                                                                                                       \
		return 0;                                                                                                      \
	}

DEFINE_LONG_PRESSED_KEY(1);
DEFINE_LONG_PRESSED_KEY(2);
DEFINE_LONG_PRESSED_KEY(3);
DEFINE_LONG_PRESSED_KEY(4);

u8 led_light_up(u32 now, u8 led_state_mask_in_delay, u8 led_state_mask, u32 delay_ticks, u32 led_ticks, u8 force_reset)
{
	static volatile u32 last_ticks = 0;
	static volatile u32 rest_ticks = 0;
	static volatile u8 in_showing = 0;
	static volatile u8 action_state = ACTION_IDLE;

	if (force_reset)
	{
		last_ticks = now;
		rest_ticks = 0;
		in_showing = 0;
		action_state = ACTION_IDLE;
	}

	if (last_ticks == now)
	{
		return 0;
	}

	if (!in_showing)
	{
		action_state = ACTION_DELAY;
		last_ticks = now;
		rest_ticks = delay_ticks - 1;
		in_showing = 1;
		led_set(led_state_mask_in_delay);
		return 0;
	}

	if (rest_ticks == 0)
	{
		if (action_state == ACTION_DELAY)
		{
			action_state = ACTION_LED;
			rest_ticks = led_ticks - 1;
			led_set(led_state_mask);
		}
		else if (action_state == ACTION_LED)
		{
			action_state = ACTION_IDLE;
			in_showing = 0;
			led_set(0);
			return 1;
		}
	}
	else
	{
		last_ticks = now;
		rest_ticks--;
	}

	return 0;
}

u8 buzzer_make_sound(u32 now, u32 delay_ticks, u32 buzzer_ticks, u8 force_reset)
{
	static volatile u32 last_ticks = 0;
	static volatile u32 rest_ticks = 0;
	static volatile u8 in_showing = 0;
	static volatile u8 action_state = ACTION_IDLE;

	if (force_reset)
	{
		rest_ticks = 0;
		in_showing = 0;
		action_state = ACTION_IDLE;
		return 0;
	}

	if (last_ticks == now)
	{
		return 0;
	}

	if (!in_showing)
	{
		action_state = ACTION_DELAY;
		last_ticks = now;
		rest_ticks = delay_ticks - 1;
		in_showing = 1;
		buzzer_set(0);
		return 0;
	}

	if (rest_ticks == 0)
	{
		if (action_state == ACTION_DELAY)
		{
			action_state = ACTION_LED;
			rest_ticks = buzzer_ticks - 1;
			buzzer_set(1);
		}
		else if (action_state == ACTION_LED)
		{
			action_state = ACTION_IDLE;
			in_showing = 0;
			buzzer_set(0);
			return 1;
		}
	}
	else
	{
		last_ticks = now;
		rest_ticks--;
	}

	return 0;
}