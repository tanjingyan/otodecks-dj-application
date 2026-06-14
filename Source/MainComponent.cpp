#include "MainComponent.h"

//==============================================================================
MainComponent::MainComponent()
{
    setSize(1500, 1000);

    if (RuntimePermissions::isRequired(RuntimePermissions::recordAudio)
        && !RuntimePermissions::isGranted(RuntimePermissions::recordAudio))
    {
        RuntimePermissions::request(RuntimePermissions::recordAudio,
            [&](bool granted) { if (granted)  setAudioChannels(2, 2); });
    }
    else
    {
        // Specify the number of input and output channels that we want to open
        setAudioChannels(0, 2);
    }

    addAndMakeVisible(deckGUI1);
    addAndMakeVisible(deckGUI2);
    addAndMakeVisible(playlistComponent);
    addAndMakeVisible(mainTrack);
    addAndMakeVisible(mainTrack2);

    mainTrack.setSyncedTrack(&mainTrack2);
    mainTrack2.setSyncedTrack(&mainTrack);

    addAndMakeVisible(combinedPlayButton);
    addAndMakeVisible(combinedStopButton);

    // Add and set up the main track play button
    addAndMakeVisible(mainTrackPlayButton);
    mainTrackPlayButton.addListener(this);

    combinedPlayButton.addListener(this);
    combinedStopButton.addListener(this);

    // For the combined play button
    combinedPlayButton.setColour(TextButton::buttonColourId, Colour::fromRGB(40, 40, 40));
    combinedPlayButton.setColour(TextButton::textColourOnId, Colours::white);

    // For the combined stop button
    combinedStopButton.setColour(TextButton::buttonColourId, Colour::fromRGB(40, 40, 40));
    combinedStopButton.setColour(TextButton::textColourOnId, Colours::white);

    deckGUI1.getWaveformDisplay().setWaveformColor(Colours::orange); 
    deckGUI2.getWaveformDisplay().setWaveformColor(Colours::red);     

    // Connect DeckGUI1's recording completion to MainTrack
    deckGUI1.setRecordingCompletedCallback([this](const File& recordedFile) {
        // Update MainTrack with the recorded file
        mainTrack.loadAudioFile(recordedFile);
        std::cout << "MainTrack updated with recorded file: " << recordedFile.getFullPathName() << std::endl;
        });

    // Connect DeckGUI2's recording completion to MainTrack2
    deckGUI2.setRecordingCompletedCallback([this](const File& recordedFile) {
        mainTrack2.loadAudioFile(recordedFile);
        std::cout << "MainTrack2 updated with recorded file: " << recordedFile.getFullPathName() << std::endl;
        });


    playlistComponent.setLoadToDeck1Callback([this](const URL& url, const String& title) {
        // Load the track
        player1.loadURL(url);

        // Update the waveform display
        deckGUI1.getWaveformDisplay().loadURL(url);

        // Set the track title
        deckGUI1.setTrackTitle(title);
        });

    playlistComponent.setLoadToDeck2Callback([this](const URL& url, const String& title) {
        // Load the track
        player2.loadURL(url);

        // Update the waveform display  
        deckGUI2.getWaveformDisplay().loadURL(url);

        // Set the track title
        deckGUI2.setTrackTitle(title);
        });

    formatManager.registerBasicFormats();
}

MainComponent::~MainComponent()
{
    // Remove sources from mixer before shutting down
    mixerSource.removeAllInputs();

    // This shuts down the audio device and clears the audio source.
    shutdownAudio();

}

void MainComponent::getNextAudioBlock(const AudioSourceChannelInfo& bufferToFill)
{
    mixerSource.getNextAudioBlock(bufferToFill);
}

void MainComponent::prepareToPlay(int samplesPerBlockExpected, double sampleRate)
{
    player1.prepareToPlay(samplesPerBlockExpected, sampleRate);
    player2.prepareToPlay(samplesPerBlockExpected, sampleRate);
    mainTrack.getPlayer()->prepareToPlay(samplesPerBlockExpected, sampleRate);
    mainTrack2.getPlayer()->prepareToPlay(samplesPerBlockExpected, sampleRate);
    playlistComponent.getPlayer()->prepareToPlay(samplesPerBlockExpected, sampleRate);

    mixerSource.prepareToPlay(samplesPerBlockExpected, sampleRate);

    mixerSource.addInputSource(&player1, false);
    mixerSource.addInputSource(&player2, false);
    mixerSource.addInputSource(mainTrack.getPlayer(), false);
    mixerSource.addInputSource(mainTrack2.getPlayer(), false);
    mixerSource.addInputSource(playlistComponent.getPlayer(), false);
}

// Update releaseResources to include the playlist's player:
void MainComponent::releaseResources()
{
    player1.releaseResources();
    player2.releaseResources();
    mainTrack.getPlayer()->releaseResources();
    mainTrack2.getPlayer()->releaseResources();
    playlistComponent.getPlayer()->releaseResources();
    mixerSource.releaseResources();
}

void MainComponent::paint(Graphics& g)
{

    g.fillAll(Colours::black);

    g.setColour(Colours::white);
    g.setFont(14.0f);

    g.drawText("PlaylistComponent", getLocalBounds(), Justification::centred, true);
    g.drawText("Main Track", getLocalBounds(), Justification::centred, true);
    g.drawText("Main Track 2", getLocalBounds(), Justification::centred, true);
}

void MainComponent::resized()
{
    int totalHeight = getHeight();
    int trackHeight = totalHeight / 10;
    int buttonHeight = 30;
    int mainTrackHeight = trackHeight * 1.5;
    int mainTrackHeight2 = trackHeight * 1.5;

    // Keep mainTrack at the same position 
    mainTrack.setBounds(0, 30, getWidth(), mainTrackHeight);

    // Move mainTrack2
    mainTrack2.setBounds(0, trackHeight + 80, getWidth(), mainTrackHeight);

    // Position combined controls between the tracks 
    combinedPlayButton.setBounds(0,0 , getWidth() / 2, buttonHeight);
    combinedStopButton.setBounds(getWidth() / 2, 0, getWidth() / 2, buttonHeight);

    // Move DeckGUI container 
    int deckYOffset = trackHeight * 2 + 110;

    // Maintain deckGUI height adjustment
    int deckHeight = (totalHeight - deckYOffset) / 2 ;

    // Updated positions for decks and playlist 
    deckGUI1.setBounds(0, deckYOffset, getWidth() / 2, deckHeight +80);
    deckGUI2.setBounds(getWidth() / 2, deckYOffset, getWidth() / 2, deckHeight + 80);
    playlistComponent.setBounds(0, deckYOffset + deckHeight + 80, getWidth(), (totalHeight - deckYOffset) / 2);

}

void MainComponent::buttonClicked(Button* button)
{
    if (button == &combinedPlayButton)
    {
        mainTrack.getPlayer()->start();
        mainTrack2.getPlayer()->start();
    }
    else if (button == &combinedStopButton)
    {
        mainTrack.getPlayer()->stop();
        mainTrack2.getPlayer()->stop();
    }
}
