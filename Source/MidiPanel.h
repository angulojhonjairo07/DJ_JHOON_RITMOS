#pragma once
#include "PluginProcessor.h"

namespace midiio {
constexpr int ppq = 960;
constexpr int tracks[7] {0,1,5,6,7,2,8};
inline const char* names[7] {"Melodia 1","Ritmo","Arpegio","Bajo","Acordes","Pad","Percusion"};

// only < 0: todas las pistas.
inline juce::File write(RitmosProcessor& p, int only, const juce::File& file)
{
    juce::MidiFile midi;
    midi.setTicksPerQuarterNote(ppq);
    const double host = p.hostBpm.load();
    const double bpm = *p.params.getRawParameterValue("sync") > 0.5f && host > 0
                           ? host : (double) *p.params.getRawParameterValue("bpm");
    juce::MidiMessageSequence tempo;
    tempo.addEvent(juce::MidiMessage::tempoMetaEvent(juce::roundToInt(60000000.0 / bpm)));
    tempo.addEvent(juce::MidiMessage::timeSignatureMetaEvent(4, 4));
    midi.addTrack(tempo);
    for (int i = 0; i < 7; ++i)
    {
        const int t = tracks[i], ch = t == 8 ? 10 : t + 1;
        if (only >= 0 && only != t) continue;
        juce::MidiMessageSequence seq;
        seq.addEvent(juce::MidiMessage::textMetaEvent(3, names[i]));
        for (auto& n : p.notes)
        {
            if (n.track != t) continue;
            seq.addEvent(juce::MidiMessage::noteOn(ch, n.pitch, (juce::uint8) n.vel), n.start * ppq);
            seq.addEvent(juce::MidiMessage::noteOff(ch, n.pitch), (n.start + n.len) * ppq - 1);
        }
        seq.addEvent(juce::MidiMessage::endOfTrack(), p.total * ppq);
        seq.updateMatchedPairs();
        midi.addTrack(seq);
    }
    file.getParentDirectory().createDirectory();
    file.deleteFile();
    juce::FileOutputStream out(file);
    if (! out.openedOk() || ! midi.writeTo(out)) return {};
    out.flush();
    return file;
}

// Un archivo de una sola pista entra en "target"; uno multipista se reparte.
inline juce::String read(RitmosProcessor& p, const juce::File& file, int target)
{
    juce::FileInputStream in(file);
    juce::MidiFile midi;
    if (! in.openedOk() || ! midi.readFrom(in) || midi.getTimeFormat() <= 0) return "No se pudo leer el archivo";
    const double unit = midi.getTimeFormat();
    std::vector<juce::MidiMessageSequence> parts;
    double bpm = 0;
    for (int i = 0; i < midi.getNumTracks(); ++i)
    {
        juce::MidiMessageSequence seq(*midi.getTrack(i));
        seq.updateMatchedPairs();
        bool hasNotes = false;
        for (auto* e : seq)
        {
            if (e->message.isTempoMetaEvent() && bpm == 0) bpm = 60.0 / e->message.getTempoSecondsPerQuarterNote();
            hasNotes = hasNotes || e->message.isNoteOn();
        }
        if (hasNotes) parts.push_back(seq);
    }
    if (parts.empty()) return "El archivo no tiene notas";

    ritmos::Notes fresh;
    bool used[9] {};
    int skipped = 0, next = 0;
    for (auto& seq : parts)
    {
        int dest = -1, channel = 0;
        juce::String title;
        for (auto* e : seq)
        {
            if (e->message.isTextMetaEvent() && e->message.getMetaEventType() == 3) title = e->message.getTextFromTextMetaEvent();
            if (e->message.isNoteOn() && channel == 0) channel = e->message.getChannel();
        }
        for (int i = 0; i < 7; ++i) if (title == names[i]) dest = tracks[i];
        if (parts.size() == 1) dest = target;
        else if (dest < 0) dest = channel == 10 ? 8 : tracks[next++ % 6];
        used[dest] = true;
        for (auto* e : seq)
        {
            if (! e->message.isNoteOn()) continue;
            const double start = e->message.getTimeStamp() / unit;
            if (start >= p.total) { ++skipped; continue; }
            const double end = e->noteOffObject != nullptr ? e->noteOffObject->message.getTimeStamp() / unit : start + 0.25;
            ritmos::Note n { start, end - start, e->message.getNoteNumber(), e->message.getVelocity(), dest };
            ritmos::clampNote(n, p.total);
            fresh.push_back(n);
        }
    }
    p.history.push(p.notes);
    {
        const juce::SpinLock::ScopedLockType sl(p.lock);
        auto& v = p.notes;
        v.erase(std::remove_if(v.begin(), v.end(), [&](const ritmos::Note& n) { return used[n.track]; }), v.end());
        v.insert(v.end(), fresh.begin(), fresh.end());
    }
    if (bpm > 0)
    {
        auto* param = p.params.getParameter("bpm");
        param->setValueNotifyingHost(param->convertTo0to1((float) juce::jlimit(60.0, 200.0, bpm)));
    }
    juce::String result = "Importadas " + juce::String((int) fresh.size()) + " notas";
    if (skipped > 0) result << " (" << skipped << " fuera de los 4 compases)";
    return result;
}
}

