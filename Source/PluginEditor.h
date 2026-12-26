#pragma once
#include "PluginProcessor.h"

class RDLook : public juce::LookAndFeel_V4
{
public:
    RDLook();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float start, float end, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
};

// Todo el diseno se dibuja en 1536 x 1130 y se escala a la ventana
class RDPanel : public juce::Component, private juce::Timer, private juce::ListBoxModel
{
public:
    explicit RDPanel (GuitarraRDProcessor&);
    ~RDPanel() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    struct Knob
    {
        juce::Slider slider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
        juce::String label;
    };
    struct Choice
    {
        juce::ComboBox box;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
    };
    struct Toggle
    {
        juce::TextButton button;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
    };

    void addKnob (const char* id, const juce::String& label, juce::Rectangle<int>);
    void addChoice (const char* id, juce::Rectangle<int>);
    void addToggle (const char* id, const juce::String& text, juce::Rectangle<int>);
    void refreshList();
    void setMode (int);
    void chooseSave();
    void chooseLoad();
    void chooseBank();
    void timerCallback() override;
    int getNumRows() override { return (int) rows.size(); }
    void paintListBoxItem (int, juce::Graphics&, int, int, bool) override;
    void listBoxItemClicked (int, const juce::MouseEvent&) override;

    GuitarraRDProcessor& processor;
    juce::Image background;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<std::unique_ptr<Choice>> choices;
    std::vector<std::unique_ptr<Toggle>> toggles;
    juce::TextButton previous { "<" }, next { ">" }, name, normal { "Normal" }, arp { "Arpegiador" },
                     save { "Guardar" }, load { "Cargar" }, samples { "Muestras WAV" };
    juce::TextEditor search;
    juce::ListBox list { "presets", this };
    struct Row { juce::String text; int factory; juce::File file; };
    std::vector<Row> rows;
    int category = 0;   // 0..14, 15 = todos, 16 = usuario
    float levelL = 0, levelR = 0;
    juce::MidiKeyboardComponent piano;
    std::unique_ptr<juce::FileChooser> chooser;
};

class GuitarraRDEditor : public juce::AudioProcessorEditor
{
public:
    explicit GuitarraRDEditor (GuitarraRDProcessor&);
    ~GuitarraRDEditor() override;
    void resized() override;

private:
    RDLook look;
    RDPanel panel;
};
