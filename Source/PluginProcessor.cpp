#include "PluginProcessor.h"
#include "PluginEditor.h"

using Coeffs = juce::dsp::IIR::ArrayCoefficients<float>;

GuitarraRDProcessor::GuitarraRDProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "GuitarraRD", createParameterLayout())
{
    loadFactoryPreset (0);
}

void GuitarraRDProcessor::prepareToPlay (double sampleRate, int maxBlock)
{
    sr = sampleRate;
    const int size = juce::jmax (maxBlock, 32);
    engine.prepare (sr);
    keyboard.reset();
    arp.prepare();
    mono.setSize (1, size);
    delayLine.setSize (2, (int) (sr * 2.0) + 4);
    delayLine.clear();
    delayWrite = 0; delaySamples = 0; driveLp = 0;

    const juce::dsp::ProcessSpec stereo { sr, (juce::uint32) size, 2 };
    for (auto& f : bodyFilters) { *f.coefficients = Coeffs::makePeakFilter (sr, 200.0f, 1.0f, 1.0f); f.reset(); }
    for (auto& f : eq) { *f.state = Coeffs::makePeakFilter (sr, 1000.0f, 0.7f, 1.0f); f.prepare (stereo); }
    compressor.prepare (stereo); chorus.prepare (stereo); flanger.prepare (stereo); phaser.prepare (stereo);
    reverb.setSampleRate (sr);
    reverb.reset();
    gainSmooth.reset (sr, 0.02); panSmooth.reset (sr, 0.02);
    gainSmooth.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (get ("volume")));
    panSmooth.setCurrentAndTargetValue (get ("pan"));
}

void GuitarraRDProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int total = buffer.getNumSamples();
    buffer.clear();
    if (total == 0) return;
    keyboard.processNextMidiBuffer (midi, 0, total, true);

    double bpm = 120.0, ppq = 0.0;
    bool hostPlaying = false;
    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
        {
            bpm = pos->getBpm().orFallback (120.0);
            ppq = pos->getPpqPosition().orFallback (0.0);
            hostPlaying = pos->getIsPlaying() && pos->getPpqPosition().hasValue();
        }

    const bool arpOn = get ("mode") > 0.5f;
    if (arpOn != arpWasOn) { engine.reset(); arp.reset(); arpWasOn = arpOn; }
    if (arpOn)
        arp.process (midi, total, sr, bpm, ppq, hostPlaying, (int) get ("arpRate"), (int) get ("arpDir"),
                     (int) get ("arpOct"), get ("arpGate") / 100.0f);

    SoundSettings s;
    s.transpose = get ("tone");       s.attackMs = get ("attack");       s.releaseMs = get ("release");
    s.velSens = get ("velocity") / 100.0f;                               s.bright = get ("bright") / 100.0f;
    s.decay = get ("decay");          s.pick = get ("pick") / 100.0f;    s.course = get ("course");
    s.octave = get ("octave") / 100.0f;  s.mute = get ("mute") / 100.0f; s.noise = get ("noise") / 100.0f;
    s.harmonic = get ("harmonic") > 0.5f;

    // Motor: se divide el bloque en cada evento MIDI (precision de muestra)
    // Por si el DAW envia bloques mayores que el anunciado, se procesa por tramos
    for (int start = 0; start < total; start += mono.getNumSamples())
    {
        const int n = juce::jmin (total - start, mono.getNumSamples());
        mono.clear();
        float* m = mono.getWritePointer (0);   // despues de clear(): marca el buffer como usado
        int done = 0;
        for (const auto event : midi)
        {
            const int at = event.samplePosition - start;
            if (at < 0 || at >= n) continue;
            if (at > done) { engine.render (m + done, at - done); done = at; }
            engine.handleMidi (event.getMessage(), s);
        }
        engine.render (m + done, n - done);

        // Caja de resonancia (solo para el modelo fisico) y saturacion
        if (! engine.hasSamples())
        {
            const float f = get ("bodyFreq"), amount = get ("body") / 100.0f;
            const float freqs[] = { f, f * 2.05f, f * 4.3f }, db[] = { 10.0f, 7.0f, 4.0f }, q[] = { 3.0f, 2.5f, 1.8f };
            for (int b = 0; b < 3; ++b)
            {
                *bodyFilters[(size_t) b].coefficients =
                    Coeffs::makePeakFilter (sr, freqs[b], q[b], juce::Decibels::decibelsToGain (db[b] * amount));
                for (int i = 0; i < n; ++i) m[i] = bodyFilters[(size_t) b].processSample (m[i]);
            }
        }
        if (const float drive = get ("drive") / 100.0f; drive > 0.001f)
        {
            const float pre = 1.0f + 14.0f * drive, post = 1.0f / (1.0f + 3.0f * drive);
            for (int i = 0; i < n; ++i)
            {
                driveLp += 0.55f * (std::tanh (m[i] * pre) * post - driveLp);
                m[i] = driveLp;
            }
        }

        float* channels[] = { buffer.getWritePointer (0) + start, buffer.getWritePointer (1) + start };
        juce::AudioBuffer<float> part (channels, 2, n);
        part.copyFrom (0, 0, mono, 0, 0, n);
        part.copyFrom (1, 0, mono, 0, 0, n);
        processEffects (part, bpm);
    }

    meterL = buffer.getMagnitude (0, 0, total);
    meterR = buffer.getMagnitude (1, 0, total);
}

