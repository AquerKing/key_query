#pragma once

#include "pch.h"

void reset_devices();

void led_set(u8 mask);
void led_unset(u8 mask);
void led_flip(u8 mask);

u8 led_light_up(u32 now, u8 led_state_mask_in_delay, u8 led_state_mask, u32 delay_ticks, u32 led_ticks, u8 force_reset);

void buzzer_set(u8 on);
void buzzer_stop();

u8 buzzer_make_sound(u32 now, u32 delay_ticks, u32 buzzer_ticks, u8 force_reset);

u8 read_k1(u32 now);
u8 read_k2(u32 now);
u8 read_k3(u32 now);
u8 read_k4(u32 now);

u8 k1_pressed(u32 now);
u8 k2_pressed(u32 now);
u8 k3_pressed(u32 now);
u8 k4_pressed(u32 now);

u8 k1_released(u32 now);
u8 k2_released(u32 now);
u8 k3_released(u32 now);
u8 k4_released(u32 now);

u8 k1_long_pressed(u32 now);
u8 k2_long_pressed(u32 now);
u8 k3_long_pressed(u32 now);
u8 k4_long_pressed(u32 now);