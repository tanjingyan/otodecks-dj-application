#pragma once
#include <JuceHeader.h>
#include <vector>
#include <string>
#include "DJAudioPlayer.h"

class PlaylistComponent : public juce::Component, public TableListBoxModel, public Button::Listener,
    public DragAndDropContainer
{
public:
    PlaylistComponent(AudioFormatManager& formatManagerToUse);
    ~PlaylistComponent() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    int getNumRows() override;
    void paintRowBackground(Graphics& g, int rowNumber, int width, int height, bool rowIsSelected) override;
    void paintCell(Graphics& g, int rowNumber, int columnId, int width, int height, bool rowIsSelected) override;
    Component* refreshComponentForCell(int rowNumber, int columnId, bool isRowSelected, Component* existingComponentToUpdate) override;
    void buttonClicked(Button* button) override;
    DJAudioPlayer* getPlayer() { return player.get(); }

    void mouseUp(const MouseEvent& event) override;
    void mouseDrag(const MouseEvent& event) override;

    void mouseDown(const MouseEvent& event) override;

    using LoadTrackCallback = std::function<void(const URL&, const String&)>;
    void setLoadToDeck1Callback(LoadTrackCallback callback) { loadToDeck1Callback = callback; }
    void setLoadToDeck2Callback(LoadTrackCallback callback) { loadToDeck2Callback = callback; }

    SparseSet<int> getSelectedRows() { return tableComponent.getSelectedRows(); }
    
    std::vector<bool> tracksPreloaded;  // Tracks which songs are preloaded
    std::unique_ptr<AudioFormatReaderSource> preloadedSource;
    std::unique_ptr<AudioFormatReader> preloadedReader;
    std::thread preloadThread;
    bool isPreloading = false;
    std::mutex preloadMutex;

private:
    TableListBox tableComponent;
    TextButton loadButton{ "ADD TRACK INTO PLAYLIST" }; 

    std::vector<std::string> trackTitles;
    std::vector<URL> trackURLs;  // Store the URLs for the tracks
    AudioFormatManager& formatManager;
    std::unique_ptr<DJAudioPlayer> player;
    
    // Updated file chooser to indicate multiple selection
    FileChooser fChooser{ "Select audio files..." };
    
    // Track the currently playing song index (-1 means no song is playing)
    int currentlyPlayingIndex = -1;

    // rows selected
    int selectedRow = -1; // Track which row is currently selected

    // creating unique id for each audio file
    std::vector<juce::String> trackHashes;

    LoadTrackCallback loadToDeck1Callback;
    LoadTrackCallback loadToDeck2Callback;

    // Store the duration of tracks in seconds
    std::vector<double> trackDurations;  
    String formatDuration(double seconds);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PlaylistComponent)
};