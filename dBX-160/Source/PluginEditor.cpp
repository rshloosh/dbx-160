/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "BinaryData.h"

//==============================================================================
DBX160AudioProcessorEditor::DBX160LookAndFeel::DBX160LookAndFeel()
{
    setColour(juce::Slider::thumbColourId, juce::Colours::silver);
    setColour(juce::Slider::rotarySliderFillColourId, juce::Colours::white);
    setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colours::silver);
    setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour(juce::Label::textColourId, juce::Colours::white);
}

void DBX160AudioProcessorEditor::DBX160LookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                                                                    const float rotaryStartAngle, const float rotaryEndAngle, juce::Slider& slider)
{
    // DBX-160 style professional knob with metallic finish
    const float radius = juce::jmin(width / 2, height / 2) - 4.0f;
    const float centerX = x + width * 0.5f;
    const float centerY = y + height * 0.5f;
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    
    // Create a metallic gradient for the knob
    juce::ColourGradient knobGradient(juce::Colours::grey.brighter(0.2f), centerX - radius, centerY - radius, 
                                     juce::Colours::black, centerX + radius, centerY + radius, true);
    
    // Draw knob body with gradient
    g.setGradientFill(knobGradient);
    g.fillEllipse(centerX - radius, centerY - radius, radius * 2.0f, radius * 2.0f);
    
    // Draw outer ring with metallic shine
    g.setColour(juce::Colours::silver);
    g.drawEllipse(centerX - radius, centerY - radius, radius * 2.0f, radius * 2.0f, 1.5f);
    
    // Draw inner ring
    float innerRadius = radius * 0.8f;
    g.setColour(juce::Colours::darkgrey);
    g.drawEllipse(centerX - innerRadius, centerY - innerRadius, innerRadius * 2.0f, innerRadius * 2.0f, 1.0f);
    
    // Draw scale markings and values based on knob type
    float scaleRadius = radius * 1.4f; // Increased spacing between knob and scale
    g.setFont(juce::Font("Arial", 10.0f, juce::Font::bold));
    g.setColour(juce::Colours::white);
    
    // Determine which knob we're drawing based on its name
    juce::String knobName = slider.getName();
    
    // Define the scale points and labels for each knob
    int numPoints = 5; // Number of points on the scale (including min and max)
    float rotRange = rotaryEndAngle - rotaryStartAngle;
    
    for (int i = 0; i < numPoints; ++i)
    {
        float percent = static_cast<float>(i) / static_cast<float>(numPoints - 1);
        float scaleAngle = rotaryStartAngle + percent * rotRange;
        
        // Calculate position for tick marks - moved outward for better spacing
        float tickStartRadius = radius * 1.2f; // Increased from 1.05f
        float tickEndRadius = radius * 1.35f;  // Increased from 1.15f
        
        float tickStartX = centerX + tickStartRadius * std::cos(scaleAngle - juce::MathConstants<float>::halfPi);
        float tickStartY = centerY + tickStartRadius * std::sin(scaleAngle - juce::MathConstants<float>::halfPi);
        float tickEndX = centerX + tickEndRadius * std::cos(scaleAngle - juce::MathConstants<float>::halfPi);
        float tickEndY = centerY + tickEndRadius * std::sin(scaleAngle - juce::MathConstants<float>::halfPi);
        
        g.drawLine(tickStartX, tickStartY, tickEndX, tickEndY, 1.5f);
        
        // Position for label - moved further out for better spacing
        float labelRadius = radius * 1.6f; // Increased from 1.3f
        float markX = centerX + labelRadius * std::cos(scaleAngle - juce::MathConstants<float>::halfPi);
        float markY = centerY + labelRadius * std::sin(scaleAngle - juce::MathConstants<float>::halfPi);
        
        // Create appropriate scale label based on the knob type
        juce::String label;
        
        if (knobName == "thresholdKnob") {
            // Threshold values in Volts (10mV to 3V)
            if (i == 0) label = "10mV";
            else if (i == 1) label = "50mV";
            else if (i == 2) label = "0.3V";
            else if (i == 3) label = "1V";
            else if (i == 4) label = "3V";
        }
        else if (knobName == "compressionKnob") {
            // Compression/Ratio values
            if (i == 0) label = "1:1";
            else if (i == 1) label = "2:1";
            else if (i == 2) label = "4:1";
            else if (i == 3) label = "8:1";
            else if (i == 4) label = "∞:1";
        }
        else if (knobName == "outputGainKnob") {
            // Output gain values in dB
            if (i == 0) label = "-20";
            else if (i == 1) label = "-10";
            else if (i == 2) label = "0";
            else if (i == 3) label = "+10";
            else if (i == 4) label = "+20";
        }
        else if (knobName == "mixKnob") {
            // Mix percentage values
            if (i == 0) label = "0%";
            else if (i == 1) label = "25%";
            else if (i == 2) label = "50%";
            else if (i == 3) label = "75%";
            else if (i == 4) label = "100%";
        }
        
        // Position and draw the label
        float labelWidth = 30.0f;
        float labelHeight = 15.0f;
        float labelX = markX - labelWidth/2;
        float labelY = markY - labelHeight/2;
        
        g.drawText(label, labelX, labelY, labelWidth, labelHeight, juce::Justification::centred, false);
    }
    
    // Draw indicator line
    g.setColour(juce::Colours::white);
    const float lineLength = radius * 0.7f; // Slightly shorter for better aesthetics
    const float lineThickness = 2.5f;
    
    float lineStartRadius = radius * 0.2f; // Start a bit away from center
    
    float startX = centerX + lineStartRadius * std::cos(angle - juce::MathConstants<float>::halfPi);
    float startY = centerY + lineStartRadius * std::sin(angle - juce::MathConstants<float>::halfPi);
    
    float endX = centerX + lineLength * std::cos(angle - juce::MathConstants<float>::halfPi);
    float endY = centerY + lineLength * std::sin(angle - juce::MathConstants<float>::halfPi);
    
    g.drawLine(startX, startY, endX, endY, lineThickness);
    
    // Add small dot at end of indicator line for better visibility
    float dotSize = 4.0f;
    g.fillEllipse(endX - dotSize/2, endY - dotSize/2, dotSize, dotSize);
    
    // Add light reflection effect (small white arc at top)
    g.setColour(juce::Colours::white.withAlpha(0.4f));
    float reflectionAngle = juce::MathConstants<float>::pi * 0.7f;
    float reflectionArc = juce::MathConstants<float>::pi * 0.6f;
    
    juce::Path reflectionPath;
    reflectionPath.addArc(centerX - radius * 0.8f, centerY - radius * 0.8f, 
                         radius * 1.6f, radius * 1.6f, 
                         reflectionAngle, reflectionAngle + reflectionArc, true);
    g.strokePath(reflectionPath, juce::PathStrokeType(2.0f));
}