void GuitarraRDProcessor::processEffects (juce::AudioBuffer<float>& buffer, double bpm)
{
    const int n = buffer.getNumSamples();
    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> context (block);
    auto gain = [] (float db) { return juce::Decibels::decibelsToGain (db); };

    if (get ("eqOn") > 0.5f)
    {
        *eq[0].state = Coeffs::makeLowShelf (sr, 160.0f, 0.707f, gain (get ("low")));
        *eq[1].state = Coeffs::makePeakFilter (sr, 800.0f, 0.8f, gain (get ("mid")));
        *eq[2].state = Coeffs::makeHighShelf (sr, 3200.0f, 0.707f, gain (get ("high")));
        *eq[3].state = Coeffs::makePeakFilter (sr, 5200.0f, 1.2f, gain (get ("presence")));
        for (auto& f : eq) f.process (context);
    }

    if (const float d = get ("dynamics") / 100.0f; get ("dynOn") > 0.5f && d > 0)
    {
        compressor.setThreshold (-30.0f * d);
        compressor.setRatio (1.0f + 4.0f * d);
        compressor.setAttack (8.0f);
        compressor.setRelease (120.0f);
        compressor.process (context);
        block.multiplyBy (gain (7.0f * d));
    }

    // Modulaciones: se procesan siempre (mezcla 0 = desactivado) para evitar chasquidos
    auto mix = [this] (const char* amount, const char* on) { return get (on) > 0.5f ? get (amount) / 100.0f : 0.0f; };
    chorus.setRate (0.9f); chorus.setDepth (0.25f); chorus.setCentreDelay (12.0f); chorus.setFeedback (0.0f);
    chorus.setMix (0.5f * mix ("chorus", "chorusOn"));
    chorus.process (context);
    flanger.setRate (0.25f); flanger.setDepth (0.12f); flanger.setCentreDelay (2.0f); flanger.setFeedback (0.65f);
    flanger.setMix (0.5f * mix ("flanger", "flangerOn"));
    flanger.process (context);
    phaser.setRate (0.5f); phaser.setDepth (0.8f); phaser.setCentreFrequency (900.0f); phaser.setFeedback (0.5f);
    phaser.setMix (0.5f * mix ("phaser", "phaserOn"));
    phaser.process (context);

    // Delay sincronizado, ping-pong suave
    const double divisions[] = { 1.0, 0.75, 0.5, 0.25, 2.0 / 3.0 };
    const int div = (int) get ("delayDiv");
    const float target = (float) juce::jlimit (1.0, 1.99 * sr, (div < 5 ? divisions[div] * 60.0 / bpm : 0.35) * sr);
    if (delaySamples <= 0) delaySamples = target;
    const float wet = mix ("delay", "delayOn"), feedback = get ("feedback") / 100.0f;
    const int size = delayLine.getNumSamples();
    for (int i = 0; i < n; ++i)
    {
        delaySamples += 0.0005f * (target - delaySamples);
        float read = (float) delayWrite - delaySamples;
        if (read < 0) read += (float) size;
        const int a = (int) read % size, b = (a + 1) % size;
        const float t = read - std::floor (read);
        float echo[2];
        for (int ch = 0; ch < 2; ++ch)
            echo[ch] = delayLine.getSample (ch, a) * (1 - t) + delayLine.getSample (ch, b) * t;
        for (int ch = 0; ch < 2; ++ch)
        {
            delayLine.setSample (ch, delayWrite, buffer.getSample (ch, i) * (ch == 0 ? 1.0f : 0.6f) + echo[1 - ch] * feedback);
            buffer.addSample (ch, i, echo[ch] * wet);
        }
        delayWrite = (delayWrite + 1) % size;
    }

    const float rooms[4][3] = { { 0.45f, 0.5f, 0.8f }, { 0.25f, 0.7f, 0.6f }, { 0.72f, 0.4f, 1.0f }, { 0.9f, 0.3f, 1.0f } };
    const int type = juce::jlimit (0, 3, (int) get ("reverbType"));
    const float rv = mix ("reverb", "reverbOn");
    juce::Reverb::Parameters p;
    p.roomSize = rooms[type][0]; p.damping = rooms[type][1]; p.width = rooms[type][2];
    p.wetLevel = rv * 0.4f;
    p.dryLevel = 0.5f * (1.0f - 0.3f * rv);   // juce::Reverb escala la senal seca x2
    reverb.setParameters (p);
    reverb.processStereo (buffer.getWritePointer (0), buffer.getWritePointer (1), n);

    gainSmooth.setTargetValue (gain (get ("volume")));
    panSmooth.setTargetValue (get ("pan"));
    for (int i = 0; i < n; ++i)
    {
        const float g = gainSmooth.getNextValue(), pan = panSmooth.getNextValue();
        const float l = buffer.getSample (0, i) * g * juce::jmin (1.0f, 1.0f - pan);
        const float r = buffer.getSample (1, i) * g * juce::jmin (1.0f, 1.0f + pan);
        // limitador suave de seguridad
        auto soft = [] (float x) { const float a = std::abs (x); return a < 0.8f ? x : std::copysign (0.8f + 0.2f * std::tanh ((a - 0.8f) * 5.0f), x); };
        buffer.setSample (0, i, soft (l));
        buffer.setSample (1, i, soft (r));
    }
}

