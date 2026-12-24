/* Checks where the CRT TV Picture (patch 0043) puts games: scripts/crt-tv-test.sh */
#include <stdio.h>
#include "rsx_crt_tv.h"

static int failures;
#define CHECK(c, ...) do { if (!(c)) { failures++; printf("FAIL: " __VA_ARGS__); printf("\n"); } } while (0)

/* The game line a screen row samples, as the RSX does it: at the row's centre */
static int line_at(const rsx_crt_tv_rect_t *r, unsigned lines, unsigned row)
{
   if (row < r->y || row >= r->y + r->height)
      return -1;
   return (int)((row - r->y + 0.5) * lines / r->height);
}

int main(void)
{
   static const unsigned heights[2] = { 480, 576 };
   rsx_crt_tv_rect_t r;
   unsigned i, lines, row;

   for (i = 0; i < 2; i++)
   {
      unsigned h = heights[i];
      for (lines = 1; lines * 2 <= h; lines++)
      {
         if (!rsx_crt_tv_rect(720, h, lines, 4.0f / 3, 4.0f / 3, &r))
         {
            CHECK(0, "%u lines on %u refused", lines, h);
            continue;
         }
         CHECK(r.height == lines * 2, "%u on %u: height %u", lines, h, r.height);
         CHECK(!(r.y & 1), "%u on %u: starts on odd row %u", lines, h, r.y);
         CHECK(r.y + r.height <= h && r.x + r.width <= 720, "%u on %u: off screen", lines, h);
         /* Both fields carry the same line at the same place */
         for (row = 0; row < h; row += 2)
            CHECK(line_at(&r, lines, row) == line_at(&r, lines, row + 1),
                  "%u on %u: fields differ at row %u", lines, h, row);
      }
      for (; lines <= h + 200; lines++)
         if (rsx_crt_tv_rect(720, h, lines, 4.0f / 3, 4.0f / 3, &r))
            CHECK(r.height == lines && lines <= h && !(r.y & 1),
                  "%u on %u: %u rows from %u", lines, h, r.height, r.y);
   }

   /* 4:3 over the full height is the full width, on both standards */
   CHECK(rsx_crt_tv_rect(720, 480, 240, 4.0f / 3, 4.0f / 3, &r) && r.width == 720 && !r.y, "NTSC full width: %u", r.width);
   CHECK(rsx_crt_tv_rect(720, 576, 288, 4.0f / 3, 4.0f / 3, &r) && r.width == 720 && !r.y, "PAL full width: %u", r.width);
   /* SNES */
   CHECK(rsx_crt_tv_rect(720, 480, 224, 4.0f / 3, 4.0f / 3, &r) && r.width == 672 && r.y == 16, "SNES: %ux%u", r.width, r.height);
   /* A 4:3 game on a widescreen CRT is 3/4 of the width */
   CHECK(rsx_crt_tv_rect(720, 480, 240, 4.0f / 3, 16.0f / 9, &r) && r.width == 540, "16:9 TV: %u", r.width);
   /* Too tall for two rows a line, too short for one: the usual scaling */
   CHECK(!rsx_crt_tv_rect(720, 480, 256, 4.0f / 3, 4.0f / 3, &r), "256 lines taken");
   /* HD, nothing loaded, no shape */
   CHECK(!rsx_crt_tv_rect(1920, 1080, 224, 4.0f / 3, 16.0f / 9, &r), "1080p taken");
   CHECK(!rsx_crt_tv_rect(1280, 720, 224, 4.0f / 3, 16.0f / 9, &r), "720p taken");
   CHECK(!rsx_crt_tv_rect(720, 480, 0, 4.0f / 3, 4.0f / 3, &r), "0 lines taken");
   CHECK(!rsx_crt_tv_rect(720, 480, 224, 0.0f, 4.0f / 3, &r), "no aspect taken");

   printf(failures ? "%d failed\n" : "all passed\n", failures);
   return !!failures;
}
