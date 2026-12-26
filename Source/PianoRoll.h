#pragma once
#include "PluginProcessor.h"

class PianoRoll : public juce::Component, private juce::Timer
{
public:
    explicit PianoRoll(RitmosProcessor& p) : proc(p)
    {
        const char* names[] { "Melodía 1","Ritmo","Melodía 3","Melodía 4","Melodía 5",
                              "Arpegio","Bajo","Acordes","Percusión" };
        for (int i = 0; i < 9; ++i) if (i < 2 || i > 4) track.addItem(tx(names[i]), i + 1);
        track.setSelectedId(1);
        track.onChange = [this] { for (auto& n : proc.notes) n.sel = false; repaint(); };
        const char* grids[] { "1/4","1/8","1/16","1/32" };
        for (int i = 0; i < 4; ++i) grid.addItem(grids[i], i + 1);
        grid.setSelectedId(3);
        addAndMakeVisible(track); addAndMakeVisible(grid);

        add("Play/Stop", [this] { proc.playing = ! proc.playing.load(); });
        add("Sonido", [this] { proc.preview = ! proc.preview.load(); });
        add("Seleccionar", [this] { selecting = ! selecting; buttons[2]->setToggleState(selecting, juce::dontSendNotification); });
        add("Deshacer", [this] { undo(false); });
        add("Rehacer", [this] { undo(true); });
        add("Copiar", [this] { copy(); });
        add("Pegar", [this] { paste(); });
        add("Cuantizar", [this] { change([this](ritmos::Note& n) { n.start = ritmos::snap(n.start, step()); }); });
        add("Borrar", [this] { erase(); });
        add("Oct -", [this] { change([](ritmos::Note& n) { n.pitch -= 12; }); });
        add("Oct +", [this] { change([](ritmos::Note& n) { n.pitch += 12; }); });
        setWantsKeyboardFocus(true);
        startTimerHz(30);
    }

    // Abre una pista y centra la vista en sus notas.
    void showTrack(int t)
    {
        track.setSelectedId(t + 1, juce::dontSendNotification);
        int lo = 127, hi = 0;
        for (auto& n : proc.notes)
        {
            n.sel = false;
            if (n.track == t) { lo = juce::jmin(lo, n.pitch); hi = juce::jmax(hi, n.pitch); }
        }
        const int rows = (int) (rollH / rowH);
        if (hi >= lo) topPitch = juce::jlimit(rows - 1, 127, (lo + hi) / 2 + rows / 2);
        scrollX = 0;
        repaint();
    }

