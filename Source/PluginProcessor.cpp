#include "PluginProcessor.h"
#include "PluginEditor.h"

RitmosProcessor::RitmosProcessor()
    : AudioProcessor(BusesProperties().withOutput("Salida", juce::AudioChannelSet::stereo(), true)),
      params(*this, nullptr, "RITMOS", layout()) { defaults(); }

void RitmosProcessor::defaults()
{
    const int roles[] {0,3,1,2,4};
    for (auto& v : cfg) v = 0;
    for (auto& r : roots) r = 60;
    for (int t = 0; t < 8; ++t) { cfg[(size_t) t * 6] = t < 5 ? roles[t] : 0; cfg[(size_t) t * 6 + 1] = 2; cfg[(size_t) t * 6 + 2] = 2; }
    const int g[] {0,1,0,3,1,0,2,0,0,2,3,3};
    for (int i = 0; i < 12; ++i) cfg[(size_t) (48 + i)] = g[i];
    progressionText.clear();
    applySounds((int) *params.getRawParameterValue("genre"));
}

bool RitmosProcessor::loadSample(int slot, const juce::File& file)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
    if (reader == nullptr || reader->lengthInSamples <= 1 || reader->sampleRate <= 0) return false;
    auto s = std::make_unique<Sample>();
    const int length = (int) juce::jmin(reader->lengthInSamples, (juce::int64) (reader->sampleRate * 20));
    s->data.setSize(2, length);
    reader->read(&s->data, 0, length, 0, true, true);
    s->rate = reader->sampleRate;
    s->path = file.getFullPathName();
    {
        const juce::SpinLock::ScopedLockType sl(lock);
        std::swap(samples[(size_t) slot], s);
        for (auto& v : voices) if (v.slot == slot) v.amp = 0;
    }
    return true;
}

void RitmosProcessor::clearSample(int slot)
{
    std::unique_ptr<Sample> old;
    const juce::SpinLock::ScopedLockType sl(lock);
    std::swap(samples[(size_t) slot], old);
    for (auto& v : voices) if (v.slot == slot) v.amp = 0;
}

