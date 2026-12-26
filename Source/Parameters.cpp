#include "Parameters.h"

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    auto addFloat = [&layout] (const char* id, const char* name, float lo, float hi, float def, const char* unit)
    {
        const juce::String u (unit), key (id);
        auto text = [u, key] (float v, int) -> juce::String
        {
            if (key == "pan")
                return std::abs (v) < 0.005f ? "C" : juce::String (juce::roundToInt (std::abs (v) * 100)) + (v < 0 ? " L" : " R");
            return juce::String (v, 1) + " " + u;
        };
        auto parse = [key] (const juce::String& s) -> float
        {
            if (key == "pan")
                return s.startsWithIgnoreCase ("c") ? 0.0f
                     : s.getFloatValue() / 100.0f * (s.containsIgnoreCase ("l") ? -1.0f : 1.0f);
            return s.getFloatValue();
        };
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name, juce::NormalisableRange<float> (lo, hi), def,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (text).withValueFromStringFunction (parse)));
    };

   #define GRD_F(id, name, lo, hi, def, unit) addFloat (#id, name, lo, hi, def, unit);
    GRD_FLOATS (GRD_F)
   #define GRD_C(id, name, def, ...) layout.add (std::make_unique<juce::AudioParameterChoice> ( \
        juce::ParameterID { #id, 1 }, name, juce::StringArray { __VA_ARGS__ }, def));
    GRD_CHOICES (GRD_C)
   #define GRD_B(id, name, def) layout.add (std::make_unique<juce::AudioParameterBool> ( \
        juce::ParameterID { #id, 1 }, name, def));
    GRD_BOOLS (GRD_B)
    return layout;
}