//==============================================================================
void GuitarraRDProcessor::loadFactoryPreset (int index)
{
    const auto& list = factoryPresets();
    presetIndex = juce::jlimit (0, (int) list.size() - 1, index);
    const auto& preset = list[(size_t) presetIndex];
    presetName = preset.name;
    for (const auto& [id, value] : preset.values)
        if (auto* p = apvts.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (value));
}

void GuitarraRDProcessor::stepPreset (int delta)
{
    const int n = (int) factoryPresets().size();
    loadFactoryPreset (((presetIndex + delta) % n + n) % n);
}

juce::File GuitarraRDProcessor::userPresetFolder()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Guitarra RD/Presets");
}

std::unique_ptr<juce::XmlElement> GuitarraRDProcessor::createStateXml()
{
    auto xml = apvts.copyState().createXml();
    xml->setAttribute ("presetName", presetName);
    xml->setAttribute ("presetIndex", presetIndex);
    xml->setAttribute ("bankPath", bankPath);
    return xml;
}

bool GuitarraRDProcessor::applyStateXml (const juce::XmlElement& xml, bool restoreBank)
{
    if (! xml.hasTagName (apvts.state.getType())) return false;
    apvts.replaceState (juce::ValueTree::fromXml (xml));
    presetName = xml.getStringAttribute ("presetName", presetName);
    presetIndex = juce::jlimit (0, (int) factoryPresets().size() - 1, xml.getIntAttribute ("presetIndex"));
    if (restoreBank)
    {
        const auto path = xml.getStringAttribute ("bankPath");
        if (path.isEmpty()) clearBank();
        else if (loadBank (juce::File (path)).isNotEmpty()) { clearBank(); bankPath = path; }
    }
    return true;
}

void GuitarraRDProcessor::getStateInformation (juce::MemoryBlock& data) { copyXmlToBinary (*createStateXml(), data); }

void GuitarraRDProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size)) applyStateXml (*xml, true);
}

bool GuitarraRDProcessor::saveUserPreset (const juce::File& file)
{
    presetName = file.getFileNameWithoutExtension();
    return createStateXml()->writeTo (file);
}

bool GuitarraRDProcessor::loadUserPreset (const juce::File& file)
{
    auto xml = juce::parseXML (file);
    if (xml == nullptr || ! applyStateXml (*xml, true)) return false;
    presetName = file.getFileNameWithoutExtension();
    return true;
}

juce::String GuitarraRDProcessor::loadBank (const juce::File& folder)
{
    juce::String error;
    auto bank = SampleBank::load (folder, error);
    if (bank == nullptr) return error;
    const juce::ScopedLock lock (getCallbackLock());
    engine.setBank (std::move (bank));
    bankPath = folder.getFullPathName();
    return {};
}

void GuitarraRDProcessor::clearBank()
{
    const juce::ScopedLock lock (getCallbackLock());
    engine.setBank (nullptr);
    bankPath.clear();
}

juce::AudioProcessorEditor* GuitarraRDProcessor::createEditor() { return new GuitarraRDEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new GuitarraRDProcessor(); }
