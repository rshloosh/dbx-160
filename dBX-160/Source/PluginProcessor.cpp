/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
DBX160AudioProcessor::DBX160AudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       ),
                       state(*this, nullptr, "Parameters", {
                           std::make_unique<juce::AudioParameterFloat>("threshold", "Threshold", 
                                                                      juce::NormalisableRange<float>(10.0f, 300.0f, 0.1f, 0.4f), 
                                                                      100.0f),
                           std::make_unique<juce::AudioParameterFloat>("compression", "Compression", 
                                                                      juce::NormalisableRange<float>(1.0f, 20.0f, 0.1f), 
                                                                      4.0f),
                           std::make_unique<juce::AudioParameterFloat>("outputGain", "Output Gain", 
                                                                      juce::NormalisableRange<float>(-20.0f, 20.0f, 0.1f), 
                                                                      0.0f),
                           std::make_unique<juce::AudioParameterFloat>("mix", "Mix", 
                                                                      juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 
                                                                      100.0f)
                       })
#endif
{
    thresholdParam = state.getRawParameterValue("threshold");
    compressionParam = state.getRawParameterValue("compression");
    outputGainParam = state.getRawParameterValue("outputGain");
    mixParam = state.getRawParameterValue("mix");
    
    state.addParameterListener("threshold", this);
    state.addParameterListener("compression", this);
    state.addParameterListener("outputGain", this);
    state.addParameterListener("mix", this);
}

DBX160AudioProcessor::~DBX160AudioProcessor()
{
    state.removeParameterListener("threshold", this);
    state.removeParameterListener("compression", this);
    state.removeParameterListener("outputGain", this);
    state.removeParameterListener("mix", this);
}

bool DBX160AudioProcessor::isAboveThreshold() const
{
    float threshold = thresholdParam->load() / 1000.0f; // Convert from mV to normalized
    float level = inputLevel.load();
    return level >= threshold;
}

bool DBX160AudioProcessor::isBelowThreshold() const
{
    return !isAboveThreshold();
}

void DBX160AudioProcessor::parameterChanged(const juce::String& parameterID, float newValue)
{
    // Parameter changes can be handled here if needed
}

//==============================================================================
const juce::String DBX160AudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool DBX160AudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool DBX160AudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool DBX160AudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double DBX160AudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int DBX160AudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1, even if you're not really implementing programs.
}

int DBX160AudioProcessor::getCurrentProgram()
{
    return 0;
}

void DBX160AudioProcessor::setCurrentProgram (int index)
{
}

const juce::String DBX160AudioProcessor::getProgramName (int index)
{
    return {};
}

void DBX160AudioProcessor::changeProgramName (int index, const juce::String& newName)
{
}

//==============================================================================
void DBX160AudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    for (auto& comp : compressor)
        comp.prepare(sampleRate);
}

void DBX160AudioProcessor::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any
    // spare memory, etc.
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool DBX160AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    // This checks if the input layout matches the output layout
   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    // This plugin only supports mono or stereo
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    return true;
  #endif
}
#endif

// DBX160 Compressor implementation
void DBX160AudioProcessor::DBX160Compressor::prepare(double newSampleRate)
{
    sampleRate = newSampleRate;
    envelope = 0.0;
}

double DBX160AudioProcessor::DBX160Compressor::process(double input, double threshold, double ratio, double outputGain, double mix)
{
    // Calculate envelope with asymmetrical attack/release
    const double inputAbs = std::abs(input);
    const double attackCoeff = std::exp(-1.0 / (sampleRate * attackTime));
    const double releaseCoeff = std::exp(-1.0 / (sampleRate * releaseTime));
    
    // Choose attack or release coefficient based on whether input is above envelope
    const double coeff = (inputAbs > envelope) ? attackCoeff : releaseCoeff;
    envelope = inputAbs + coeff * (envelope - inputAbs);
    
    // Calculate gain reduction
    double gainReduction = 1.0;
    
    // Only apply compression if envelope is above threshold
    if (envelope > threshold)
    {
        // VCA style gain reduction calculation (threshold in mV)
        gainReduction = threshold / envelope;
        
        // Modify gain reduction based on compression ratio
        gainReduction = std::pow(gainReduction, 1.0 - (1.0 / ratio));
    }
    
    // Apply gain reduction and output gain (dB)
    const double outputGainLinear = std::pow(10.0, outputGain / 20.0);
    const double processed = input * gainReduction * outputGainLinear;
    
    // Apply mix (0-100%)
    return (input * (1.0 - mix/100.0)) + (processed * mix/100.0);
}

void DBX160AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    // Use temporary double-precision buffer for 64-bit processing
    juce::AudioBuffer<double> doubleBuffer(buffer.getNumChannels(), buffer.getNumSamples());
    
    // Copy float to double
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        auto* floatData = buffer.getWritePointer(channel);
        auto* doubleData = doubleBuffer.getWritePointer(channel);
        
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
            doubleData[sample] = static_cast<double>(floatData[sample]);
    }
    
    // Process at double precision
    processBlockDouble(doubleBuffer, midiMessages);
    
    // Copy back to float buffer
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        auto* floatData = buffer.getWritePointer(channel);
        auto* doubleData = doubleBuffer.getReadPointer(channel);
        
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
            floatData[sample] = static_cast<float>(doubleData[sample]);
    }
}

void DBX160AudioProcessor::processBlockDouble(juce::AudioBuffer<double>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    
    const int numChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();
    
    // Get current parameter values
    const double threshold = thresholdParam->load() / 1000.0; // Convert from mV to normalized range
    const double ratio = compressionParam->load();
    const double outputGain = outputGainParam->load();
    const double mix = mixParam->load();
    
    // Calculate RMS of input for input level meter
    double rmsSum = 0.0;
    double grSum = 0.0;
    
    // Process each channel
    for (int channel = 0; channel < juce::jmin(numChannels, 2); ++channel)
    {
        auto* channelData = buffer.getWritePointer(channel);
        
        for (int sample = 0; sample < numSamples; ++sample)
        {
            // Store input sample for level detection
            double inputSample = channelData[sample];
            rmsSum += inputSample * inputSample;
            
            // Process through compressor
            channelData[sample] = compressor[channel].process(
                inputSample,
                threshold,
                ratio,
                outputGain,
                mix
            );
            
            // Calculate gain reduction in dB for meter
            double envelopeLevel = compressor[channel].getEnvelope();
            if (envelopeLevel > threshold)
            {
                double gr = 20.0 * std::log10(threshold / envelopeLevel);
                grSum += gr;
            }
        }
    }
    
    // Update input level meter (in normalized units)
    if (numSamples > 0)
    {
        double rms = std::sqrt(rmsSum / (numChannels * numSamples));
        inputLevel.store(static_cast<float>(rms));
        
        // Update gain reduction meter (in dB)
        double avgGR = (numSamples > 0) ? grSum / (numChannels * numSamples) : 0.0;
        gainReduction.store(static_cast<float>(avgGR));
    }
}

//==============================================================================
bool DBX160AudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* DBX160AudioProcessor::createEditor()
{
    return new DBX160AudioProcessorEditor(*this);
}

//==============================================================================
void DBX160AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto stateTree = state.copyState();
    std::unique_ptr<juce::XmlElement> xml(stateTree.createXml());
    copyXmlToBinary(*xml, destData);
}

void DBX160AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    
    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName(state.state.getType()))
            state.replaceState(juce::ValueTree::fromXml(*xmlState));
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DBX160AudioProcessor();
}