void RitmosProcessor::applySounds(int g)
{
    using namespace ritmos;
    const int tracks[] {0, 1, 5, 7, 2};
    const int sounds[14][5] {
        {Bell, Pluck, Pluck, Strings, Pad}, {Piano, Piano, Bell, Strings, Pad}, {Marimba, Guitar, Pluck, Piano, Pad},
        {Pluck, Piano, Pluck, Strings, Pad}, {Lead, Guitar, Pluck, Piano, Strings}, {Piano, Piano, Marimba, Brass, Strings},
        {Brass, Piano, Marimba, Brass, Strings}, {Piano, Piano, Bell, Strings, Strings}, {Lead, Piano, Pluck, Strings, Pad},
        {Pluck, Piano, Pluck, Piano, Pad}, {Bell, Piano, Guitar, Piano, Pad}, {Lead, Lead, Pluck, Strings, Pad},
        {Pluck, Piano, Pluck, Piano, Strings}, {Lead, Pluck, Pluck, Strings, Pad}};
    for (int i = 0; i < 5; ++i) cfg[(size_t) tracks[i] * 6] = sounds[g][i];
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
    s.variant = ++rhythmVariant; // cada pulsación cambia de ritmo
    s.mood = at(63);
    if (t == 7) cfg[64] = (at(64) + 1) % 16; // acordes nuevos: siguiente progresión
    s.prog = at(64);
    const unsigned seed = (unsigned) juce::Random::getSystemRandom().nextInt();
    const auto make = t < 5 ? ritmos::makeMelody : t == 5 ? ritmos::makeArp : t == 6 ? ritmos::makeBass : ritmos::makeChords;
    auto fresh = t == ritmos::drumTrack ? ritmos::makeDrums(s, seed)
               : t == 1 ? ritmos::makeRhythm(s, seed, t)
               : t == 2 ? ritmos::makePad(s, seed, t) : make(s, seed, t);
    const float gain[] {0.6f, 0.8f, 1.0f, 1.15f};
    if (at(65) == 0) ritmos::arrange(fresh, s, t);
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
                    if (preview.load()) startVoice(n.track, ch, n.pitch, n.vel);
                    break;
                }
        }
        playhead = from;
        expected = start + span;
        internalPos = std::fmod(expected, total);
    }
    else { internalPos = 0; expected = -1; playhead = 0; }

    // Teclado en pantalla: suena con el instrumento (o sample) de la Melodía 1.
    juce::MidiBuffer keys;
    keyboard.processNextMidiBuffer(keys, 0, size, true);
    for (const auto meta : keys)
    {
        const auto m = meta.getMessage();
        midi.addEvent(m, meta.samplePosition);
        if (m.isNoteOn()) { const juce::SpinLock::ScopedLockType sl(lock); startVoice(0, 1, m.getNoteNumber(), m.getVelocity()); }
        else if (m.isNoteOff())
            for (auto& v : voices) if (v.ch == 1 && v.pitch == m.getNoteNumber()) v.held = false;
    }

    // Sonido de prueba: seno para notas, ruido corto para percusión.
    const juce::SpinLock::ScopedLockType voiceLock(lock);
    for (auto& v : voices)
    {
        if (v.amp < 0.001f) continue;
        if (const auto* smp = samples[(size_t) v.slot].get())
        {
            const bool hit = v.ch == 10;
            const double speed = smp->rate / rate * (hit ? 1.0 : std::pow(2.0, (v.pitch - roots[(size_t) v.slot].load()) / 12.0));
            for (int i = 0; i < size; ++i)
            {
                const int k = (int) v.pos;
                if (k + 1 >= smp->data.getNumSamples()) { v.amp = 0; break; }
                const float f = (float) (v.pos - k);
                for (int c = 0; c < audio.getNumChannels(); ++c)
                {
                    const float* d = smp->data.getReadPointer(juce::jmin(c, 1));
                    audio.addSample(c, i, (d[k] + f * (d[k + 1] - d[k])) * v.amp * 3.5f);
                }
                v.pos += speed;
                if (! hit && ! v.held) v.amp *= 0.999f;
            }
            continue;
        }
        const bool drum = v.ch == 10;
        const double drumHz = v.pitch == 36 ? 55 : v.pitch == 63 ? 220 : v.pitch == 60 ? 392 : v.pitch == 56 ? 800
                            : v.pitch == 65 ? 300 : v.pitch == 75 ? 2500 : 0; // 0 = ruido
        const float step = (float) ((drum ? drumHz : juce::MidiMessage::getMidiNoteInHertz(juce::jmax(0, v.pitch))) / rate);
        const float decay = drum ? (v.pitch == 42 ? 0.996f : 0.9992f) : (v.held ? 0.99999f : 0.995f);
        // ataque (s) y caída mientras suena, según el instrumento
        const float attacks[] {0.01f, 0.35f, 0.002f, 0.002f, 0.003f, 0.003f, 0.002f, 0.2f, 0.04f};
        const float holds[] {0.99999f, 1.0f, 0.99993f, 0.9999f, 0.99995f, 0.9999f, 0.99985f, 1.0f, 0.99999f};
        const int tone = juce::jlimit(-1, 8, v.tone);
        const float rise = tone < 0 ? 1.0f : (float) (1.0 / (attacks[tone] * rate));
        const float fall = drum || ! v.held || tone < 0 ? decay : holds[tone];
        auto wave = [tone, &v](float p)
        {
            const float b = v.bright, p2 = v.phase2;
            auto h = [p](int n) { return std::sin(p * (float) n * juce::MathConstants<float>::twoPi); };
            const float saw = 2.0f * p - 1.0f;
            switch (tone)
            {
                case 0: return 0.3f * saw + 0.3f * (2.0f * p2 - 1.0f) + 0.4f * h(1);
                case 1: return 0.6f * h(1) + 0.3f * std::sin(p2 * juce::MathConstants<float>::twoPi) + 0.1f * h(2);
                case 2: return 0.65f * h(1) + b * (0.3f * h(3) + 0.25f * h(7));
                case 3: return saw * (0.15f + 0.5f * b);
                case 4: return 0.55f * h(1) + b * (0.4f * h(2) + 0.25f * h(3) + 0.15f * h(4) + 0.08f * h(6));
                case 5: return 0.6f * h(1) + b * (0.3f * h(2) + 0.3f * h(3) + 0.2f * h(5));
                case 6: return 0.75f * h(1) + b * 0.45f * h(4);
                case 7: return 0.3f * saw + 0.3f * (2.0f * p2 - 1.0f);
                case 8: return 0.5f * std::tanh((1.5f + 2.0f * b) * h(1)) + 0.15f * (2.0f * p2 - 1.0f);
                default: return h(1);
            }
        };
        for (int i = 0; i < size; ++i)
        {
            v.env = juce::jmin(1.0f, v.env + rise);
            const float x = drum && drumHz == 0 ? noise.nextFloat() * 2.0f - 1.0f
                                       : wave(v.phase);
            v.low += 0.45f * (x - v.low); // filtro suave
            for (int c = 0; c < audio.getNumChannels(); ++c) audio.addSample(c, i, (drum ? x : v.low) * v.amp * v.env);
            v.phase2 += step * 1.004f; if (v.phase2 >= 1.0f) v.phase2 -= 1.0f;
            v.bright *= 0.99993f;
            v.phase += step; if (v.phase >= 1.0f) v.phase -= 1.0f;
            v.amp *= fall;
        }
    }
    audio.applyGain(*params.getRawParameterValue("vol"));
    level = juce::jmax(audio.getMagnitude(0, size), level.load() * 0.85f);
}

