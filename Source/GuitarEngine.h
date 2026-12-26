#pragma once
#include <JuceHeader.h>

struct SoundSettings
{
    float transpose = 0, attackMs = 1, releaseMs = 250, velSens = 1, bright = 0.6f, decay = 4,
          pick = 0.18f, course = 0, octave = 0, mute = 0, noise = 0.25f;
    bool harmonic = false;
};

// Banco de muestras WAV/AIFF. El nombre define la nota: "E2.wav", "F#3_v90.wav", "64.wav"
struct SampleBank
{
    struct Sample { juce::AudioBuffer<float> data; double rate; int root, velocity; };
    std::vector<Sample> samples;
    static std::unique_ptr<SampleBank> load (const juce::File& folder, juce::String& error);
    static int noteFromName (const juce::String& fileName, int& velocity);
    const Sample* find (int note, int velocity) const;
};

// Cuerda pulsada por modelado fisico (Karplus-Strong extendido)
class PluckedString
{
public:
    void prepare (double sampleRate);
    void pluck (float hz, const SoundSettings&, float velocity, juce::Random&);
    void retune (float hz);
    float next();

private:
    std::vector<float> line;
    double sr = 44100;
    int write = 0, length = 100;
    float apCoef = 0, apX = 0, apY = 0, lp = 0, lpCoef = 0.3f, gain = 0.99f, t60 = 4;
};

class GuitarEngine
{
public:
    void prepare (double sampleRate);
    void reset();
    void handleMidi (const juce::MidiMessage&, const SoundSettings&);
    void render (float* out, int numSamples);
    void setBank (std::unique_ptr<SampleBank> newBank);   // llamar con el audio bloqueado
    bool hasSamples() const { return bank != nullptr; }
    int activeVoices() const;

private:
    struct Voice
    {
        PluckedString main, second;
        const SampleBank::Sample* sample = nullptr;
        double position = 0, ratio = 1;
        int note = -1, age = 0;
        bool active = false, held = false, sustained = false;
        float amp = 0, env = 0, attackStep = 1, releaseCoef = 0.999f, secondMix = 0,
              noiseEnv = 0, noiseLp = 0, level = 0, baseHz = 440, secondRatio = 1;
    };

    void noteOn (int note, float velocity, const SoundSettings&);
    void release (Voice&);

    std::array<Voice, 32> voices;
    std::unique_ptr<SampleBank> bank;
    juce::Random random { 1234 };
    double sr = 44100;
    float bend = 1;
    bool pedal = false;
    int counter = 0;
};
