#include "GuitarEngine.h"

int SampleBank::noteFromName (const juce::String& fileName, int& velocity)
{
    velocity = 127;
    auto s = fileName.trim();
    const int v = s.lastIndexOfIgnoreCase ("_v");
    if (v > 0) { velocity = juce::jlimit (1, 127, s.substring (v + 2).getIntValue()); s = s.substring (0, v); }
    s = s.fromLastOccurrenceOf ("_", false, false).toUpperCase();
    if (s.isEmpty()) return -1;
    if (s.containsOnly ("0123456789")) { const int n = s.getIntValue(); return n <= 127 ? n : -1; }

    const int offsets[] = { 9, 11, 0, 2, 4, 5, 7 };   // A..G
    if (s[0] < 'A' || s[0] > 'G') return -1;
    int note = offsets[s[0] - 'A'], i = 1;
    if (s[i] == '#') { ++note; ++i; } else if (s[i] == 'B') { --note; ++i; }
    const auto oct = s.substring (i);
    if (oct.isEmpty() || ! oct.containsOnly ("-0123456789")) return -1;
    note += (oct.getIntValue() + 1) * 12;   // C4 = 60
    return juce::isPositiveAndBelow (note, 128) ? note : -1;
}

std::unique_ptr<SampleBank> SampleBank::load (const juce::File& folder, juce::String& error)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    auto bank = std::make_unique<SampleBank>();
    juce::int64 total = 0;

    for (auto& file : folder.findChildFiles (juce::File::findFiles, false, "*.wav;*.aif;*.aiff"))
    {
        int velocity = 127;
        const int root = noteFromName (file.getFileNameWithoutExtension(), velocity);
        std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
        if (root < 0 || reader == nullptr || reader->lengthInSamples < 4) continue;

        const int length = (int) juce::jmin (reader->lengthInSamples, (juce::int64) (reader->sampleRate * 30));
        total += length;
        if (total > 60'000'000) { error = "El banco es demasiado grande"; return nullptr; }

        Sample s { juce::AudioBuffer<float> (2, length), reader->sampleRate, root, velocity };
        reader->read (&s.data, 0, length, 0, true, true);
        bank->samples.push_back (std::move (s));
    }

    if (bank->samples.empty()) { error = "No hay archivos WAV con nombre de nota (ej. E2.wav)"; return nullptr; }
    return bank;
}

const SampleBank::Sample* SampleBank::find (int note, int velocity) const
{
    const Sample* best = nullptr;
    int bestScore = std::numeric_limits<int>::max();
    for (auto& s : samples)
    {
        const int score = std::abs (s.root - note) * 1000 + std::abs (s.velocity - velocity);
        if (score < bestScore) { bestScore = score; best = &s; }
    }
    return best;
}

//==============================================================================
void PluckedString::prepare (double sampleRate)
{
    sr = sampleRate;
    line.assign ((size_t) (sr / 20.0) + 8, 0.0f);
}

void PluckedString::retune (float hz)
{
    hz = juce::jlimit (25.0f, (float) sr * 0.2f, hz);
    const float w = juce::MathConstants<float>::twoPi * hz / (float) sr;
    const float a = lpCoef;
    const float lpDelay = std::atan2 (a * std::sin (w), 1.0f - a * std::cos (w)) / w;
    float total = (float) sr / hz - lpDelay;
    length = juce::jlimit (2, (int) line.size() - 2, (int) (total - 0.1f));
    const float frac = total - (float) length;
    apCoef = std::sin ((1.0f - frac) * w * 0.5f) / std::sin ((1.0f + frac) * w * 0.5f);
    const float magnitude = (1.0f - a) / std::sqrt (1.0f + a * a - 2.0f * a * std::cos (w));
    gain = juce::jmin (0.99995f, std::pow (10.0f, -3.0f / (hz * t60)) / magnitude);
}

