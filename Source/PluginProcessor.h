#pragma once
#include <JuceHeader.h>
#include "Parameters.h"
#include "Presets.h"
#include "GuitarEngine.h"
#include "Arpeggiator.h"

class GuitarraRDProcessor : public juce::AudioProcessor
{
public:
    GuitarraRDProcessor();

    void prepareToPlay (double sampleRate, int blockSize) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool isBusesLayoutSupported (const BusesLayout& l) const override
    { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Guitarra RD"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return presetName; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    void loadFactoryPreset (int index);
    void stepPreset (int delta);
    bool saveUserPreset (const juce::File&);
    bool loadUserPreset (const juce::File&);
    juce::String loadBank (const juce::File& folder);   // devuelve el error, o vacio
    void clearBank();
    static juce::File userPresetFolder();

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboard;
    juce::String presetName, bankPath;
    int presetIndex = 0;
    std::atomic<float> meterL { 0 }, meterR { 0 };
    GuitarEngine engine;

private:
    float get (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    std::unique_ptr<juce::XmlElement> createStateXml();
    bool applyStateXml (const juce::XmlElement&, bool restoreBank);
    void processEffects (juce::AudioBuffer<float>&, double bpm);

    Arpeggiator arp;
    bool arpWasOn = false;
    double sr = 44100;
    juce::AudioBuffer<float> mono, delayLine;
    int delayWrite = 0;
    float delaySamples = 0, driveLp = 0;
    std::array<juce::dsp::IIR::Filter<float>, 3> bodyFilters;
    using Stereo = juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>>;
    std::array<Stereo, 4> eq;
    juce::dsp::Compressor<float> compressor;
    juce::dsp::Chorus<float> chorus, flanger;
    juce::dsp::Phaser<float> phaser;
    juce::Reverb reverb;
    juce::SmoothedValue<float> gainSmooth, panSmooth;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GuitarraRDProcessor)
};
