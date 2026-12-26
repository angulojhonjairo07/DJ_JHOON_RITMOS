// Diálogo entre pistas: 8 ventanas de medio compás; cada parte tiene su momento.
#pragma once
#include "Rhythm.h"
namespace ritmos {
inline void arrange(Notes& v, int genre, int idea, int track)
{
    const char* melody[3] {"..xx..xx", "...x..xx", ".x.x.x.x"};
    const char* trap[3]   {"xx...xx.", "..xx..x.", "x..x..xx"};
    const char* arp[3]    {"....xx..", "xx......", "....x.x."};
    const char* m = (genre == 0 ? trap : melody)[idea % 3];
    if (track != 0 && track != 1 && track != 5) return;
    Notes out;
    for (auto n : v)
    {
        const int w = (int) (n.start / 2.0) % 8;
        if (track == 1) // el ritmo lleva la base y deja aire cuando responde la melodía
        {
            if (m[w] == 'x')
            {
                if (std::fmod(n.start, 1.0) > 0.1) continue;
                n.vel = std::max(1, n.vel * 6 / 10);
            }
        }
        else
        {
            const char* own = track == 0 ? m : arp[idea % 3];
            if (own[w] != 'x') continue;
            int last = w;
            while (last < 7 && own[last + 1] == 'x') ++last;
            n.len = std::min(n.len, (last + 1) * 2.0 - n.start);
        }
        out.push_back(n);
    }
    if (! out.empty()) v = out;
}
}
