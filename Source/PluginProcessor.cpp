#include "PluginProcessor.h"
#include "PluginEditor.h"

RitmosProcessor::RitmosProcessor()
    : AudioProcessor(BusesProperties().withOutput("Salida", juce::AudioChannelSet::stereo(), true)),
      params(*this, nullptr, "RITMOS", layout()) { defaults(); }

void RitmosProcessor::defaults()
{
    const int roles[] {0,3,1,2,4};
    for (auto& v : cfg) v = 0;
    for (int t = 0; t < 8; ++t) { cfg[(size_t) t * 6] = t < 5 ? roles[t] : 0; cfg[(size_t) t * 6 + 1] = 2; cfg[(size_t) t * 6 + 2] = 2; }
    const int g[] {0,1,0,3,1,0,2,0,0,2,3,3};
    for (int i = 0; i < 12; ++i) cfg[(size_t) (48 + i)] = g[i];
    progressionText.clear();
}

void RitmosProcessor::generate(int t, bool saveUndo)
{
    auto at = [this](int i) { return cfg[(size_t) i].load(); };
    if (at(t == ritmos::drumTrack ? 60 : t * 6 + 3) != 0) return; // pista bloqueada
    ritmos::GenSet s;
    s.genre = (int) *params.getRawParameterValue("genre");
    s.root = (int) *params.getRawParameterValue("key");
    s.scale = (int) *params.getRawParameterValue("scale");
    s.role = at(t * 6); s.octave = at(t * 6 + 1) - 2;
    s.complexity = at(48); s.variation = at(49); s.inversion = at(50); s.chords = at(51) + 1;
    s.restrictScale = at(52) != 0; s.arpMode = at(53); s.arpRate = at(54); s.arpOct = at(55) + 1;
    s.swing = at(56); s.gate = at(57); s.prob = at(58); s.steps = (at(59) + 1) * 4;
    for (auto& d : juce::StringArray::fromTokens(progressionText, " ,-", ""))
        if (d.getIntValue() >= 1 && d.getIntValue() <= 7 && s.progression.size() < 16)
            s.progression.push_back(d.getIntValue() - 1);
    if (t == 1) s.variant = ++rhythmVariant; // cada pulsación cambia de ritmo
    s.mood = at(63);
    if (t == 7) cfg[64] = (at(64) + 1) % 8; // acordes nuevos: siguiente progresión
    s.prog = at(64);
    const unsigned seed = (unsigned) juce::Random::getSystemRandom().nextInt();
    const auto make = t < 5 ? ritmos::makeMelody : t == 5 ? ritmos::makeArp : t == 6 ? ritmos::makeBass : ritmos::makeChords;
    auto fresh = t == ritmos::drumTrack ? ritmos::makeDrums(s, seed)
               : t == 1 ? ritmos::makeRhythm(s, seed, t) : make(s, seed, t);
    const float gain[] {0.6f, 0.8f, 1.0f, 1.15f};
    for (auto& n : fresh) n.vel = juce::jlimit(1, 127, (int) ((float) n.vel * (t == ritmos::drumTrack ? 1.0f : gain[at(t * 6 + 2)])));
    if (t == ritmos::drumTrack) cfg[61] = (s.genre >= 5 && s.genre <= 7) ? 1 : 0; // clave = 32 pasos
    if (saveUndo) history.push(notes);
    const juce::SpinLock::ScopedLockType sl(lock);
    notes.erase(std::remove_if(notes.begin(), notes.end(), [t](const ritmos::Note& n) { return n.track == t; }), notes.end());
    notes.insert(notes.end(), fresh.begin(), fresh.end());
}

juce::AudioProcessorValueTreeState::ParameterLayout RitmosProcessor::layout()
{
    juce::StringArray g, s;
    for (auto& x : ritmos::genres) g.add(tx(x.name));
    for (auto& x : ritmos::scales) s.add(tx(x.name));
    const juce::StringArray keys {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};

    juce::AudioProcessorValueTreeState::ParameterLayout l;
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"genre",1}, tx("Género"), g, 0),
          std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"key",1}, "Tonalidad", keys, 0),
          std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"scale",1}, "Escala", s, 1),
          std::make_unique<juce::AudioParameterInt>(juce::ParameterID{"bpm",1}, "BPM", 60, 200, 140),
          std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"sync",1}, "Sync", true),
          std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"vol",1}, "Volumen de prueba", 0.0f, 1.0f, 0.8f));
    return l;
}

