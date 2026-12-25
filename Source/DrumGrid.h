#pragma once
#include "PluginProcessor.h"

// El patrón visible (16 o 32 pasos) se repite hasta llenar los 4 compases.
class DrumGrid : public juce::Component, private juce::Timer
{
public:
    explicit DrumGrid(RitmosProcessor& p) : proc(p)
    {
        add("Generar ritmo", [this] { proc.generate(ritmos::drumTrack); });
        add("16 / 32", [this] { proc.cfg[61] = 1 - proc.cfg[61].load(); });
        add("Aleatorizar fila", [this] { randomRow(); });
        add("Copiar fila", [this] { copyRow(); });
        add("Pegar fila", [this] { pasteRow(); });
        add("Bloquear", [this] { proc.cfg[60] = 1 - proc.cfg[60].load(); });
        add("Mute", [this] { proc.cfg[62] = 1 - proc.cfg[62].load(); });
        add("Deshacer", [this] {
            const juce::SpinLock::ScopedLockType sl(proc.lock);
            ritmos::History::step(proc.history.undo, proc.history.redo, proc.notes);
        });
        add("Play/Stop", [this] { proc.playing = ! proc.playing.load(); });
        startTimerHz(20);
    }

    void resized() override
    {
        for (int i = 0; i < buttons.size(); ++i) buttons[i]->setBounds(4 + i * 128, 4, 124, 26);
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(juce::Colour(0xff111115));
        const int steps = count();
        const float w = cellW();
        for (int d = 0; d < ritmos::drumCount; ++d)
        {
            const int y = top + d * rowH;
            g.setColour(d == row ? juce::Colours::white : juce::Colour(0xffd4d7dc));
            g.drawText(tx(ritmos::drumNames[d]), 6, y, left - 10, rowH, juce::Justification::centredLeft);
            for (int i = 0; i < steps; ++i)
            {
                juce::Rectangle<float> cell((float) left + (float) i * w + 1, (float) y + 1, w - 2, (float) rowH - 2);
                g.setColour(juce::Colour((i / 4) % 2 ? 0xff1c1c22 : 0xff2a2a32));
                g.fillRect(cell);
                const int n = find(d, i);
                if (n < 0) continue;
                const auto& note = proc.notes[(size_t) n];
                g.setColour(juce::Colour(0xffff1f2d).withAlpha(0.3f + 0.7f * (float) note.vel / 127.0f));
                g.fillRect(cell);
                g.setColour(juce::Colours::white);
                if (note.prob < 100) g.drawText(juce::String(note.prob), cell, juce::Justification::centred);
            }
        }
        const int now = (int) (proc.playhead.load() * 4.0) % steps;
        g.setColour(juce::Colours::orange);
        g.drawRect((float) left + (float) now * w, (float) top, w, (float) (rowH * ritmos::drumCount), 1.5f);
        g.setColour(juce::Colours::silver);
        g.drawText(tx("Clic: poner/quitar · Arrastrar arriba/abajo: velocity · Shift+clic: probabilidad"),
                   left, getHeight() - 16, 700, 16, juce::Justification::centredLeft);
        g.drawText(juce::String(steps) + " pasos" + (proc.cfg[60] != 0 ? " | BLOQUEADO" : "") + (proc.cfg[62] != 0 ? " | MUTE" : ""),
                   getWidth() - 260, getHeight() - 16, 254, 16, juce::Justification::centredRight);
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        step = -1;
        if (e.y < top || e.y >= top + rowH * ritmos::drumCount) return;
        row = (e.y - top) / rowH;
        if (e.x < left) return;
        step = juce::jmin(count() - 1, (int) ((float) (e.x - left) / cellW()));
        const int n = find(row, step);
        proc.history.push(proc.notes);
        created = n < 0;
        if (n < 0) setCell(row, step, 100, 100);
        else if (e.mods.isShiftDown())
        {
            const auto note = proc.notes[(size_t) n];
            setCell(row, step, note.vel, note.prob <= 25 ? 100 : note.prob - 25);
        }
        startVel = n < 0 ? 100 : proc.notes[(size_t) n].vel;
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (step < 0 || std::abs(e.getDistanceFromDragStartY()) < 4) return;
        const int n = find(row, step);
        if (n >= 0) setCell(row, step, juce::jlimit(1, 127, startVel - e.getDistanceFromDragStartY()), proc.notes[(size_t) n].prob);
    }

    void mouseUp(const juce::MouseEvent& e) override
    {
        if (step >= 0 && ! created && ! e.mods.isShiftDown() && std::abs(e.getDistanceFromDragStartY()) < 4)
            setCell(row, step, 0, 0);
        step = -1;
    }

private:
    static constexpr int left = 110, top = 34, rowH = 32;
    void timerCallback() override { if (isVisible()) repaint(); }
    void add(const char* name, std::function<void()> f)
    {
        auto* b = buttons.add(new juce::TextButton(name));
        b->onClick = std::move(f);
        addAndMakeVisible(b);
    }
    int count() const { return proc.cfg[61] != 0 ? 32 : 16; }
    float cellW() const { return (float) (getWidth() - left - 4) / (float) count(); }
    bool inCell(const ritmos::Note& n, int d, int i) const
    {
        return n.track == ritmos::drumTrack && n.pitch == ritmos::drumNotes[d] && (int) (n.start * 4.0 + 0.01) % count() == i;
    }
    int find(int d, int i) const
    {
        for (size_t k = 0; k < proc.notes.size(); ++k)
            if (inCell(proc.notes[k], d, i)) return (int) k;
        return -1;
    }
    // vel 0 borra la casilla en todas las repeticiones.
    void setCell(int d, int i, int vel, int prob)
    {
        const juce::SpinLock::ScopedLockType sl(proc.lock);
        auto& v = proc.notes;
        v.erase(std::remove_if(v.begin(), v.end(), [&](const ritmos::Note& n) { return inCell(n, d, i); }), v.end());
        if (vel > 0)
            for (int s = i; s < 64; s += count())
                v.push_back({ s / 4.0, 0.25, ritmos::drumNotes[d], vel, ritmos::drumTrack, false, prob });
    }
    void randomRow()
    {
        proc.history.push(proc.notes);
        auto& r = juce::Random::getSystemRandom();
        for (int i = 0; i < count(); ++i)
            setCell(row, i, r.nextFloat() < (i % 4 == 0 ? 0.5f : 0.2f) ? 75 + r.nextInt(45) : 0, 100);
    }
    void copyRow()
    {
        clip.clear();
        for (int i = 0; i < count(); ++i)
        {
            const int n = find(row, i);
            clip.push_back(n < 0 ? std::pair<int, int>{0, 0} : std::pair<int, int>{proc.notes[(size_t) n].vel, proc.notes[(size_t) n].prob});
        }
    }
    void pasteRow()
    {
        if (clip.empty()) return;
        proc.history.push(proc.notes);
        for (int i = 0; i < count(); ++i)
            setCell(row, i, clip[(size_t) i % clip.size()].first, clip[(size_t) i % clip.size()].second);
    }

    RitmosProcessor& proc;
    juce::OwnedArray<juce::TextButton> buttons;
    std::vector<std::pair<int, int>> clip;
    int row = 0, step = -1, startVel = 100;
    bool created = false;
};
