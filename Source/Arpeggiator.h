#pragma once
#include <JuceHeader.h>

class Arpeggiator
{
public:
    void reset() { held.clear(); playing = -1; step = 0; clock = 0; gateLeft = 0; lastStep = -1; }

    // Sustituye las notas de 'midi' por el patron. rate: indice de "Arp Division"
    void process (juce::MidiBuffer& midi, int numSamples, double sr, double bpm, double ppq, bool hostPlaying,
                  int rate, int direction, int octaves, float gate)
    {
        const double beats[] = { 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 };
        const double stepBeats = beats[juce::jlimit (0, 5, rate)];
        const double beatsPerSample = bpm / 60.0 / sr;
        output.clear();
        auto it = midi.begin();

        for (int i = 0; i < numSamples; ++i)
        {
            while (it != midi.end() && (*it).samplePosition <= i)
            {
                const auto m = (*it).getMessage();
                if (m.isNoteOn())
                {
                    if (held.isEmpty()) { step = 0; clock = 0; lastStep = -1; }
                    held.removeIf ([&m] (const Note& n) { return n.number == m.getNoteNumber(); });
                    held.add ({ m.getNoteNumber(), m.getVelocity() });
                    std::sort (held.begin(), held.end(), [] (const Note& a, const Note& b) { return a.number < b.number; });
                }
                else if (m.isNoteOff())
                    held.removeIf ([&m] (const Note& n) { return n.number == m.getNoteNumber(); });
                else
                {
                    if (m.isAllNotesOff() || m.isAllSoundOff()) held.clearQuick();
                    output.addEvent (m, i);
                }
                ++it;
            }

            if (playing >= 0 && (--gateLeft <= 0 || held.isEmpty()))
            {
                output.addEvent (juce::MidiMessage::noteOff (1, playing), i);
                playing = -1;
            }
            if (held.isEmpty()) continue;

            const double position = hostPlaying ? (ppq + i * beatsPerSample) : clock;
            const auto index = (juce::int64) std::floor (position / stepBeats + 1.0e-9);
            clock += beatsPerSample;
            if (index == lastStep) continue;
            lastStep = index;

            if (playing >= 0) output.addEvent (juce::MidiMessage::noteOff (1, playing), i);
            const int size = held.size(), total = size * (octaves + 1);
            int k = 0;
            switch (direction)
            {
                case 0: k = step % total; break;
                case 1: k = total - 1 - step % total; break;
                case 2: { const int cycle = juce::jmax (1, 2 * total - 2); const int s = step % cycle;
                          k = s < total ? s : cycle - s; } break;
                case 3: k = random.nextInt (total); break;
                default: { const int pattern[] = { 0, 2, 1, 2, 3, 2, 1, 2 };   // majao de bachata
                           const int p = pattern[step % 8];
                           k = (p % size + size * (p / size)) % total; } break;
            }
            const auto note = held[k % size];
            playing = juce::jmin (127, note.number + 12 * (k / size));
            output.addEvent (juce::MidiMessage::noteOn (1, playing, note.velocity), i);
            gateLeft = juce::jmax (1, (int) (stepBeats / beatsPerSample * gate));
            ++step;
        }
        midi.swapWith (output);
    }

    void prepare() { held.ensureStorageAllocated (128); output.ensureSize (4096); reset(); }

private:
    struct Note { int number; juce::uint8 velocity; };
    juce::Array<Note> held;
    juce::MidiBuffer output;
    juce::Random random;
    juce::int64 lastStep = -1;
    double clock = 0;
    int playing = -1, step = 0, gateLeft = 0;
};