juce::Font DBX160AudioProcessorEditor::DBX160LookAndFeel::getTextButtonFont(juce::TextButton& button, int buttonHeight)
{
    return juce::Font("Arial", 12.0f, juce::Font::bold);
}

void DBX160AudioProcessorEditor::DBX160LookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button, 
                                                                        const juce::Colour& backgroundColour, 
                                                                        bool shouldDrawButtonAsHighlighted, 
                                                                        bool shouldDrawButtonAsDown)
{
    auto bounds = button.getLocalBounds().toFloat();
    
    // If this is one of our LED buttons
    if (button.getComponentID() == "belowLed" || button.getComponentID() == "aboveLed")
    {
        // Create a nice 3D LED effect
        float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        auto center = bounds.getCentre();
        
        // Draw outer ring
        g.setColour(juce::Colours::darkgrey);
        g.fillEllipse(center.x - radius, center.y - radius, radius * 2.0f, radius * 2.0f);
        
        // Draw inner LED (on or off)
        float innerRadius = radius * 0.8f;
        juce::Colour ledColor;
        
        if (button.getToggleState())
        {
            // LED is ON - use bright color with gradient for realistic glow
            if (button.getComponentID() == "belowLed")
                ledColor = juce::Colours::yellow;
            else
                ledColor = juce::Colours::red;
                
            // Create a radial gradient for glowing effect
            juce::ColourGradient gradient(ledColor, center.x, center.y, 
                                         ledColor.withAlpha(0.7f), center.x + innerRadius, center.y + innerRadius, true);
            g.setGradientFill(gradient);
        }
        else
        {
            // LED is OFF - use darker version
            if (button.getComponentID() == "belowLed")
                ledColor = juce::Colours::yellow.withBrightness(0.2f);
            else
                ledColor = juce::Colours::red.withBrightness(0.2f);
                
            g.setColour(ledColor);
        }
        
        g.fillEllipse(center.x - innerRadius, center.y - innerRadius, innerRadius * 2.0f, innerRadius * 2.0f);
        
        // Add highlight reflection
        if (button.getToggleState())
        {
            g.setColour(juce::Colours::white.withAlpha(0.4f));
            float highlightRadius = innerRadius * 0.5f;
            g.fillEllipse(center.x - highlightRadius, center.y - highlightRadius, 
                        highlightRadius * 1.5f, highlightRadius * 1.5f);
        }
        
        return;
    }
    
    // Default button drawing for other buttons
    juce::LookAndFeel_V4::drawButtonBackground(g, button, backgroundColour, 
                                             shouldDrawButtonAsHighlighted, 
                                             shouldDrawButtonAsDown);
}