class DragHandle : public juce::TextButton
{
public:
    DragHandle(RitmosProcessor& p, int trackId, juce::String fileName)
        : juce::TextButton("Arrastrar a FL Studio"), proc(p), track(trackId), name(fileName) {}
    bool wasDragged() const { return dragging; }
    void mouseDown(const juce::MouseEvent& e) override { dragging = false; juce::TextButton::mouseDown(e); }
    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (dragging || e.getDistanceFromDragStart() < 6) return;
        dragging = true;
        const auto file = midiio::write(proc, track, juce::File::getSpecialLocation(juce::File::tempDirectory)
                                                         .getChildFile("DJ JHOON RITMOS").getChildFile(name + ".mid"));
        if (file.existsAsFile())
            juce::DragAndDropContainer::performExternalDragDropOfFiles({ file.getFullPathName() }, false, this);
    }
private:
    RitmosProcessor& proc;
    int track;
    juce::String name;
    bool dragging = false;
};

class MidiPanel : public juce::Component
{
public:
    explicit MidiPanel(RitmosProcessor& p) : proc(p)
    {
        for (int row = 0; row < 8; ++row)
        {
            const int track = row < 7 ? midiio::tracks[row] : -1;
            const juce::String name = row < 7 ? midiio::names[row] : "Todas las pistas";
            auto* label = labels.add(new juce::Label({}, name));
            auto* save = buttons.add(new juce::TextButton("Exportar .mid"));
            auto* drag = handles.add(new DragHandle(proc, track, name));
            label->setBounds(20, 6 + row * 38, 200, 32);
            save->setBounds(230, 6 + row * 38, 200, 32);
            drag->setBounds(440, 6 + row * 38, 240, 32);
            save->onClick = [this, track, name] { exportTo(track, name); };
            addAndMakeVisible(label); addAndMakeVisible(save); addAndMakeVisible(drag);
        }
        for (int i = 0; i < 7; ++i) target.addItem(midiio::names[i], i + 1);
        target.setSelectedId(1);
        target.setBounds(230, 320, 200, 32);
        load.setBounds(440, 320, 240, 32);
        status.setBounds(20, 364, 1100, 32);
        load.onClick = [this] { importFile(); };
        addAndMakeVisible(target); addAndMakeVisible(load); addAndMakeVisible(status);
    }
    void paint(juce::Graphics& g) override
    {
        g.fillAll(juce::Colour(0xff151519));
        g.setColour(juce::Colours::silver);
        g.drawText("Destino al importar:", 20, 320, 200, 32, juce::Justification::centredLeft);
    }

private:
    void exportTo(int track, const juce::String& name)
    {
        chooser = std::make_unique<juce::FileChooser>("Exportar MIDI",
            juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile(name + ".mid"), "*.mid");
        chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                 | juce::FileBrowserComponent::warnAboutOverwriting,
            [this, track](const juce::FileChooser& fc)
            {
                const auto f = fc.getResult();
                if (f == juce::File()) return;
                const auto saved = midiio::write(proc, track, f.withFileExtension("mid"));
                status.setText(saved.existsAsFile() ? "Guardado: " + saved.getFullPathName()
                                                    : juce::String("No se pudo guardar"), juce::dontSendNotification);
            });
    }
    void importFile()
    {
        chooser = std::make_unique<juce::FileChooser>("Importar MIDI", juce::File(), "*.mid;*.midi");
        chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [this](const juce::FileChooser& fc)
            {
                const auto f = fc.getResult();
                if (f == juce::File()) return;
                status.setText(midiio::read(proc, f, midiio::tracks[target.getSelectedId() - 1]), juce::dontSendNotification);
            });
    }
    RitmosProcessor& proc;
    juce::OwnedArray<juce::Label> labels;
    juce::OwnedArray<juce::TextButton> buttons;
    juce::OwnedArray<DragHandle> handles;
    juce::ComboBox target;
    juce::TextButton load { "Importar .mid" };
    juce::Label status;
    std::unique_ptr<juce::FileChooser> chooser;
};