void RitmosProcessor::processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi)
{
    audio.clear();
    midi.clear();
    const int size = audio.getNumSamples();
    double bpm = 0.0, ppq = 0.0;
    bool hostPlaying = false;
    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
        {
            bpm = pos->getBpm().orFallback(0.0);
            ppq = pos->getPpqPosition().orFallback(0.0);
            hostPlaying = pos->getIsPlaying();
        }
    hostBpm = bpm;
    const bool sync = *params.getRawParameterValue("sync") > 0.5f;
    const bool follow = sync && hostPlaying;
    const double tempo = sync && bpm > 0 ? bpm : (double) *params.getRawParameterValue("bpm");
    const double perSample = tempo / 60.0 / rate, span = perSample * size;
    const bool run = follow || playing.load();

    auto off = [&](Active& a, int at)
    {
        midi.addEvent(juce::MidiMessage::noteOff(a.ch, a.pitch), at);
        for (auto& v : voices) if (v.ch == a.ch && v.pitch == a.pitch) v.held = false;
        a.ch = 0;
    };
    double start = follow ? ppq : internalPos;
    const bool jumped = expected >= 0 && std::abs(start - expected) > 0.01;
    for (auto& a : active)
        if (a.ch != 0)
        {
            if (! run || jumped) off(a, 0);
            else if (a.left < span) off(a, juce::jlimit(0, size - 1, (int) (a.left / perSample)));
            else a.left -= span;
        }

    if (run)
    {
        const juce::SpinLock::ScopedLockType sl(lock);
        const double from = std::fmod(std::max(start, 0.0), total);
        bool anySolo = false;
        for (int t = 0; t < 8; ++t) anySolo = anySolo || cfg[(size_t) t * 6 + 5] != 0;
        for (auto& n : notes)
        {
            const bool solo = n.track < 8 && cfg[(size_t) n.track * 6 + 5] != 0;
            if ((anySolo && ! solo) || (n.track < 8 && cfg[(size_t) n.track * 6 + 4] != 0)) continue;
            if (n.track == 8 && cfg[62] != 0) continue;
            double d = n.start - from;
            if (d < 0) d += total;
            if (d >= span) continue;
            if (n.prob < 100 && noise.nextInt(100) >= n.prob) continue;
            const int at = juce::jlimit(0, size - 1, (int) (d / perSample));
            const int ch = n.track == 8 ? 10 : n.track + 1;
            for (auto& a : active) if (a.ch == ch && a.pitch == n.pitch) off(a, at);
            for (auto& a : active)
                if (a.ch == 0)
                {
                    midi.addEvent(juce::MidiMessage::noteOn(ch, n.pitch, (juce::uint8) n.vel), at);
                    a = { ch, n.pitch, n.len - (span - d) };
                    if (a.left < 0) a.left = 0;
                    if (preview.load())
                        for (auto& v : voices)
                            if (v.amp < 0.001f) { v = { ch, n.pitch, 0, 0.15f * (float) n.vel / 127.0f, true }; break; }
                    break;
                }
        }
        playhead = from;
        expected = start + span;
        internalPos = std::fmod(expected, total);
    }
    else { internalPos = 0; expected = -1; playhead = 0; }

    // Sonido de prueba: seno para notas, ruido corto para percusión.
    for (auto& v : voices)
    {
        if (v.amp < 0.001f) continue;
        const bool drum = v.ch == 10;
        const double drumHz = v.pitch == 36 ? 55 : v.pitch == 63 ? 220 : v.pitch == 60 ? 392 : v.pitch == 56 ? 800
                            : v.pitch == 65 ? 300 : v.pitch == 75 ? 2500 : 0; // 0 = ruido
        const float step = (float) ((drum ? drumHz : juce::MidiMessage::getMidiNoteInHertz(juce::jmax(0, v.pitch))) / rate);
        const float decay = drum ? (v.pitch == 42 ? 0.996f : 0.9992f) : (v.held ? 0.99999f : 0.995f);
        for (int i = 0; i < size; ++i)
        {
            const float x = drum && drumHz == 0 ? noise.nextFloat() * 2.0f - 1.0f
                                       : std::sin(v.phase * juce::MathConstants<float>::twoPi);
            for (int c = 0; c < audio.getNumChannels(); ++c) audio.addSample(c, i, x * v.amp);
            v.phase += step; if (v.phase >= 1.0f) v.phase -= 1.0f;
            v.amp *= decay;
        }
    }
    audio.applyGain(*params.getRawParameterValue("vol"));
    level = juce::jmax(audio.getMagnitude(0, size), level.load() * 0.85f);
}