//==============================================================================
DBX160AudioProcessorEditor::VUMeter::VUMeter()
{
    // Now using direct drawing instead of images
    setComponentID("VUMeter");
}

void DBX160AudioProcessorEditor::VUMeter::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    
    // Draw meter background with professional metallic look
    g.setColour(juce::Colour(50, 50, 55)); // Dark metallic background
    g.fillRoundedRectangle(bounds, 8.0f);
    
    // Create inset effect for meter panel
    auto innerBounds = bounds.reduced(2);
    
    // Create brushed metal effect for VU meter
    juce::ColourGradient metalGradient(juce::Colour(180, 180, 185), bounds.getX(), bounds.getY(),
                                     juce::Colour(150, 150, 155), bounds.getX(), bounds.getY() + bounds.getHeight(), false);
    g.setGradientFill(metalGradient);
    g.fillRoundedRectangle(innerBounds, 6.0f);
    
    // Add glass effect with gradient for a premium look
    juce::ColourGradient glassGradient(juce::Colours::white.withAlpha(0.4f), bounds.getX(), bounds.getY(),
                                     juce::Colours::white.withAlpha(0.1f), bounds.getX(), bounds.getY() + bounds.getHeight() * 0.5f, false);
    g.setGradientFill(glassGradient);
    g.fillRoundedRectangle(innerBounds, 6.0f);
    
    // Draw meter border - outer shadow for 3D effect
    g.setColour(juce::Colours::black.withAlpha(0.5f));
    g.drawRoundedRectangle(bounds, 8.0f, 2.0f);
    
    // Inner highlight
    g.setColour(juce::Colours::white.withAlpha(0.3f));
    g.drawRoundedRectangle(innerBounds, 6.0f, 1.0f);
    
    // Draw scale markings - increase top margin to make room for text
    float meterWidth = bounds.getWidth();
    float meterHeight = bounds.getHeight() * 0.5f; // Reduced height to make more room for labels
    float meterY = bounds.getCentreY() - (meterHeight / 2.0f) + 10.0f; // Moved down by 10px
    
    // Draw scale markings with more space for text
    g.setFont(juce::Font("Arial", 12.0f, juce::Font::bold));
    
    // Draw major scale marks at 0, 4, 8, 12, 16, 20
    int scalePoints[] = {0, 4, 8, 12, 16, 20};
    int numPoints = 6;
    
    // Increase the width of the text area to prevent clipping
    int textWidth = 40;
    
    for (int i = 0; i < numPoints; i++)
    {
        int db = scalePoints[i];
        float xPos = bounds.getX() + (float)i / (numPoints - 1) * meterWidth;
        
        // Draw scale background for better visibility
        if (i > 0) // Skip the first marker (0 dB)
        {
            // Color gradient from yellow to red based on reduction amount
            juce::Colour markerColor;
            if (i <= 2) // 4-8 dB - yellow
                markerColor = juce::Colours::yellow.withAlpha(0.2f);
            else if (i <= 4) // 12-16 dB - orange
                markerColor = juce::Colours::orange.withAlpha(0.2f);
            else // 20+ dB - red
                markerColor = juce::Colours::red.withAlpha(0.2f);
                
            // Draw colored zone background
            float prevXPos = bounds.getX() + (float)(i-1) / (numPoints - 1) * meterWidth;
            g.setColour(markerColor);
            g.fillRect(prevXPos, meterY, xPos - prevXPos, meterHeight);
        }
        
        // Draw tick mark
        g.setColour(juce::Colours::black);
        g.drawLine(xPos, meterY - 8.0f, xPos, meterY + 8.0f, 2.0f);
        
        // Draw label with better visibility and ensure it's not clipped
        g.setColour(juce::Colours::white);
                          // Create background for text to make it stand out, positioned higher to avoid clipping
         juce::Rectangle<float> textRect(xPos - textWidth/2, meterY - 30.0f, textWidth, 20);
        g.setColour(juce::Colours::black.withAlpha(0.7f));
        g.fillRoundedRectangle(textRect, 3.0f);
        
        // Draw text with white color for better contrast
        g.setColour(juce::Colours::white);
        g.drawText(juce::String(db), textRect, juce::Justification::centred);
    }
    
    // Removed duplicate "GAIN REDUCTION" label from inside the meter
    
    // Draw "dB" label at the left side with better styling
    juce::Rectangle<float> dbLabelArea(bounds.getX(), meterY - 25.0f, 25, 20);
    g.setColour(juce::Colours::black.withAlpha(0.5f));
    g.fillRoundedRectangle(dbLabelArea, 3.0f);
    
    g.setColour(juce::Colours::white);
    g.setFont(juce::Font("Arial", 12.0f, juce::Font::bold));
    g.drawText("dB", dbLabelArea.reduced(1), juce::Justification::centred);
    
    // Calculate needle position based on gain reduction value
    // Map value from 0dB to -20dB to the VU meter scale
    const float minDb = 0.0f;
    const float maxDb = 20.0f;
    
    // Make sure we have a positive value for display (gain reduction is reported as negative)
    float displayValue = std::abs(value);
    float clampedValue = juce::jlimit(minDb, maxDb, displayValue);
    
    // Map dB value to horizontal position (0 = left edge, 1.0 = right edge of meter)
    float normalizedPosition = clampedValue / maxDb;
    
    // Calculate the needle position
    float needleX = bounds.getX() + normalizedPosition * meterWidth;
    
    // Draw an enhanced needle with professional style
    float needleWidth = 3.0f;
    
    // Create shadow effect for 3D appearance
    g.setColour(juce::Colours::black.withAlpha(0.5f));
    g.fillRoundedRectangle(needleX - (needleWidth / 2.0f) + 1.5f, meterY - 10.0f, 
                          needleWidth, meterHeight + 20.0f, 1.5f);
    
    // Draw needle with gradient for metallic look
    juce::ColourGradient needleGradient(juce::Colours::red.brighter(0.2f), needleX, meterY,
                                       juce::Colours::red.darker(0.3f), needleX + needleWidth, meterY, false);
    g.setGradientFill(needleGradient);
    g.fillRoundedRectangle(needleX - (needleWidth / 2.0f), meterY - 10.0f, 
                          needleWidth, meterHeight + 20.0f, 1.5f);
    
    // Add highlight to needle
    g.setColour(juce::Colours::white.withAlpha(0.4f));
    g.fillRoundedRectangle(needleX - (needleWidth / 2.0f), meterY - 10.0f, 
                          needleWidth/2, meterHeight + 20.0f, 1.0f);
                          
    // Draw needle cap at the base
    float capSize = 8.0f;
    g.setColour(juce::Colours::silver.darker(0.2f));
    g.fillEllipse(needleX - capSize/2, meterY + meterHeight + 10.0f - capSize/2, capSize, capSize);
}

