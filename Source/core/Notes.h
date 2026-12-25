// Notas, edición e historial (sin JUCE). Tiempos en negras.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
namespace ritmos {
struct Note { double start, len; int pitch, vel, track; bool sel = false; int prob = 100; };
using Notes = std::vector<Note>;
inline void clampNote(Note& n, double total)
{
    n.len = std::min(std::max(n.len, 0.0625), total);
    n.start = std::min(std::max(n.start, 0.0), total - n.len);
    n.pitch = std::min(std::max(n.pitch, 0), 127);
    n.vel = std::min(std::max(n.vel, 1), 127);
}
inline double snap(double t, double grid) { return std::round(t / grid) * grid; }
struct History {
    std::vector<Notes> undo, redo;
    void push(const Notes& n) { undo.push_back(n); redo.clear(); if (undo.size() > 100) undo.erase(undo.begin()); }
    static void step(std::vector<Notes>& from, std::vector<Notes>& to, Notes& n)
    { if (from.empty()) return; to.push_back(n); n = from.back(); from.pop_back(); }
};
}
