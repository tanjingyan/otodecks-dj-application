#pragma once

#include "../JuceLibraryCode/JuceHeader.h"
#include "DJAudioPlayer.h"
#include "WaveformDisplay.h"
#include "TurntableComponent.h"

class DeckGUI : public Component,
    public Button::Listener,
    public Slider::Listener,
    public FileDragAndDropTarget,
    public Timer
{
public:
    DeckGUI(DJAudioPlayer* player,
        AudioFormatManager& formatManagerToUse,
        AudioThumbnailCache& cacheToUse);
    ~DeckGUI();

    void paint(Graphics&) override;
    void resized() override;

    void buttonClicked(Button*) override;

    void sliderValueChanged(Slider* slider) override;

    bool isInterestedInFileDrag(const StringArray& files) override;
    void filesDropped(const StringArray& files, int x, int y) override;

    void timerCallback() override;

    // Add a callback function type for recording completion
    using RecordingCompletedCallback = std::function<void(const File&)>;

    // Set a callback to be notified when recording completes
    void setRecordingCompletedCallback(RecordingCompletedCallback callback)
    {
        recordingCompletedCallback = callback;
    }

    WaveformDisplay& getWaveformDisplay() { return waveformDisplay; }
    void updateWaveformWithRecordedFile();
    void setTrackTitle(const String& title)
    {
        trackTitleLabel.setText(title, dontSendNotification);
    }

private:

    ImageButton playButton;
    ImageButton stopButton;
    ImageButton recordButton;
    TextButton loadButton{ "LOAD" };

    Slider volSlider;
    Slider speedSlider;
    Slider posSlider;

    FileChooser fChooser{ "Select a file..." };

    WaveformDisplay waveformDisplay;

    DJAudioPlayer* player;
    bool isRecording = false; // Tracks recording state

    File recordedFile; // Stores the recorded file

    // Store the callback
    RecordingCompletedCallback recordingCompletedCallback;

    bool isRightDeck;

    TurntableComponent turntable;

    juce::Label waveformLabel;

    bool isFlickering = false; // Track flickering state

    Label trackTitleLabel;

    TextButton speedButton{ "SPEED" };

    Label trackTimeLabel;

    Label volLabel;
    Label speedLabel;
    Label posLabel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DeckGUI)
};