//==============================================================================
DBX160AudioProcessorEditor::DBX160AudioProcessorEditor (DBX160AudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p),
      thresholdAttachment(p.getState(), "threshold", thresholdKnob),
      compressionAttachment(p.getState(), "compression", compressionKnob),
      outputGainAttachment(p.getState(), "outputGain", outputGainKnob),
      mixAttachment(p.getState(), "mix", mixKnob)
{
    // Create background image from our embedded binary data
    backgroundImage = juce::ImageCache::getFromMemory(BinaryData::dbx160_background_png, 
                                                    BinaryData::dbx160_background_pngSize);
    
    // Create fallback image if loading fails
    if (backgroundImage.isNull())
    {
        backgroundImage = juce::Image(juce::Image::RGB, 600, 240, true);
        juce::Graphics g(backgroundImage);
        g.fillAll(juce::Colours::black);
        g.setColour(juce::Colours::white);
        g.setFont(20.0f);
        g.drawText("dbx 160 Compressor", backgroundImage.getBounds().toFloat().withHeight(40.0f), juce::Justification::centred);
    }

    // Set up and add all knobs
    thresholdKnob.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    thresholdKnob.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 100, 25); // Wider text box
    thresholdKnob.setLookAndFeel(&dbxLookAndFeel);
    thresholdKnob.setName("thresholdKnob");
    thresholdKnob.setTextValueSuffix(" V");
    thresholdKnob.setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
    thresholdKnob.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::darkgrey);
    thresholdKnob.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::black.brighter(0.1f));
    
    // For better readability, we'll just make sure the text box is big enough
    // and use the standard display format
    
    addAndMakeVisible(thresholdKnob);
    
    compressionKnob.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    compressionKnob.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 100, 25); // Wider text box
    compressionKnob.setLookAndFeel(&dbxLookAndFeel);
    compressionKnob.setName("compressionKnob");
    compressionKnob.setTextValueSuffix(":1");
    compressionKnob.setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
    compressionKnob.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::darkgrey);
    compressionKnob.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::black.brighter(0.1f));
    addAndMakeVisible(compressionKnob);
    
    outputGainKnob.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    outputGainKnob.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 100, 25); // Wider text box
    outputGainKnob.setLookAndFeel(&dbxLookAndFeel);
    outputGainKnob.setName("outputGainKnob");
    outputGainKnob.setTextValueSuffix(" dB");
    outputGainKnob.setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
    outputGainKnob.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::darkgrey);
    outputGainKnob.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::black.brighter(0.1f));
    addAndMakeVisible(outputGainKnob);
    
    mixKnob.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    mixKnob.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 100, 25); // Wider text box
    mixKnob.setLookAndFeel(&dbxLookAndFeel);
    mixKnob.setName("mixKnob");
    mixKnob.setTextValueSuffix(" %");
    mixKnob.setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
    mixKnob.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::darkgrey);
    mixKnob.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::black.brighter(0.1f));
    addAndMakeVisible(mixKnob);
    
    // Ensure all knobs refresh their appearance
    thresholdKnob.lookAndFeelChanged();
    compressionKnob.lookAndFeelChanged();
    outputGainKnob.lookAndFeelChanged();
    mixKnob.lookAndFeelChanged();
    
    // Create and set up labels
    thresholdLabel = std::make_unique<juce::Label>("thresholdLabel", "THRESHOLD (10mV-3V)");
    thresholdLabel->setFont(juce::Font(14.0f, juce::Font::bold));
    thresholdLabel->setJustificationType(juce::Justification::centred);
    thresholdLabel->setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(thresholdLabel.get());
    
    compressionLabel = std::make_unique<juce::Label>("compressionLabel", "RATIO");
    compressionLabel->setFont(juce::Font(14.0f, juce::Font::bold));
    compressionLabel->setJustificationType(juce::Justification::centred);
    compressionLabel->setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(compressionLabel.get());
    
    outputLabel = std::make_unique<juce::Label>("outputLabel", "OUTPUT");
    outputLabel->setFont(juce::Font(14.0f, juce::Font::bold));
    outputLabel->setJustificationType(juce::Justification::centred);
    outputLabel->setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(outputLabel.get());
    
    // Add mix label
    mixLabel = std::make_unique<juce::Label>("mixLabel", "MIX");
    mixLabel->setFont(juce::Font(14.0f, juce::Font::bold));
    mixLabel->setJustificationType(juce::Justification::centred);
    mixLabel->setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(mixLabel.get());
    
    // LED indicators
    belowLed.setButtonText("");
    belowLed.setClickingTogglesState(false);
    belowLed.setColour(juce::TextButton::buttonColourId, juce::Colours::black);
    belowLed.setColour(juce::TextButton::buttonOnColourId, juce::Colours::yellow);
    belowLed.setEnabled(false);
    belowLed.setComponentID("belowLed");
    belowLed.setLookAndFeel(&dbxLookAndFeel);
    addAndMakeVisible(belowLed);
    
    belowLabel = std::make_unique<juce::Label>("belowLabel", "BELOW");
    belowLabel->setFont(juce::Font(12.0f, juce::Font::bold));
    belowLabel->setJustificationType(juce::Justification::centred);
    belowLabel->setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(belowLabel.get());
    
    aboveLed.setButtonText("");
    aboveLed.setClickingTogglesState(false);
    aboveLed.setColour(juce::TextButton::buttonColourId, juce::Colours::black);
    aboveLed.setColour(juce::TextButton::buttonOnColourId, juce::Colours::red);
    aboveLed.setEnabled(false);
    aboveLed.setComponentID("aboveLed");
    aboveLed.setLookAndFeel(&dbxLookAndFeel);
    addAndMakeVisible(aboveLed);
    
    aboveLabel = std::make_unique<juce::Label>("aboveLabel", "ABOVE");
    aboveLabel->setFont(juce::Font(12.0f, juce::Font::bold));
    aboveLabel->setJustificationType(juce::Justification::centred);
    aboveLabel->setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(aboveLabel.get());
    
    // VU Meter title
    meterLabel = std::make_unique<juce::Label>("meterLabel", "GAIN REDUCTION");
    meterLabel->setFont(juce::Font(14.0f, juce::Font::bold));
    meterLabel->setJustificationType(juce::Justification::centred);
    meterLabel->setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(meterLabel.get());
    
    // VU Meter
    addAndMakeVisible(vuMeter);
    
    // Add title label
    titleLabel = std::make_unique<juce::Label>("titleLabel", "dbx 160 COMPRESSOR");
    titleLabel->setFont(juce::Font(24.0f, juce::Font::bold));
    titleLabel->setJustificationType(juce::Justification::centred);
    titleLabel->setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(titleLabel.get());
    
    // Set fixed size with updated dimensions - wider and taller for better spacing
    setSize (950, 280); // Increased size for better control spacing and readability
    
    // Start timer for VU meter updates
    startTimerHz(24); // Update at 24Hz
    
    // Force a repaint to ensure all UI elements are properly displayed
    forceRepaint();
}

