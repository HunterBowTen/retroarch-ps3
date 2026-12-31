// SPDX-License-Identifier: GPL-2.0-only
#include "../../src/gamecube-player/audio_queue.h"
#include <cassert>
#include <cmath>

int main()
{
    AudioQueue q;
    float ring[16 * 512] = {};
    int16_t samples[2 * 1600];
    for (int i = 0; i < 1600; ++i)
    {
        samples[2*i] = 16384;
        samples[2*i+1] = -16384;
    }
    uint64_t read = 0;
    q.push(samples, 800, &read, ring);
    assert(q.written == 6 && ring[3*512+4] == .5f && ring[3*512+5] == -.5f);
    for (unsigned i = 1; i < 3600; ++i)
    {
        read = (i * 800 / 256) % 16;
        float before = ring[read * 512];
        q.push(samples, 800, &read, ring);
        assert(ring[read * 512] == before);
    }
    assert(q.underruns == 0 && q.dropped == 0);
    read = q.written;
    int prior = q.spacing;
    q.push(samples, 1600, &read, ring);
    assert(q.underruns == 1 && q.spacing < prior);
    for (int i = 0; i < 8; ++i)
        q.push(samples, 800, &read, ring);
    assert(q.dropped && q.spacing > prior);
    for (float v : ring) assert(std::isfinite(v) && std::abs(v) <= .5f);
}