    void resized() override
    {
        track.setBounds(4, 4, 120, 26); grid.setBounds(128, 4, 68, 26);
        for (int i = 0; i < buttons.size(); ++i) buttons[i]->setBounds(202 + i * 87, 4, 84, 26);
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(juce::Colour(0xff111115));
        {
            juce::Graphics::ScopedSaveState save(g);
            g.reduceClipRegion(left, top, getWidth() - left, rollH);
            for (int p = topPitch; p >= 0 && yOf(p) < top + rollH; --p)
            {
                // Filas pintadas según tonalidad y escala (percusión: teclado normal).
                const int key = (int) *proc.params.getRawParameterValue("key");
                const auto& sc = ritmos::scales[(size_t) *proc.params.getRawParameterValue("scale")];
                const int interval = (p - key + 120) % 12;
                bool inside = false;
                for (int i = 0; i < sc.size; ++i) inside = inside || sc.steps[(size_t) i] == interval;
                if (current() == 8) inside = ! juce::MidiMessage::isMidiNoteBlack(p);
                g.setColour(juce::Colour(current() != 8 && interval == 0 ? 0xff4a1a20 : inside ? 0xff2c2c34 : 0xff111114));
                g.fillRect((float) left, yOf(p), (float) getWidth(), rowH - 1);
            }
        }
        for (int p = topPitch; p >= 0 && yOf(p) + rowH <= top + rollH; --p)
        {
            g.setColour(juce::Colours::silver);
            g.setFont(juce::Font(juce::FontOptions(juce::jmin(12.0f, rowH))));
            g.drawText(juce::MidiMessage::getMidiNoteName(p, true, true, 4), 2, (int) yOf(p), left - 4, (int) rowH, juce::Justification::centredRight);
        }
        g.reduceClipRegion(left, top, getWidth() - left, getHeight() - top);
        for (int i = 0; i * step() <= proc.total; ++i)
        {
            const double t = i * step();
            g.setColour(std::fmod(t, 4.0) == 0 ? juce::Colours::silver : juce::Colour(0xff3a3a42));
            g.drawVerticalLine((int) xOf(t), (float) top, (float) getHeight());
        }
        for (auto& n : proc.notes)
        {
            if (n.track != current()) continue;
            const auto colour = n.sel ? juce::Colours::white : juce::Colour(0xffff1f2d);
            g.setColour(colour);
            if (yOf(n.pitch) >= top && yOf(n.pitch) < top + rollH) g.fillRoundedRectangle(rect(n), 2);
            g.fillRect(xOf(n.start), (float) getHeight() - (float) n.vel * laneH / 127.0f, 4.0f, (float) n.vel * laneH / 127.0f);
        }
        g.setColour(juce::Colours::orange);
        g.drawVerticalLine((int) xOf(proc.playhead.load()), (float) top, (float) getHeight());
        g.drawHorizontalLine(top + rollH, 0.0f, (float) getWidth());
        if (mode == Box) { g.setColour(juce::Colours::white.withAlpha(0.2f)); g.fillRect(box); }
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        grabKeyboardFocus();
        mode = None;
        if (e.x < left || e.y < top) return;
        anchor = e.position;
        if (e.y > top + rollH) { proc.history.push(proc.notes); mode = Velocity; mouseDrag(e); return; }
        const int hit = hitTestNote(e.position);
        if (e.mods.isPopupMenu())
        {
            if (hit >= 0) edit([&] { proc.notes.erase(proc.notes.begin() + hit); });
            return;
        }
        if (hit < 0 && (selecting || e.mods.isShiftDown())) { mode = Box; box = {}; return; }
        proc.history.push(proc.notes);
        const juce::SpinLock::ScopedLockType sl(proc.lock);
        if (hit < 0 || (! proc.notes[(size_t) hit].sel && ! e.mods.isShiftDown()))
            for (auto& n : proc.notes) n.sel = false;
        if (hit >= 0)
        {
            proc.notes[(size_t) hit].sel = true;
            mode = e.position.x > rect(proc.notes[(size_t) hit]).getRight() - 7 ? Resize : Move;
        }
        else
        {
            ritmos::Note n { std::floor(timeAt(e.position.x) / step()) * step(), step(), pitchAt(e.position.y), 100, current(), true };
            ritmos::clampNote(n, proc.total);
            proc.notes.push_back(n);
            mode = Resize;
        }
        original = proc.notes;
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (mode == None) return;
        if (mode == Box)
        {
            box = juce::Rectangle<float>(anchor, e.position);
            for (auto& n : proc.notes) n.sel = n.track == current() && box.intersects(rect(n));
            return;
        }
        const juce::SpinLock::ScopedLockType sl(proc.lock);
        if (mode == Velocity)
        {
            const bool any = std::any_of(proc.notes.begin(), proc.notes.end(), [](const ritmos::Note& n) { return n.sel; });
            for (auto& n : proc.notes)
                if (n.track == current() && std::abs(e.position.x - xOf(n.start)) < 8 && (! any || n.sel))
                    n.vel = juce::jlimit(1, 127, (int) ((getHeight() - e.position.y) * 127 / laneH));
            return;
        }
        const double dt = ritmos::snap((e.position.x - anchor.x) / beatW, step());
        const int dp = pitchAt(e.position.y) - pitchAt(anchor.y);
        for (size_t i = 0; i < original.size() && i < proc.notes.size(); ++i)
        {
            if (! original[i].sel) continue;
            auto n = original[i];
            if (mode == Move) { n.start += dt; n.pitch += dp; }
            else n.len = juce::jmax(step(), n.len + dt);
            ritmos::clampNote(n, proc.total);
            proc.notes[i] = n;
        }
    }

