#include "../JuceLibraryCode/JuceHeader.h"
#include "DeckGUI.h"
#include <ctime>

//==============================================================================

DeckGUI::DeckGUI(DJAudioPlayer* _player,
    AudioFormatManager& formatManagerToUse,
    AudioThumbnailCache& cacheToUse
) : player(_player),
waveformDisplay(formatManagerToUse, cacheToUse),
isRecording(false) // Initialize recording state
{
    addAndMakeVisible(playButton);
    addAndMakeVisible(stopButton);
    addAndMakeVisible(recordButton);
    addAndMakeVisible(loadButton);

    addAndMakeVisible(volSlider);
    addAndMakeVisible(speedSlider);
    addAndMakeVisible(posSlider);
    addAndMakeVisible(turntable);
    addAndMakeVisible(waveformDisplay);

    // Setup track title label
    trackTitleLabel.setJustificationType(Justification::centred);
    trackTitleLabel.setFont(Font(24.0f, Font::bold));
    trackTitleLabel.setColour(Label::textColourId, Colours::white);
    addAndMakeVisible(trackTitleLabel);

    // Set waveform display to only show the audio file, not the play position
    waveformDisplay.setShowPlayPosition(true);

    playButton.addListener(this);
    stopButton.addListener(this);
    recordButton.addListener(this);
    loadButton.addListener(this);

    volSlider.addListener(this);
    speedSlider.addListener(this);
    posSlider.addListener(this);

    volSlider.setRange(0.0, 100.0);
    speedSlider.setRange(0.5, 2.0); 
    posSlider.setRange(0.0, 1.0);

    // Set slider orientations to vertical
    volSlider.setSliderStyle(Slider::SliderStyle::LinearVertical);
    speedSlider.setSliderStyle(Slider::SliderStyle::LinearVertical);
    posSlider.setSliderStyle(Slider::SliderStyle::LinearVertical);

    // Add text boxes below the sliders
    volSlider.setTextBoxStyle(Slider::TextBoxBelow, false, 80, 20);
    speedSlider.setTextBoxStyle(Slider::TextBoxBelow, false, 80, 20);
    posSlider.setTextBoxStyle(Slider::TextBoxBelow, false, 80, 20);

    speedSlider.setValue(1.0);
    volSlider.setValue(50.0);
    volSlider.setTextValueSuffix("%");
    volSlider.setNumDecimalPlacesToDisplay(0);


    // Create the play button image
    Image playImage = ImageCache::getFromMemory(BinaryData::PlayButton_png, BinaryData::PlayButton_pngSize);

    // Set up the play button with normal, over, and down states
    playButton.setImages(
        true, // resize to fit
        true, // preserve image proportions
        true, // resize when button size changes
        playImage, // normal image
        0.7f,  // opacity for normal state
        Colours::transparentBlack, // overlay color
        playImage, // over image
        1.0f,  // opacity for over state
        Colours::transparentBlack, // overlay color
        playImage, // down image
        0.5f,  // opacity for down state
        Colours::blue.withAlpha(0.5f) // overlay color when pressed
    );

    // Create the stop button image
    Image stopImage = ImageCache::getFromMemory(BinaryData::StopButton_png, BinaryData::StopButton_pngSize);

    // Set up the stop button 
    stopButton.setImages(
        true, 
        true, 
        true, 
        stopImage, 
        0.7f,  
        Colours::transparentBlack,
        stopImage, 
        1.0f,  
        Colours::transparentBlack, 
        stopImage,
        0.5f,  
        Colours::blue.withAlpha(0.5f) 
    );

    // Create the record button image
    Image recordImage = ImageCache::getFromMemory(BinaryData::RecordButton_png, BinaryData::RecordButton_pngSize);

    // Set up the record button 
    recordButton.setImages(
        true,  
        true,  
        true,  
        recordImage,  
        0.7f,  
        Colours::transparentBlack,
        recordImage,  
        1.0f,  
        Colours::transparentBlack, 
        recordImage,  
        0.5f, 
        Colours::red.withAlpha(0.5f)  
    );

    // Setup track time label
    trackTimeLabel.setJustificationType(Justification::centred);
    trackTimeLabel.setFont(Font(16.0f));
    trackTimeLabel.setColour(Label::textColourId, Colours::white);
    addAndMakeVisible(trackTimeLabel);

    // Setup track title label
    trackTitleLabel.setJustificationType(Justification::centred);
    trackTitleLabel.setFont(Font(24.0f, Font::bold));
    trackTitleLabel.setColour(Label::textColourId, Colours::white);
    trackTitleLabel.setText("No Track Name Found", dontSendNotification); 
    addAndMakeVisible(trackTitleLabel);

    // Add this after your other component initializations in the constructor
    volLabel.setText("Volume", dontSendNotification);
    speedLabel.setText("Speed", dontSendNotification);
    posLabel.setText("Position", dontSendNotification);

    // Set label appearance
    volLabel.setJustificationType(Justification::centred);
    speedLabel.setJustificationType(Justification::centred);
    posLabel.setJustificationType(Justification::centred);

    // Set text color to white
    volLabel.setColour(Label::textColourId, Colours::white);
    speedLabel.setColour(Label::textColourId, Colours::white);
    posLabel.setColour(Label::textColourId, Colours::white);

    // Make the labels visible
    addAndMakeVisible(volLabel);
    addAndMakeVisible(speedLabel);
    addAndMakeVisible(posLabel);

    startTimer(500);
}

