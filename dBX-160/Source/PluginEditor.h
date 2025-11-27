/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
/**
*/
class DBX160AudioProcessorEditor : public juce::AudioProcessorEditor,
                                   private juce::Timer
{
public:
    DBX160AudioProcessorEditor (DBX160AudioProcessor&);
    ~DBX160AudioProcessorEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;
    void forceRepaint();

private:
    // Custom look and feel for DBX160 knobs and VU meter
    class DBX160LookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        DBX160LookAndFeel();
        void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                              const float rotaryStartAngle, const float rotaryEndAngle, juce::Slider& slider) override;
        juce::Font getTextButtonFont(juce::TextButton&, int buttonHeight) override;
        void drawButtonBackground(juce::Graphics& g, juce::Button& button, 
                                 const juce::Colour& backgroundColour, 
                                 bool shouldDrawButtonAsHighlighted, 
                                 bool shouldDrawButtonAsDown) override;
    };
    
    // Custom VU meter component
    class VUMeter : public juce::Component
    {
    public:
        VUMeter();
        void paint(juce::Graphics& g) override;
        void setValue(float newValue) { value = newValue; }
        
    private:
        float value = 0.0f;
    };
    
    // UI components
    DBX160LookAndFeel dbxLookAndFeel;
    juce::Slider thresholdKnob;
    juce::Slider compressionKnob; 
    juce::Slider outputGainKnob;
    juce::Slider mixKnob;
    
    // Labels for UI elements
    std::unique_ptr<juce::Label> titleLabel;
    std::unique_ptr<juce::Label> thresholdLabel;
    std::unique_ptr<juce::Label> compressionLabel;
    std::unique_ptr<juce::Label> outputLabel;
    std::unique_ptr<juce::Label> belowLabel;
    std::unique_ptr<juce::Label> aboveLabel;
    std::unique_ptr<juce::Label> meterLabel;
    std::unique_ptr<juce::Label> mixLabel;
    
    // LED indicators
    juce::TextButton belowLed;
    juce::TextButton aboveLed;
    
    // VU Meter
    VUMeter vuMeter;
    
    // Parameter attachments
    juce::AudioProcessorValueTreeState::SliderAttachment thresholdAttachment;
    juce::AudioProcessorValueTreeState::SliderAttachment compressionAttachment;
    juce::AudioProcessorValueTreeState::SliderAttachment outputGainAttachment;
    juce::AudioProcessorValueTreeState::SliderAttachment mixAttachment;
    
    // Background image
    juce::Image backgroundImage;
    
    // This reference is provided as a quick way for your editor to
    // access the processor object that created it.
    DBX160AudioProcessor& audioProcessor;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DBX160AudioProcessorEditor)
};