DBX160AudioProcessorEditor::~DBX160AudioProcessorEditor()
{
    thresholdKnob.setLookAndFeel(nullptr);
    compressionKnob.setLookAndFeel(nullptr);
    outputGainKnob.setLookAndFeel(nullptr);
    mixKnob.setLookAndFeel(nullptr);
    belowLed.setLookAndFeel(nullptr);
    aboveLed.setLookAndFeel(nullptr);
    stopTimer();
}

//==============================================================================
void DBX160AudioProcessorEditor::paint(juce::Graphics& g)
{
    // Draw main background (dark charcoal)
    g.fillAll(juce::Colours::black.brighter(0.1f));
    
    // Draw professional-looking panel
    auto bounds = getLocalBounds().reduced(4);
    
    // Create brushed metal effect for the main panel
    juce::Image brushedMetal(juce::Image::RGB, bounds.getWidth(), bounds.getHeight(), true);
    juce::Graphics mg(brushedMetal);
    
    // Fill with base dark gunmetal color
    mg.fillAll(juce::Colour(40, 40, 45));
    
    // Create brushed metal effect with diagonal lines
    mg.setColour(juce::Colours::lightgrey.withAlpha(0.07f));
    
    // Draw subtle diagonal lines for brushed effect
    int numLines = 800;
    float lineSpacing = static_cast<float>(bounds.getWidth() + bounds.getHeight()) / numLines;
    
    for (int i = 0; i < numLines; i++)
    {
        float y1 = i * lineSpacing;
        float x2 = i * lineSpacing;
        
        // Randomize line positions slightly for more natural look
        y1 += (std::rand() % 3) - 1.0f; 
        x2 += (std::rand() % 3) - 1.0f;
        
        mg.drawLine(0, y1, x2, 0, 0.5f);
    }
    
    // Apply slight vignette effect (darker at edges)
    float centerX = brushedMetal.getWidth() / 2.0f;
    float centerY = brushedMetal.getHeight() / 2.0f;
    float maxDistance = std::sqrt(centerX * centerX + centerY * centerY);
    
    for (int y = 0; y < brushedMetal.getHeight(); y++) 
    {
        for (int x = 0; x < brushedMetal.getWidth(); x++) 
        {
            float distanceFromCenter = std::sqrt(std::pow(x - centerX, 2) + std::pow(y - centerY, 2));
            float darknessFactor = 0.2f * (distanceFromCenter / maxDistance);
            
            juce::Colour pixelColor = brushedMetal.getPixelAt(x, y);
            brushedMetal.setPixelAt(x, y, pixelColor.darker(darknessFactor));
        }
    }
    
    // Draw the brushed metal panel
    g.drawImageAt(brushedMetal, bounds.getX(), bounds.getY());
    
    // Draw beveled edge to give 3D appearance
    g.setColour(juce::Colours::darkgrey.darker(0.3f));
    g.drawRoundedRectangle(bounds.toFloat(), 8.0f, 2.0f);
    
    // Inner highlight
    auto innerBounds = bounds.reduced(2);
    g.setColour(juce::Colours::white.withAlpha(0.1f));
    g.drawRoundedRectangle(innerBounds.toFloat(), 7.0f, 1.0f);
    
    // Draw subtle highlight at top of panel for 3D effect
    juce::Path highlight;
    highlight.addRoundedRectangle(bounds.getX() + 2, bounds.getY() + 2, 
                                 bounds.getWidth() - 4, 15, 
                                 7.0f, 7.0f, true, true, false, false);
                                 
    g.setColour(juce::Colours::white.withAlpha(0.05f));
    g.fillPath(highlight);
}