DeckGUI::~DeckGUI()
{
    stopTimer();
}

void DeckGUI::paint(Graphics& g)
{
    // Set background color to black
    g.fillAll(juce::Colour::fromRGB(40,40,40)); 
    g.setColour(Colours::grey);
    g.drawRect(getLocalBounds(), 1); 

    g.setColour(Colours::white);
    g.setFont(14.0f);

}

void DeckGUI::resized()
{   
    // Adjusted for turntable
    double rowH = getHeight() / 8;
    int originalButtonWidth = 80;
    int originalButtonHeight = rowH;

    int buttonWidth = originalButtonWidth;
    int buttonHeight = originalButtonHeight;
    int spacing = 20;

    int playButtonWidth = buttonWidth - 15;
    int playButtonHeight = buttonHeight - 15;

    waveformDisplay.setBounds(0, 60, getWidth(), rowH * 2);

    // Adjusting the position of buttons in DeckGUIs
    int startX = (getWidth() - (4 * buttonWidth + 3 * spacing)) / 2 - 150;
    int buttonY = rowH * 2 + 100; 

    playButton.setBounds(startX + 5, buttonY + 5, playButtonWidth, playButtonHeight);
    stopButton.setBounds(startX + buttonWidth + spacing, buttonY, buttonWidth, buttonHeight);
    recordButton.setBounds(startX + 2 * (buttonWidth + spacing), buttonY, buttonWidth, buttonHeight);
    loadButton.setBounds(startX + 3 * (buttonWidth + spacing), buttonY, buttonWidth, buttonHeight);

    // Track Title Label Position above Waveform Display
    trackTitleLabel.setBounds(10, 30, getWidth() - 20, 30); 
    trackTimeLabel.setBounds(0, 60 + rowH * 2, getWidth(), 20);


    int sliderWidth = 80;
    int sliderSpacing = 20;
    int sliderY = rowH * 3 + 120;

    int x1 = 30;
    int x2 = x1 + sliderWidth + sliderSpacing;
    int x3 = x2 + sliderWidth + sliderSpacing;

    volSlider.setBounds(x1, sliderY, sliderWidth, rowH * 2);
    speedSlider.setBounds(x2, sliderY, sliderWidth, rowH * 2);
    posSlider.setBounds(x3, sliderY, sliderWidth, rowH * 2);

    // Set the labels to appear below the sliders
    volLabel.setBounds(x1, sliderY + rowH * 2 + 5, sliderWidth, 20);
    speedLabel.setBounds(x2, sliderY + rowH * 2 + 5, sliderWidth, 20);
    posLabel.setBounds(x3, sliderY + rowH * 2 + 5, sliderWidth, 20);

    // Adjusting turntable position
    int turntableX = getWidth() / 4 + 200;
    turntable.setBounds(turntableX, rowH * 5 - 100, getWidth() / 2, rowH * 5);
}


