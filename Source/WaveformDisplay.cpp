#include "../JuceLibraryCode/JuceHeader.h"
#include "WaveformDisplay.h"

WaveformDisplay::WaveformDisplay(AudioFormatManager& formatManagerToUse,
    AudioThumbnailCache& cacheToUse)
    : audioThumb(1000, formatManagerToUse, cacheToUse),
    fileLoaded(false),
    position(0),
    waveformColor(Colours::orange),  
    showPlayPosition(true)  
{
    audioThumb.addChangeListener(this);
    setInterceptsMouseClicks(false, true); // Allow drag-and-drop
}


WaveformDisplay::~WaveformDisplay()
{
}

void WaveformDisplay::paint(Graphics& g)
{
    g.fillAll(juce::Colours::black);

    g.setColour(Colours::grey);
    g.drawRect(getLocalBounds(), 1);

    g.setColour(waveformColor);  

    if (fileLoaded) {
        audioThumb.drawChannel(g, getLocalBounds(), 0, audioThumb.getTotalLength(), 0, 1.0f);
        g.setColour(Colours::lightgreen);
        g.drawRect(position * getWidth(), 0, getWidth() / 20, getHeight());
    }
    else {
        g.setFont(20.0f);
        g.drawText("File not loaded", getLocalBounds(),
            juce::Justification::centred, true); 
    }
}


void WaveformDisplay::resized()
{

}

void WaveformDisplay::loadURL(URL audioURL)
{
    audioThumb.clear();
    fileLoaded = audioThumb.setSource(new URLInputSource(audioURL));
    if (fileLoaded)
    {
        std::cout << "wfd: loaded! " << std::endl;
        repaint();
    }
    else {
        std::cout << "wfd: not loaded! " << std::endl;
    }
}

void WaveformDisplay::changeListenerCallback(ChangeBroadcaster* source)
{
    std::cout << "wfd: change received! " << std::endl;
    repaint();
}

void WaveformDisplay::setPositionRelative(double pos) {

    if (pos != position) {
        repaint();
    }
    if (!isnan(pos)) {
        position = pos;
    }
}

// New method to control whether to show the play position
void WaveformDisplay::setShowPlayPosition(bool shouldShow)
{
    if (showPlayPosition != shouldShow)
    {
        showPlayPosition = shouldShow;
        repaint();
    }
}

bool WaveformDisplay::isInterestedInFileDrag(const StringArray& files)
{
    for (auto& file : files)
    {
        if (file.endsWith(".mp3") || file.endsWith(".wav") || file.endsWith(".aiff"))
        {
            return true; // Accept only audio files
        }
    }
    return false;
}

void WaveformDisplay::filesDropped(const StringArray& files, int x, int y)
{
    if (files.size() > 0)
    {
        File file{ files[0] };
        URL fileURL{ file };

        loadURL(fileURL); // Load the dropped audio file
        std::cout << "Dropped file: " << file.getFullPathName() << std::endl;
    }
}