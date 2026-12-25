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
