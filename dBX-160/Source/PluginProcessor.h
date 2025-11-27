/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
*/
class DBX160AudioProcessor  : public juce::AudioProcessor,
                              private juce::AudioProcessorValueTreeState::Listener
{
public:
    //==============================================================================
    DBX160AudioProcessor();
    ~DBX160AudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockDouble (juce::AudioBuffer<double>&, juce::MidiBuffer&);

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;
    
    juce::AudioProcessorValueTreeState& getState() { return state; }
    
    // Methods for UI to get meter information
    float getInputLevel() const { return inputLevel.load(); }
    float getGainReduction() const { return gainReduction.load(); }
    bool isAboveThreshold() const;
    bool isBelowThreshold() const;

private:
    void parameterChanged (const juce::String& parameterID, float newValue) override;
    
    // Parameters
    juce::AudioProcessorValueTreeState state;
    std::atomic<float>* thresholdParam = nullptr;
    std::atomic<float>* compressionParam = nullptr;
    std::atomic<float>* outputGainParam = nullptr;
    std::atomic<float>* mixParam = nullptr;
    
    // Level meters
    std::atomic<float> inputLevel { 0.0f };
    std::atomic<float> gainReduction { 0.0f };
    
    // Compression state
    class DBX160Compressor
    {
    public:
        void prepare(double sampleRate);
        double process(double input, double threshold, double ratio, double outputGain, double mix);
        double getEnvelope() const { return envelope; }
        
    private:
        double sampleRate = 44100.0;
        double envelope = 0.0;
        double attackTime = 0.0015; // 1.5ms attack time
        double releaseTime = 0.1;   // 100ms release time
    };
    
    DBX160Compressor compressor[2]; // Stereo
    
    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DBX160AudioProcessor)
};