void PluckedString::pluck (float hz, const SoundSettings& s, float velocity, juce::Random& random)
{
    lpCoef = juce::jlimit (0.02f, 0.75f, 0.55f * (1.0f - s.bright) + 0.35f * s.mute + 0.02f);
    t60 = juce::jmax (0.08f, s.decay * std::pow (220.0f / juce::jmax (40.0f, hz), 0.35f) * (1.0f - 0.93f * s.mute));
    retune (hz);
    apX = apY = lp = 0;
    std::fill (line.begin(), line.end(), 0.0f);
    write = length % (int) line.size();

    // Excitacion: ruido filtrado segun brillo y fuerza, con peine segun la posicion de la pua
    const float soft = juce::jlimit (0.0f, 0.93f, 0.9f - 0.9f * s.bright * (0.35f + 0.65f * velocity));
    float state = 0;
    for (int i = 0; i < length; ++i)
        line[(size_t) i] = state = (random.nextFloat() * 2.0f - 1.0f) * (1.0f - soft) + state * soft;

    const int offset = juce::jlimit (1, length - 1, (int) ((s.harmonic ? 0.5f : s.pick) * (float) length));
    float mean = 0, peak = 1.0e-6f;
    // copia temporal al final de la linea (que mide mas de dos periodos en notas normales)
    std::array<float, 8192> copy;
    const int n = juce::jmin (length, (int) copy.size());
    std::copy (line.begin(), line.begin() + n, copy.begin());
    for (int i = 0; i < n; ++i)
    {
        line[(size_t) i] = copy[(size_t) i] - copy[(size_t) ((i + n - offset) % n)];
        mean += line[(size_t) i];
    }
    mean /= (float) length;
    for (int i = 0; i < length; ++i) { line[(size_t) i] -= mean; peak = juce::jmax (peak, std::abs (line[(size_t) i])); }
    for (int i = 0; i < length; ++i) line[(size_t) i] /= peak;
    for (size_t i = (size_t) length; i < line.size(); ++i) line[i] = 0;
}

float PluckedString::next()
{
    const int size = (int) line.size();
    int read = write - length;
    if (read < 0) read += size;
    const float x = line[(size_t) read];
    const float ap = apCoef * x + apX - apCoef * apY;
    apX = x; apY = ap;
    lp = (1.0f - lpCoef) * ap + lpCoef * lp;
    line[(size_t) write] = lp * gain + 1.0e-20f;
    if (++write >= size) write = 0;
    return x;
}

//==============================================================================
void GuitarEngine::prepare (double sampleRate)
{
    sr = sampleRate;
    for (auto& v : voices) { v.main.prepare (sr); v.second.prepare (sr); }
    reset();
}

void GuitarEngine::reset()
{
    for (auto& v : voices) { v.active = false; v.sample = nullptr; }
    bend = 1; pedal = false;
}

void GuitarEngine::setBank (std::unique_ptr<SampleBank> newBank) { reset(); bank = std::move (newBank); }

int GuitarEngine::activeVoices() const
{
    int n = 0;
    for (auto& v : voices) n += v.active ? 1 : 0;
    return n;
}

