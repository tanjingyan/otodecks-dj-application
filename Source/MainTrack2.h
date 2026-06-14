#pragma once

#include <JuceHeader.h>
#include "DJAudioPlayer.h"

// Same codes as MainTrack files

class MainTrack; 

class MainTrack2 : public juce::Component,
    public Timer,
    public MouseListener
{
public:
    MainTrack2(AudioFormatManager& formatManagerToUse);
    ~MainTrack2() override;

    void paint(juce::Graphics&) override;
    void resized() override;

    void loadAudioFile(const juce::File& audioFile);

    // Get pointer to the player for adding to mixer
    DJAudioPlayer* getPlayer() { return &player; }
    void setSyncedTrack(MainTrack* track) { syncedTrack = track; }

    void timerCallback() override;

    void mouseDown(const MouseEvent& event) override;
    void mouseDrag(const MouseEvent& event) override;
    void setPositionFromMouse(const MouseEvent& event);
    bool hasLoadedTrack() { return !recordedTracks.empty(); }
    void mouseMove(const MouseEvent& event) override;
    void mouseEnter(const MouseEvent& event) override;

private:
    juce::AudioFormatManager& formatManager;
    juce::AudioThumbnailCache thumbnailCache;
    juce::AudioThumbnail thumbnail;

    DJAudioPlayer player;
    juce::File loadedFile;
    double position;
    MainTrack* syncedTrack = nullptr;
    std::vector<juce::File> recordedTracks;

    int currentTrackIndex = 0;  // Tracks which recorded file is playing
    void playNextTrack();

    MixerAudioSource mixerSource;  // Mixer to play multiple tracks
    std::vector<std::unique_ptr<DJAudioPlayer>> players;  // Multiple players for multiple tracks

    int mouseXPosition = 0;

    int selectedTrackIndex = -1; // -1 means no track selected

    void deleteSelectedTrack();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainTrack2)
};