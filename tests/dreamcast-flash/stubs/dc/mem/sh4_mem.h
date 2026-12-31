/* Stands in for NotDC's dc/mem/sh4_mem.h: only the flash array. */
#pragma once
#include "types.h"
struct FlashArray
{
	u8* data;
	u32 Size;
	u8& operator[](u32 i) { return data[i]; }
};
extern FlashArray flash_b;