void RitmosProcessor::startVoice(int track, int ch, int pitch, int vel)
{
    for (auto& v : voices)
    {
        if (v.amp >= 0.001f) continue;
        v = { ch, pitch, 0, 0.14f * (track == 2 ? 0.6f : 1.0f) * (float) vel / 127.0f, true,
              track == 6 || track == 8 ? -1 : cfg[(size_t) track * 6].load(), 0 };
        v.slot = track;
        if (track == 8)
            for (int d = 0; d < ritmos::drumCount; ++d)
                if (ritmos::drumNotes[d] == pitch) v.slot = 9 + d;
        return;
    }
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
    for (int i = 0; i < 20; ++i)
    {
        state.setProperty("sample" + juce::String(i), samples[(size_t) i] ? samples[(size_t) i]->path : juce::String(), nullptr);
        state.setProperty("root" + juce::String(i), roots[(size_t) i].load(), nullptr);
    }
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
        if (id >= 3 && id <= 4) continue;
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
        for (int i = 0; i < juce::jmin(66, values.size()); ++i) cfg[(size_t) i] = juce::jlimit(0, 15, values[i].getIntValue());
    progressionText = state["progression"].toString();
    for (int i = 0; i < 20; ++i)
    {
        const auto path = state["sample" + juce::String(i)].toString();
        roots[(size_t) i] = juce::jlimit(24, 96, (int) state.getProperty("root" + juce::String(i), 60));
        if (path.isEmpty() || ! juce::File(path).existsAsFile() || ! loadSample(i, juce::File(path))) clearSample(i);
    }
    for (int i = 3 * 6; i < 5 * 6; ++i) if (i % 6 >= 3) cfg[(size_t) i] = 0;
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
    applySounds(g);
    for (int t : { 7, 0, 1, 5, 6, 2 }) generate(t, false); // primero los acordes
    remember();
}

juce::AudioProcessorEditor* RitmosProcessor::createEditor() { return new RitmosEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RitmosProcessor(); }
