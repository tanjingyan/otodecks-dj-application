#pragma once

#include "../JuceLibraryCode/JuceHeader.h"

class WaveformDisplay : public Component,
    public ChangeListener,
    public FileDragAndDropTarget
{
public:
    WaveformDisplay(AudioFormatManager& formatManagerToUse,
        AudioThumbnailCache& cacheToUse);
    ~WaveformDisplay();

    void paint(Graphics&) override;
    void resized() override;

    void changeListenerCallback(ChangeBroadcaster* source) override;

    void loadURL(URL audioURL);

    // set the relative position of the playhead
    void setPositionRelative(double pos);

    // set the waveform color 
    void setWaveformColor(Colour color) { waveformColor = color; }

    // control whether to show the play position indicator
    void setShowPlayPosition(bool shouldShow);

    bool isInterestedInFileDrag(const StringArray& files) override;
    void filesDropped(const StringArray& files, int x, int y) override;

private:
    AudioThumbnail audioThumb;
    bool fileLoaded;
    double position;
    Colour waveformColor;
    bool showPlayPosition;  // New flag to control position indicator display

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WaveformDisplay)
};