void DBX160AudioProcessorEditor::resized()
{
    // Create an evenly spaced layout
    auto bounds = getLocalBounds().reduced(10);
    
    // Title at the top
    titleLabel->setBounds(bounds.getX(), bounds.getY(), bounds.getWidth(), 30);
    
    // Main content area below title
    auto contentArea = bounds.withTrimmedTop(40);
    
    // Control sizes
    int knobSize = 80; // Increased for better visibility
    int labelHeight = 20;
    int ledSize = 20;
    int vuMeterWidth = contentArea.getWidth() * 0.25f; // 25% of content width
    int vuMeterHeight = 70; // Increased from 60 for better visibility
    
    // Calculate horizontal spacing - we have 5 elements (4 knobs + VU meter)
    int elementWidth = knobSize + 70; // Increased for better spacing of scale labels
    int totalElementsWidth = (elementWidth * 4) + vuMeterWidth;
    int horizontalGap = (contentArea.getWidth() - totalElementsWidth) / 6; // 6 gaps (between edges and elements)
    
    // Top row vertical positions
    int controlY = contentArea.getY() + 20; // Increased from 10 for more vertical space
    int labelY = controlY - labelHeight - 10; // Increased spacing from 5 to 10
    int knobYOffset = labelHeight + 10; // Increased from 5 to 10 for better vertical spacing
    
    // Horizontal positions
    int x1 = contentArea.getX() + horizontalGap;
    int x2 = x1 + elementWidth + horizontalGap;
    int x3 = x2 + elementWidth + horizontalGap;
    int x4 = x3 + elementWidth + horizontalGap;
    int x5 = x4 + elementWidth + horizontalGap;
    
    // Position labels and knobs
    // Threshold section
    thresholdLabel->setBounds(x1, labelY, elementWidth, labelHeight);
    thresholdKnob.setBounds(x1 + (elementWidth - knobSize)/2, controlY + knobYOffset, knobSize, knobSize + 30); // Added extra height for text box
    
    // Position the LEDs next to the threshold knob
    belowLed.setBounds(x1 - ledSize/2, thresholdKnob.getY() + knobSize/2 - ledSize/2, ledSize, ledSize);
    belowLabel->setBounds(belowLed.getX() - 10, belowLed.getY() - labelHeight - 2, ledSize + 20, labelHeight);
    
    aboveLed.setBounds(x1 + elementWidth + ledSize/2, thresholdKnob.getY() + knobSize/2 - ledSize/2, ledSize, ledSize);
    aboveLabel->setBounds(aboveLed.getX() - 10, aboveLed.getY() - labelHeight - 2, ledSize + 20, labelHeight);
    
    // Ratio section
    compressionLabel->setBounds(x2, labelY, elementWidth, labelHeight);
    compressionKnob.setBounds(x2 + (elementWidth - knobSize)/2, controlY + knobYOffset, knobSize, knobSize + 30); // Added extra height for text box
    
    // Output section
    outputLabel->setBounds(x3, labelY, elementWidth, labelHeight);
    outputGainKnob.setBounds(x3 + (elementWidth - knobSize)/2, controlY + knobYOffset, knobSize, knobSize + 30); // Added extra height for text box
    
    // Mix section
    mixLabel->setBounds(x4, labelY, elementWidth, labelHeight);
    mixKnob.setBounds(x4 + (elementWidth - knobSize)/2, controlY + knobYOffset, knobSize, knobSize + 30); // Added extra height for text box
    
    // VU meter section - center it vertically
    meterLabel->setBounds(x5, labelY, vuMeterWidth, labelHeight);
    vuMeter.setBounds(x5, controlY + knobYOffset, vuMeterWidth, vuMeterHeight);
}

