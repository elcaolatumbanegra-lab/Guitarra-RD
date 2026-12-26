#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cstdio>

static int failures = 0;
#define CHECK(cond, msg) do { const bool ok = (cond); std::printf ("%s %s\n", ok ? "[OK]   " : "[FALLO]", msg); if (! ok) ++failures; } while (0)

static juce::AudioBuffer<float> play (GuitarraRDProcessor& p, int note, double seconds, bool off = false)
{
    const int total = (int) (48000 * seconds) / 256 * 256;
    juce::AudioBuffer<float> out (2, total), block (2, 256);
    for (int pos = 0; pos < total; pos += 256)
    {
        juce::MidiBuffer midi;
        if (pos == 0) midi.addEvent (juce::MidiMessage::noteOn (1, note, 0.8f), 0);
        if (off && pos == total / 2 / 256 * 256) midi.addEvent (juce::MidiMessage::noteOff (1, note), 0);
        p.processBlock (block, midi);
        for (int c = 0; c < 2; ++c) out.copyFrom (c, pos, block, c, 0, 256);
    }
    return out;
}

static void set (GuitarraRDProcessor& p, const char* id, float v)
{
    auto* x = p.apvts.getParameter (id);
    x->setValueNotifyingHost (x->convertTo0to1 (v));
}

static void dry (GuitarraRDProcessor& p)
{
    p.loadFactoryPreset (0);
    for (auto id : { "reverb", "delay", "chorus", "flanger", "phaser", "dynamics", "noise", "course", "body",
                     "low", "mid", "high", "presence" }) set (p, id, 0);
    p.prepareToPlay (48000, 256);
}

static double pitchOf (const juce::AudioBuffer<float>& b, double expected)
{
    const float* d = b.getReadPointer (0) + 4800;
    double best = 0, bestScore = -1e30;
    for (double hz = expected * 0.96; hz <= expected * 1.04; hz += expected * 0.0005)
    {
        const double lag = std::min (10.0, std::round (hz / 40.0)) * 48000.0 / hz;   // varios periodos: mas precision
        double score = 0;
        for (int i = 0; i < 12000; ++i)
        {
            const double j = i + lag; const int k = (int) j; const double t = j - k;
            score += d[i] * (d[k] * (1 - t) + d[k + 1] * t);
        }
        if (score > bestScore) { bestScore = score; best = hz; }
    }
    return best;
}

