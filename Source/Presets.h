#pragma once
#include <JuceHeader.h>

struct Preset
{
    juce::String name;
    int category;
    std::map<juce::String, float> values;   // id de parametro -> valor real
};

const juce::StringArray& presetCategories();
const std::vector<Preset>& factoryPresets();   // 15 categorias x 24 articulaciones = 360
