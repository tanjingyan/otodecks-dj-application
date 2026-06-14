#pragma once

#include "../JuceLibraryCode/JuceHeader.h"
#include "DJAudioPlayer.h"
#include "DeckGUI.h"
#include "PlaylistComponent.h"
#include "MainTrack.h"
#include "MainTrack2.h"

class MainComponent : public AudioAppComponent,
    public Button::Listener 
{
public:

    MainComponent();
    ~MainComponent();

    void prepareToPlay(int samplesPerBlockExpected, double sampleRate) override;
    void getNextAudioBlock(const AudioSourceChannelInfo& bufferToFill) override;
    void releaseResources() override;

    void paint(Graphics& g) override;
    void resized() override;
    void buttonClicked(Button* button) override;

private:

    AudioFormatManager formatManager;
    AudioThumbnailCache thumbCache{ 100 };

    DJAudioPlayer player1{ formatManager };
    DeckGUI deckGUI1{ &player1, formatManager, thumbCache };

    DJAudioPlayer player2{ formatManager };
    DeckGUI deckGUI2{ &player2, formatManager, thumbCache };

    MixerAudioSource mixerSource;

    PlaylistComponent playlistComponent{ formatManager }; 

    MainTrack mainTrack{ formatManager };
    MainTrack2 mainTrack2{ formatManager };

    TextButton combinedPlayButton{ "PLAY BOTH TRACKS" };
    TextButton combinedStopButton{ "STOP BOTH TRACKS" };

    juce::TextButton mainTrackPlayButton{ "Play MainTrack" };
    juce::Label playBothLabel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};