void GuitarEngine::noteOn (int note, float velocity, const SoundSettings& s)
{
    // voz libre, o la misma nota, o la mas antigua
    Voice* voice = nullptr;
    for (auto& v : voices) if (v.active && v.note == note) voice = &v;
    if (voice == nullptr) for (auto& v : voices) if (! v.active) { voice = &v; break; }
    if (voice == nullptr)
        voice = &*std::min_element (voices.begin(), voices.end(), [] (const Voice& a, const Voice& b) { return a.age < b.age; });

    auto& v = *voice;
    const float shaped = 1.0f - s.velSens * (1.0f - velocity);
    const float pitch = (float) note + s.transpose + (s.harmonic ? 12.0f : 0.0f);
    v.note = note; v.age = ++counter; v.active = v.held = true; v.sustained = false;
    v.amp = 0.32f * std::pow (shaped, 1.4f);
    v.env = 0; v.level = 1;
    v.attackStep = 1.0f / juce::jmax (8.0f, s.attackMs * 0.001f * (float) sr);
    v.releaseCoef = std::exp (-6.9f / (s.releaseMs * 0.001f * (float) sr));
    v.noiseEnv = bank == nullptr ? s.noise * shaped * 0.5f : 0.0f;
    v.noiseLp = 0;
    v.sample = nullptr;

    if (bank != nullptr)
    {
        v.sample = bank->find ((int) pitch, juce::roundToInt (velocity * 127));
        v.position = 0;
        v.ratio = std::pow (2.0, (pitch - (float) v.sample->root) / 12.0) * v.sample->rate / sr;
        return;
    }

    v.baseHz = 440.0f * std::pow (2.0f, (pitch - 69.0f) / 12.0f);
    v.main.pluck (v.baseHz * bend, s, shaped, random);
    v.secondMix = juce::jmax (s.octave, s.course > 0.05f ? 0.75f : 0.0f);
    v.secondRatio = (s.octave > 0.05f ? 2.0f : 1.0f) * std::pow (2.0f, s.course / 1200.0f);
    if (v.secondMix > 0) v.second.pluck (v.baseHz * v.secondRatio * bend, s, shaped, random);
}

void GuitarEngine::release (Voice& v) { v.held = v.sustained = false; }

void GuitarEngine::handleMidi (const juce::MidiMessage& m, const SoundSettings& s)
{
    if (m.isNoteOn()) noteOn (m.getNoteNumber(), m.getFloatVelocity(), s);
    else if (m.isNoteOff())
    {
        for (auto& v : voices)
            if (v.active && v.note == m.getNoteNumber() && v.held) { if (pedal) v.sustained = true; else release (v); }
    }
    else if (m.isSustainPedalOn())  pedal = true;
    else if (m.isSustainPedalOff()) { pedal = false; for (auto& v : voices) if (v.sustained) release (v); }
    else if (m.isAllSoundOff()) reset();
    else if (m.isAllNotesOff()) { pedal = false; for (auto& v : voices) release (v); }
    else if (m.isPitchWheel())
    {
        bend = std::pow (2.0f, (float) (m.getPitchWheelValue() - 8192) / 8192.0f * 2.0f / 12.0f);
        for (auto& v : voices)
            if (v.active && v.sample == nullptr)
            {
                v.main.retune (v.baseHz * bend);
                if (v.secondMix > 0) v.second.retune (v.baseHz * v.secondRatio * bend);
            }
    }
}

void GuitarEngine::render (float* out, int numSamples)
{
    for (auto& v : voices)
    {
        if (! v.active) continue;
        for (int i = 0; i < numSamples; ++i)
        {
            float x = 0;
            if (v.sample != nullptr)
            {
                const int p = (int) v.position;
                if (p >= v.sample->data.getNumSamples() - 1) { v.active = false; break; }
                const float t = (float) (v.position - p);
                for (int ch = 0; ch < 2; ++ch)
                {
                    const float* d = v.sample->data.getReadPointer (ch);
                    x += 0.5f * (d[p] + t * (d[p + 1] - d[p]));
                }
                x *= 1.8f;
                v.position += v.ratio * bend;
            }
            else
            {
                x = v.main.next();
                if (v.secondMix > 0) x = (x + v.secondMix * v.second.next()) / (1.0f + 0.4f * v.secondMix);
                if (v.noiseEnv > 1.0e-4f)
                {
                    const float n = random.nextFloat() * 2.0f - 1.0f;
                    v.noiseLp += 0.5f * (n - v.noiseLp);
                    x += (n - v.noiseLp) * v.noiseEnv;
                    v.noiseEnv *= 0.992f;
                }
            }

            if (v.held || v.sustained) v.env = juce::jmin (1.0f, v.env + v.attackStep);
            else                       v.env *= v.releaseCoef;

            out[i] += x * v.env * v.amp;
            v.level = juce::jmax (std::abs (x) * v.env, v.level * 0.999f);
            if (v.level < 2.0e-4f) { v.active = false; break; }
        }
    }
}
