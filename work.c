#include "work.h"

#include "core.h"
#include "devices.h"
#include "pch.h"

u32 clamp(u32 value, u32 min, u32 max)
{
	if (value < min)
	{
		return min;
	}
	if (value > max)
	{
		return max;
	}
	return value;
}

// 如果出现 udiv/umod 或者 raise 相关错误，取消下列注释
#define DIV_MOD_AS_FUNC

#ifdef DIV_MOD_AS_FUNC

unsigned int udiv(unsigned int dividend, unsigned int divisor)
{
	unsigned int quotient = 0;

	if (divisor == 0)
	{
		return 0;
	}

	while (dividend >= divisor)
	{
		dividend -= divisor;
		quotient++;
	}

	return quotient;
}

unsigned int umod(unsigned int dividend, unsigned int divisor)
{
	if (divisor == 0)
	{
		return 0;
	}

	while (dividend >= divisor)
	{
		dividend -= divisor;
	}

	return dividend;
}

#define UDIV(x, y) (udiv(x, y))
#define UMOD(x, y) (umod(x, y))
#else
#define UDIV(x, y) (x / y)
#define UMOD(x, y) (x % y)
#endif

#define ms(x) (62500 * x / 1000)

#define RESPONSE_IDLE 0
#define RESPONSE_K3 1
#define RESPONSE_SHOW 2
#define RESPONSE_WAIT 3
#define RESPONSE_STREAM_LED 4

#define COMPARE_VALUE 6

static volatile u32 num = 0;
static volatile u32 tens = 0;
static volatile u32 ones = 0;

static volatile u8 run_mode = MODE_INPUT;
static volatile u8 response_state = RESPONSE_IDLE;
static volatile u32 last_input_ticks = 0;

static volatile u32 last_pressed_ticks = 0;

static volatile u8 ignore_once = 0;

static volatile u32 tens_to_show = 0;
static volatile u32 ones_to_show = 0;
static volatile u32 total_to_show = 0;

static volatile u8 stream_led_state = 0;
static volatile u8 stream_led_state_count = 6;
static volatile u8 stream_led_state_sequence[64] = {LED4_MASK, LED3_MASK, LED2_MASK, LED1_MASK, LED2_MASK, LED3_MASK};

void reset_state(u32 now)
{
	num = 0;
	tens = 0;
	ones = 0;

	run_mode = MODE_INPUT;
	response_state = RESPONSE_IDLE;
	last_input_ticks = now;

	tens_to_show = 0;
	ones_to_show = 0;
	total_to_show = 0;

	stream_led_state = 0;
}

void update_num()
{
	num = UMOD(tens, 10) * 10 + UMOD(ones, 10);
}

void work(u32 now)
{
	if (k4_pressed(now))
	{
		last_pressed_ticks = now;
	}

	if (k4_released(now))
	{
		if (elapsed(now, last_pressed_ticks) > INPUT_DONE_TICKS)
		{
			reset_state(now);
			reset_devices();

			led_light_up(now, 0, 0, 1, 1, 1);
			buzzer_make_sound(now, 1, 1, 1);
		}
		else
		{
			run_mode = MODE_RESPONSE;
			response_state = RESPONSE_STREAM_LED;

			stream_led_state = 0;
			led_light_up(now, 0, 0, 1, 1, 1);
		}
		return;
	}

	if (k3_pressed(now))
	{
		run_mode = MODE_RESPONSE;
		response_state = RESPONSE_K3;
		update_num();
		total_to_show = num;
		led_light_up(now, 0, LED_ALL_MASK, ONE_SECOND_TICKS, HALF_SECOND_TICKS, 1);
		return;
	}

	if (run_mode == MODE_INPUT)
	{
		if (k1_pressed(now))
		{
			ones++;
			last_input_ticks = now;
		}
		if (k2_pressed(now))
		{
			tens++;
			last_input_ticks = now;
		}

		if (elapsed(now, last_input_ticks) > INPUT_DONE_TICKS)
		{
			run_mode = MODE_RESPONSE;
			response_state = RESPONSE_SHOW;
			update_num();
			tens_to_show = tens;
			ones_to_show = ones;
			led_light_up(now, 0, 0, 1, 1, 1);
			return;
		}
		return;
	}

	if (run_mode == MODE_RESPONSE)
	{
		if (response_state == RESPONSE_SHOW)
		{
			if (ones_to_show)
			{
				if (led_light_up(now, 0, LED1_MASK, ONE_SECOND_TICKS, HALF_SECOND_TICKS, 0))
				{
					ones_to_show--;
				}
			}
			else if (tens_to_show)
			{
				if (led_light_up(now, 0, LED2_MASK, ONE_SECOND_TICKS, HALF_SECOND_TICKS, 0))
				{
					tens_to_show--;
				}
			}
			else
			{
				response_state = RESPONSE_IDLE;
			}
		}
		else if (response_state == RESPONSE_K3)
		{
			static volatile u8 current_task = ACTION_LED;
			if (total_to_show)
			{
				if (current_task == ACTION_LED)
				{
					if (UMOD(num, COMPARE_VALUE) == 0)
					{
						if (led_light_up(now, 0, LED_ALL_MASK, ONE_SECOND_TICKS, HALF_SECOND_TICKS, 0))
						{
							total_to_show--;
						}
					}
					else
					{
						if (led_light_up(now, 0, LED_ALL_MASK, TWO_SECONDS_TICKS, HALF_SECOND_TICKS, 0))
						{
							total_to_show--;
						}
					}
				}
				else if (current_task == ACTION_BUZZER)
				{
					if (UMOD(num, COMPARE_VALUE) == 0)
					{
						if (buzzer_make_sound(now, ONE_SECOND_TICKS, HALF_SECOND_TICKS, 0))
						{
							total_to_show--;
						}
					}
					else
					{
						if (buzzer_make_sound(now, TWO_SECONDS_TICKS, HALF_SECOND_TICKS, 0))
						{
							total_to_show--;
						}
					}
				}
			}
			else
			{
				if (current_task == ACTION_LED)
				{
					current_task = ACTION_BUZZER;

					if (UMOD(num, COMPARE_VALUE) == 0)
					{
						led_set(LED1_MASK | LED4_MASK);
					}
					else
					{
						led_set(LED2_MASK | LED3_MASK);
					}

					total_to_show = num;
				}
				else
				{
					current_task = ACTION_LED;
					response_state = RESPONSE_IDLE;
				}
			}
		}
		else if (response_state == RESPONSE_STREAM_LED)
		{
			if (led_light_up(now, stream_led_state_sequence[stream_led_state],
							 stream_led_state_sequence[stream_led_state], 1, HALF_SECOND_TICKS, 0))
			{
				stream_led_state = UMOD((stream_led_state + 1), stream_led_state_count);
			}
		}
	}
}