static double difference (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b)
{
    double sum = 0;
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < a.getNumSamples(); ++i) sum += std::abs (a.getSample (c, i) - b.getSample (c, i));
    return sum / a.getNumSamples();
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    GuitarraRDProcessor p;
    const auto& presets = factoryPresets();
    juce::StringArray names;
    std::set<std::map<juce::String, float>> sounds;
    for (auto& x : presets) { names.add (x.name); sounds.insert (x.values); }
    names.removeDuplicates (true);
    std::printf ("Presets: %d, nombres unicos: %d, ajustes unicos: %d\n", (int) presets.size(), names.size(), (int) sounds.size());
    CHECK (presets.size() > 300 && names.size() == (int) presets.size() && sounds.size() == presets.size(), "presets distintos");

    int silent = 0, bad = 0;
    for (int i = 0; i < (int) presets.size(); ++i)
    {
        p.loadFactoryPreset (i);
        p.prepareToPlay (48000, 256);
        auto out = play (p, 57, 0.3);
        const float peak = out.getMagnitude (0, out.getNumSamples());
        if (peak < 0.005f) ++silent;
        if (! std::isfinite (peak) || peak > 1.0f) ++bad;
    }
    CHECK (silent == 0 && bad == 0, "todos los presets suenan sin saturar ni NaN");

    for (int note : { 40, 57, 69, 81, 88 })
    {
        dry (p);
        const double expected = 440.0 * std::pow (2.0, (note - 69) / 12.0);
        const double cents = 1200.0 * std::log2 (pitchOf (play (p, note, 0.5), expected) / expected);
        std::printf ("nota %d: %.1f cents\n", note, cents);
        CHECK (std::abs (cents) < 6.0, "afinacion");
    }

    dry (p);
    const auto reference = play (p, 57, 1.5, true);
    const std::pair<const char*, float> changes[] = { {"volume",-9}, {"pan",0.8f}, {"tone",5}, {"attack",200}, {"release",2500},
        {"velocity",0}, {"low",9}, {"mid",9}, {"high",9}, {"presence",9}, {"reverb",70}, {"delay",70}, {"chorus",80},
        {"flanger",80}, {"phaser",80}, {"dynamics",90}, {"bright",10}, {"decay",0.4f}, {"body",90}, {"drive",80} };
    for (auto& [id, v] : changes)
    {
        dry (p);
        set (p, id, v);
        p.prepareToPlay (48000, 256);
        CHECK (difference (reference, play (p, 57, 1.5, true)) > 1.0e-5, (juce::String ("control ") + id).toRawUTF8());
    }

    dry (p); set (p, "mode", 1);
    auto arpOut = play (p, 57, 2.0);
    CHECK (arpOut.getMagnitude (48000, 24000) > 0.01f, "arpegiador repite la nota");

    dry (p); set (p, "reverb", 33); p.presetName = "Prueba";
    juce::MemoryBlock state; p.getStateInformation (state);
    GuitarraRDProcessor q; q.setStateInformation (state.getData(), (int) state.getSize());
    CHECK (q.presetName == "Prueba" && std::abs (q.apvts.getRawParameterValue ("reverb")->load() - 33) < 0.01f, "estado del proyecto");

    auto temp = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("grd_test");
    temp.createDirectory();
    const auto file = temp.getChildFile ("usuario.grd");
    CHECK (p.saveUserPreset (file) && q.loadUserPreset (file) && q.presetName == "usuario", "preset de usuario");

    {   // banco de muestras: una onda de prueba (NO es una grabacion de guitarra)
        juce::AudioBuffer<float> tone (1, 48000);
        for (int i = 0; i < 48000; ++i) tone.setSample (0, i, 0.5f * std::sin (i * 2.0 * 3.14159265 * 220.0 / 48000.0));
        juce::WavAudioFormat wav;
        auto stream = temp.getChildFile ("A3.wav").createOutputStream();
        std::unique_ptr<juce::AudioFormatWriter> writer (wav.createWriterFor (stream.release(), 48000, 1, 16, {}, 0));
        writer->writeFromAudioSampleBuffer (tone, 0, 48000);
    }
    dry (p);
    CHECK (p.loadBank (temp).isEmpty(), "carga de banco WAV");
    CHECK (std::abs (pitchOf (play (p, 69, 0.4), 440.0) - 440.0) < 2.0, "muestra transpuesta una octava");
    p.clearBank();
    temp.deleteRecursively();

    for (double rate : { 44100.0, 96000.0, 192000.0 })
    {
        p.prepareToPlay (rate, 64);
        juce::AudioBuffer<float> big (2, 4096);   // bloque mayor que el anunciado
        juce::MidiBuffer midi;
        for (int n = 0; n < 40; ++n) midi.addEvent (juce::MidiMessage::noteOn (1, 30 + n * 2, 1.0f), n * 50);
        p.processBlock (big, midi);
        CHECK (std::isfinite (big.getMagnitude (0, 4096)), "40 notas, bloque grande, varias frecuencias");
    }

    // captura de la interfaz
    GuitarraRDProcessor fresh;
    fresh.prepareToPlay (48000, 256);
    std::unique_ptr<juce::AudioProcessorEditor> editor (fresh.createEditor());
    editor->setSize (1536, 1130);
    fresh.keyboard.noteOn (1, 60, 0.8f); fresh.keyboard.noteOn (1, 64, 0.8f);
    juce::MessageManager::getInstance()->runDispatchLoopUntil (300);
    auto image = editor->createComponentSnapshot (editor->getLocalBounds());
    juce::File png = juce::File::getCurrentWorkingDirectory().getChildFile ("captura.png");
    png.deleteFile();
    juce::FileOutputStream out (png);
    CHECK (juce::PNGImageFormat().writeImageToStream (image, out), "interfaz creada");

    std::printf ("Fallos: %d\n", failures);
    return failures == 0 ? 0 : 1;
}
