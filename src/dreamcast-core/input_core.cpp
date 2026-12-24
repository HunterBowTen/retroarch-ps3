/* SPDX-License-Identifier: GPL-3.0-or-later
 *
 * EXPERIMENT: replaces NotDC's ps3/ps3_input.cpp (GPLv3), with the same functions. RetroArch reads the pads.
 */
#include "types.h"
#include "dc_pad_bits.h"
#include "core.h"

#include <string.h>

#define PORTS 4

/* kcode: bit clear = pressed. */
u16 kcode[PORTS] = { 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF };
u32 vks[PORTS];
s8 joyx[PORTS], joyy[PORTS], joyrx[PORTS], joyry[PORTS];
u8 rt[PORTS], lt[PORTS];

static struct { bool connected; dc_pad pad; } in[PORTS];
static struct { float power, slope; double stop; u16 sent; } motor[PORTS];

double os_GetSeconds();

extern "C" void dc_input_set(uint32_t port, bool connected, const dc_pad *pad)
{
	in[port].connected = connected;
	in[port].pad = *pad;
}

void ps3_input_init() {}
void ps3_input_term() {}
void ps3_rumble_stop(void) { memset(motor, 0, sizeof motor); }

/* maple_cfg.cpp, at each command to a Puru Puru pack; inclination: how the strength falls until the end. */
void UpdateVibration(u32 port, float power, float inclination, u32 duration_ms)
{
	if (port >= PORTS)
		return;
	motor[port].power = power;
	motor[port].slope = inclination * power;
	motor[port].stop = os_GetSeconds() + duration_ms / 1000.0;
}

extern "C" bool dc_input_rumble(uint32_t port, uint16_t *strength)
{
	const double left = (motor[port].stop - os_GetSeconds()) * 1000.0;
	float p = left <= 0.0 ? 0.0f : motor[port].slope > 0.0f ? motor[port].slope * (float)left : motor[port].power;
	const u16 now = p >= 1.0f ? 0xFFFF : p <= 0.0f ? 0 : (u16)(p * 65535.0f);
	if (now == motor[port].sent)
		return false;
	*strength = motor[port].sent = now;
	return true;
}

/* Which Dreamcast ports have a controller; cap: how many NotDC allows. */
u32 ps3_pad_ports(u32 cap)
{
	u32 mask = 0;
	for (u32 i = 0; i < PORTS && i < cap; i++)
		mask |= in[i].connected ? 1u << i : 0;
	return mask;
}

void InitControllers(void)
{
	for (int i = 0; i < PORTS; i++)
	{
		kcode[i] = 0xFFFF;
		joyx[i] = joyy[i] = joyrx[i] = joyry[i] = 0;
		rt[i] = lt[i] = 0;
	}
}

void UpdateInputState(u32 port)
{
	if (port >= PORTS)
		return;
	const dc_pad &p = in[port].pad;
	kcode[port] = (u16)~p.buttons;
	lt[port] = p.lt;
	rt[port] = p.rt;
	if (p.lt)
		kcode[port] &= ~key_CONT_D;
	if (p.rt)
		kcode[port] &= ~key_CONT_C;
	joyx[port] = p.x;
	joyy[port] = p.y;
	joyrx[port] = p.rx;
	joyry[port] = p.ry;
}

/* Not here yet: light gun, maracas, keyboard, fishing rod. */
void InitLightGun(void) {}
void InitMaracas(void) {}
void InitKeyboard(void) {}
void InitFishingRod(void) {}
void UpdateLightGunState(u32) {}
void UpdateMaracasState(u32) {}
void UpdateKeyboardState(u32) {}
void UpdateFishingRodState(u32) {}
extern "C" u16 GetLightGunX(int) { return 0; }
extern "C" u16 GetLightGunY(int) { return 0; }
struct DC_KeyboardReport { u8 modifiers, leds, keys[6]; };
extern "C" const DC_KeyboardReport *GetKeyboardReport(int)
{
	static DC_KeyboardReport none;
	return &none;
}
extern "C" void ExitCombo_HostPoll() {}
