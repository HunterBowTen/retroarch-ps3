// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <stdint.h>
#include <stddef.h>

// Stereo, 48 kHz. Keep a small cushion ahead of the hardware read cursor.
// Vary the sample spacing slowly when emulation misses a field, with a
// bounded pitch change. Never write into a block the PS3 is consuming.
struct AudioQueue
{
    enum { blocks = 16, frames = 256, unit = 65536 };
    unsigned written = 0, used = 0, phase = 0;
    int spacing = unit;
    float previous[2] = {}, block[frames * 2];
    unsigned underruns = 0, dropped = 0;
    bool started = false;

    void push(const int16_t *data, size_t count, volatile const uint64_t *cursor, float *ring)
    {
        unsigned lead = (written - unsigned(*cursor)) & (blocks - 1);
        if (!started || lead < 2 || lead > 12)
        {
            if (started) ++underruns;
            written = (unsigned(*cursor) + 3) & (blocks - 1);
            lead = 3;
            started = true;
        }
        // Typical batches contain three blocks. Aim for five still queued
        // on entry, leaving room for the occasional double field.
        int error = int(lead) - 5;
        int target = unit + (error < 0 ? error * 1536 : error * 384);
        spacing += (target - spacing) / 8;
        for (size_t i = 0; i < count; ++i)
        {
            float l = data[i * 2] / 32768.0f, r = data[i * 2 + 1] / 32768.0f;
            while (phase < unit)
            {
                float t = phase / float(unit);
                block[used++] = previous[0] + (l - previous[0]) * t;
                block[used++] = previous[1] + (r - previous[1]) * t;
                phase += spacing;
                if (used == frames * 2)
                {
                    lead = (written - unsigned(*cursor)) & (blocks - 1);
                    if (lead >= 2 && lead < 12)
                    {
                        for (unsigned j = 0; j < used; ++j)
                            ring[written * frames * 2 + j] = block[j];
                        written = (written + 1) & (blocks - 1);
                    }
                    else
                        ++dropped;
                    used = 0;
                }
            }
            phase -= unit;
            previous[0] = l;
            previous[1] = r;
        }
    }
};