void RitmosProcessor::getStateInformation(juce::MemoryBlock& data)
{
    auto state = params.copyState();
    juce::String text;
    {
        const juce::SpinLock::ScopedLockType sl(lock);
        for (auto& n : notes)
            text << n.start << ' ' << n.len << ' ' << n.pitch << ' ' << n.vel << ' ' << n.track << ' ' << n.prob << ';';
    }
    state.setProperty("notes", text, nullptr);
    juce::String settings;
    for (auto& v : cfg) settings << v.load() << ' ';
    state.setProperty("cfg", settings, nullptr);
    state.setProperty("progression", progressionText, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary(*xml, data);
}

void RitmosProcessor::setStateInformation(const void* data, int size)
{
    auto xml = getXmlFromBinary(data, size);
    if (xml == nullptr || ! xml->hasTagName(params.state.getType())) return;
    auto state = juce::ValueTree::fromXml(*xml);
    ritmos::Notes loaded;
    for (auto& item : juce::StringArray::fromTokens(state["notes"].toString(), ";", ""))
    {
        auto f = juce::StringArray::fromTokens(item, " ", "");
        if (f.size() < 5) continue;
        const int id = f[4].getIntValue();
        if (id >= 2 && id <= 4) continue;
        ritmos::Note n { f[0].getDoubleValue(), f[1].getDoubleValue(), f[2].getIntValue(),
                         f[3].getIntValue(), juce::jlimit(0, 8, f[4].getIntValue()) };
        ritmos::clampNote(n, total);
        if (f.size() > 5) n.prob = juce::jlimit(1, 100, f[5].getIntValue());
        loaded.push_back(n);
    }
    params.replaceState(state);
    defaults();
    auto values = juce::StringArray::fromTokens(state["cfg"].toString(), " ", "");
    values.removeEmptyStrings();
    if (values.size() >= 60)
        for (int i = 0; i < juce::jmin(65, values.size()); ++i) cfg[(size_t) i] = juce::jlimit(0, 8, values[i].getIntValue());
    progressionText = state["progression"].toString();
    for (int i = 2 * 6; i < 5 * 6; ++i) if (i % 6 >= 3) cfg[(size_t) i] = 0;
    const juce::SpinLock::ScopedLockType sl(lock);
    notes = loaded;
    history = {};
}

void RitmosProcessor::remember()
{
    juce::MemoryBlock data;
    getStateInformation(data);
    const int g = (int) *params.getRawParameterValue("genre");
    ideas.push_back({ "Idea " + juce::String(++ideaCount) + " - " + tx(ritmos::genres[(size_t) g].name), data });
    if (ideas.size() > 30) ideas.erase(ideas.begin());
}

bool RitmosProcessor::load(const juce::MemoryBlock& data)
{
    auto xml = getXmlFromBinary(data.getData(), (int) data.getSize());
    if (xml == nullptr || ! xml->hasTagName(params.state.getType())) return false;
    const auto before = notes;
    const auto old = history;
    setStateInformation(data.getData(), (int) data.getSize());
    history = old;
    history.push(before);
    return true;
}

void RitmosProcessor::applyPreset(int g)
{
    auto set = [this](const char* id, int value)
    {
        auto* p = params.getParameter(id);
        p->setValueNotifyingHost(p->convertTo0to1((float) value));
    };
    const auto& preset = ritmos::genres[(size_t) g];
    set("genre", g); set("bpm", preset.bpm); set("scale", cfg[63] == 1 ? 0 : cfg[63] == 2 ? 1 : cfg[63] == 3 ? 6 : preset.scale);
    cfg[48] = g == 7 ? 2 : 0; // séptimas en la salsa romántica
    progressionText.clear();
    history.push(notes); // un solo paso de deshacer
    for (int t : { 7, 0, 1, 5, 6, 8 }) generate(t, false); // primero los acordes
    remember();
}

juce::AudioProcessorEditor* RitmosProcessor::createEditor() { return new RitmosEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RitmosProcessor(); }