void DeckGUI::buttonClicked(Button* button)
{
    if (button == &playButton)
    {
        std::cout << "Play button was clicked" << std::endl;
        player->start();
        turntable.setPlaying(true);

    }
    if (button == &stopButton)
    {
        std::cout << "Stop button was clicked" << std::endl;
        player->stop();
        turntable.setPlaying(false);
    }

    if (button == &recordButton)
    {
        if (isRecording)
        {
            std::cout << "Stopping recording..." << std::endl;
            player->stopRecording(false);
            recordButton.setButtonText("RECORD");
            isRecording = false;

            isFlickering = false;
            recordButton.setAlpha(1.0f);
            stopTimer();

            if (recordingCompletedCallback && recordedFile.existsAsFile())
            {
                recordingCompletedCallback(recordedFile);
                std::cout << "Notified about recorded file: " << recordedFile.getFullPathName() << std::endl;
            }

            recordedFile = File();
        }
        else
        {
            if (player->isRecording())
            {
                player->stopRecording(false);
            }

            std::cout << "Starting recording..." << std::endl;

            time_t now = time(0);
            struct tm tstruct;
            char filename[80];
            localtime_s(&tstruct, &now);
            strftime(filename, sizeof(filename), "recording_%Y-%m-%d_%H-%M-%S.wav", &tstruct);

            recordedFile = File::getSpecialLocation(File::userDocumentsDirectory).getChildFile(filename);
            player->startRecording(recordedFile);

            std::cout << "Recording saved to: " << recordedFile.getFullPathName() << std::endl;

            recordButton.setButtonText("STOP RECORDING");
            isRecording = true;

            isFlickering = true;
            startTimer(500);
        }
    }

    if (button == &loadButton)
    {
        auto fileChooserFlags = FileBrowserComponent::canSelectFiles;
        fChooser.launchAsync(fileChooserFlags, [this](const FileChooser& chooser)
            {
                File selectedFile = chooser.getResult();
                if (selectedFile.existsAsFile())
                {
                    player->loadURL(URL{ selectedFile });
                    waveformDisplay.loadURL(URL{ selectedFile });

                    // Update label with track name or default if empty
                    String trackName = selectedFile.getFileNameWithoutExtension();
                    trackTitleLabel.setText(trackName.isEmpty() ? "No Track Name Found" : trackName, dontSendNotification);
                }
            });
    }
}


void DeckGUI::sliderValueChanged(Slider* slider)
{
    if (slider == &volSlider)
    {
        double gain = volSlider.getValue() / 100.0;
        player->setGain(gain); // Update player volume
    }
    if (slider == &speedSlider)
    {
        player->setSpeed(speedSlider.getValue());
        turntable.setRotationSpeed(speedSlider.getValue()); // Update turntable speed
    }
    if (slider == &posSlider)
    {
        player->setPositionRelative(posSlider.getValue()); // Update player position or it can be act as scratching sound
    }
}



bool DeckGUI::isInterestedInFileDrag(const StringArray& files)
{
    std::cout << "DeckGUI::isInterestedInFileDrag" << std::endl;
    return true;
}

void DeckGUI::filesDropped(const StringArray& files, int x, int y)
{
    std::cout << "DeckGUI::filesDropped - Received file drop" << std::endl;

    if (files.size() == 1)
    {   
        // Drag file and load into waveformdisplay
        File droppedFile = File{ files[0] }; 
        URL fileURL{ droppedFile };

        std::cout << "Loading new dropped file: " << droppedFile.getFullPathName() << std::endl;

        player->loadURL(fileURL);
        waveformDisplay.loadURL(fileURL); // Update the waveform display
    }
}

void DeckGUI::timerCallback()
{
    //  Ensures record button flickers when in recording 
    if (isFlickering)
    {
        float newAlpha = (recordButton.getAlpha() == 1.0f) ? 0.3f : 1.0f;
        recordButton.setAlpha(newAlpha);
    }

    // Update the waveform display with current playback position
    waveformDisplay.setPositionRelative(player->getPositionRelative());

    // Update the time display
    if (player->isLoaded())
    {
        double currentTimeSeconds = player->getPositionRelative() * player->getLengthInSeconds();
        double totalTimeSeconds = player->getLengthInSeconds();

        int currentMins = static_cast<int>(currentTimeSeconds) / 60;
        int currentSecs = static_cast<int>(currentTimeSeconds) % 60;

        int totalMins = static_cast<int>(totalTimeSeconds) / 60;
        int totalSecs = static_cast<int>(totalTimeSeconds) % 60;

        String timeString = String::formatted("%02d:%02d / %02d:%02d",
            currentMins, currentSecs,
            totalMins, totalSecs);
        trackTimeLabel.setText(timeString, dontSendNotification);
    }
    else
    {
        trackTimeLabel.setText("00:00 / 00:00", dontSendNotification);
    }

    repaint();
}


void DeckGUI::updateWaveformWithRecordedFile()
{
    if (recordedFile.existsAsFile())
    {
        std::cout << "Loading recorded file into waveform display: "
            << recordedFile.getFullPathName() << std::endl;
        waveformDisplay.loadURL(URL{ recordedFile });
    }
    else
    {
        std::cout << "Recorded file does not exist!" << std::endl;
    }
}