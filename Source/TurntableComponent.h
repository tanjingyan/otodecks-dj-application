// TurntableComponent.h
#pragma once

#include <JuceHeader.h>

class TurntableComponent : public juce::Component,
    public juce::Timer,
    private juce::AudioSource
{
public:
    TurntableComponent();
    ~TurntableComponent() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void setRotationSpeed(double speed);
    void setPlaying(bool isPlaying);

    // Timer callback
    void timerCallback() override;

    // Callback function for slider value changes
    std::function<void(double)> onSliderValueChanged;

    // Audio callbacks (from AudioSource)
    void prepareToPlay(int samplesPerBlockExpected, double sampleRate) override;
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill) override;
    void releaseResources() override;

private:

    float calculateAngularVelocity(float currentAngle, float previousAngle);
    bool isPointNearScratchControl(const juce::Point<float>& point);

    juce::Image turntableImage;
    juce::Image vinylImage;

    double sliderValue;
    bool isDragging;
    bool playing;
    double rotationAngle;
    double currentSpeed;

    // For direction detection
    float previousAngle;
    float currentMouseAngle;
    bool isAntiClockwise;
    float angularVelocity;

    // For scratch control slider
    float scratchControlValue;
    bool isDraggingScratchControl;
    float scratchIntensity;
    juce::Colour scratchControlColor;

    // Audio components
    std::unique_ptr<juce::AudioFormatReaderSource> scratchSource;
    std::unique_ptr<juce::AudioFormatReader> scratchReader;
    juce::AudioTransportSource transportSource;
    juce::AudioFormatManager formatManager;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TurntableComponent)
};