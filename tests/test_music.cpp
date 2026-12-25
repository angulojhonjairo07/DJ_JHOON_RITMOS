#include "../Source/core/Music.h"
#include <cstdio>
#include <cstdlib>
#define CHECK(c) if(!(c)){std::printf("FALLO: %s\n",#c);return EXIT_FAILURE;}
int main()
{
    using namespace ritmos;
    CHECK(noteInScale(0, scales[0], 0, 4) == 60);
    CHECK(noteInScale(0, scales[1], 2, 4) == 63);
    CHECK(noteInScale(0, scales[0], 7, 4) == 72);
    CHECK(noteInScale(0, scales[0], -1, 4) == 59);
    CHECK(noteInScale(9, scales[4], 5, 3) == 69);
    CHECK(genres.size() == 9);
    std::puts("OK: motor musical");
}

#include "../Source/core/Notes.h"
#include <cassert>
static const bool notesTested = [] {
    using namespace ritmos;
    Note n {17.0, 1.0, 200, 0, 0};
    clampNote(n, 16.0);
    if (n.start != 15.0 || n.pitch != 127 || n.vel != 1) std::abort();
    if (snap(1.13, 0.25) != 1.25) std::abort();
    History h; Notes v; h.push(v); v.push_back(n);
    History::step(h.undo, h.redo, v); if (!v.empty()) std::abort();
    History::step(h.redo, h.undo, v); if (v.size() != 1) std::abort();
    return true;
}();