// Add a method to force UI refresh
void DBX160AudioProcessorEditor::forceRepaint()
{
    // Make sure all UI components repaint themselves
    thresholdKnob.lookAndFeelChanged();
    compressionKnob.lookAndFeelChanged();
    outputGainKnob.lookAndFeelChanged();
    mixKnob.lookAndFeelChanged();
    belowLed.repaint();
    aboveLed.repaint();
    vuMeter.repaint();
    
    // Force repaint of the entire editor
    repaint();
}

void DBX160AudioProcessorEditor::timerCallback()
{
    // Get input level and threshold information from processor
    float inputLevel = audioProcessor.getInputLevel();
    
    // Update LEDs based on input level compared to threshold
    belowLed.setToggleState(audioProcessor.isBelowThreshold(), juce::dontSendNotification);
    aboveLed.setToggleState(audioProcessor.isAboveThreshold(), juce::dontSendNotification);
    
    // Update VU meter with gain reduction value from processor
    // Get the gain reduction value in dB (negative value)
    float gainReduction = audioProcessor.getGainReduction();
    
    // Pass the value directly to the meter - it will handle the display conversion
    vuMeter.setValue(gainReduction);
    
    // Update VU meter
    repaint();
    
    // Force a complete UI refresh every few seconds
    static int refreshCounter = 0;
    if (++refreshCounter >= 48) { // Force refresh every 2 seconds (at 24Hz)
        forceRepaint();
        refreshCounter = 0;
    }
}