    void mouseUp(const juce::MouseEvent&) override { mode = None; }

    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        const int dir = w.deltaY > 0 ? 1 : -1;
        if (e.mods.isCommandDown()) beatW = juce::jlimit(40.0f, 320.0f, beatW * (dir > 0 ? 1.2f : 0.83f));
        else if (e.mods.isAltDown()) rowH = juce::jlimit(8.0f, 28.0f, rowH + (float) dir);
        else if (e.mods.isShiftDown()) scrollX = juce::jlimit(0.0, proc.total - 4, scrollX - dir);
        else topPitch = juce::jlimit(24, 127, topPitch + dir * 2);
    }

    bool keyPressed(const juce::KeyPress& k) override
    {
        const int c = k.getKeyCode();
        const bool ctrl = k.getModifiers().isCommandDown();
        if (c == juce::KeyPress::deleteKey || c == juce::KeyPress::backspaceKey) erase();
        else if (ctrl && c == 'Z') undo(false);
        else if (ctrl && c == 'Y') undo(true);
        else if (ctrl && c == 'C') copy();
        else if (ctrl && c == 'V') paste();
        else if (ctrl && c == 'A') for (auto& n : proc.notes) n.sel = n.track == current();
        else return false;
        return true;
    }

private:
    enum Mode { None, Move, Resize, Box, Velocity };
    static constexpr int left = 44, top = 34, laneH = 70;
    void timerCallback() override { repaint(); }
    void add(const char* name, std::function<void()> f)
    {
        auto* b = buttons.add(new juce::TextButton(name));
        b->onClick = std::move(f);
        addAndMakeVisible(b);
    }
    int current() const { return track.getSelectedId() - 1; }
    double step() const { return 1.0 / (1 << (grid.getSelectedId() - 1)); }
    float xOf(double t) const { return (float) left + (float) (t - scrollX) * beatW; }
    float yOf(int p) const { return (float) top + (float) (topPitch - p) * rowH; }
    double timeAt(float x) const { return scrollX + (x - left) / beatW; }
    int pitchAt(float y) const { return topPitch - (int) std::floor((y - top) / rowH); }
    juce::Rectangle<float> rect(const ritmos::Note& n) const
    { return { xOf(n.start), yOf(n.pitch), (float) n.len * beatW - 1, rowH - 1 }; }
    int hitTestNote(juce::Point<float> p) const
    {
        for (int i = (int) proc.notes.size() - 1; i >= 0; --i)
            if (proc.notes[(size_t) i].track == current() && rect(proc.notes[(size_t) i]).contains(p)) return i;
        return -1;
    }
    template <class F> void edit(F f)
    {
        proc.history.push(proc.notes);
        const juce::SpinLock::ScopedLockType sl(proc.lock);
        f();
    }
    // Aplica a la selección o, si no hay, a toda la pista.
    template <class F> void change(F f)
    {
        edit([&] {
            bool any = false;
            for (auto& n : proc.notes) any = any || (n.sel && n.track == current());
            for (auto& n : proc.notes)
                if (n.track == current() && (n.sel || ! any)) { f(n); ritmos::clampNote(n, proc.total); }
        });
    }
    void erase()
    {
        edit([this] {
            auto& v = proc.notes;
            v.erase(std::remove_if(v.begin(), v.end(), [this](const ritmos::Note& n) { return n.sel && n.track == current(); }), v.end());
        });
    }
    void undo(bool redo)
    {
        const juce::SpinLock::ScopedLockType sl(proc.lock);
        auto& h = proc.history;
        ritmos::History::step(redo ? h.redo : h.undo, redo ? h.undo : h.redo, proc.notes);
    }
    void copy()
    {
        clip.clear();
        for (auto& n : proc.notes) if (n.sel && n.track == current()) clip.push_back(n);
    }
    // Pega desde el inicio del primer compás visible, en la pista actual.
    void paste()
    {
        if (clip.empty()) return;
        edit([this] {
            double first = proc.total;
            for (auto& n : clip) first = std::min(first, n.start);
            for (auto& n : proc.notes) n.sel = false;
            for (auto n : clip)
            {
                n.start += std::ceil(scrollX / 4.0) * 4.0 - first;
                n.track = current(); n.sel = true;
                ritmos::clampNote(n, proc.total);
                proc.notes.push_back(n);
            }
        });
    }

    RitmosProcessor& proc;
    juce::ComboBox track, grid;
    juce::OwnedArray<juce::TextButton> buttons;
    ritmos::Notes original, clip;
    Mode mode = None;
    juce::Point<float> anchor;
    juce::Rectangle<float> box;
    bool selecting = false;
    float beatW = 69.0f, rowH = 15.0f;
    double scrollX = 0;
    int topPitch = 79;
    const int rollH = 308;
};
