#include <JuceHeader.h>
#include "MainTrack2.h"
#include "MainTrack.h"

// Same codes as MainTrack files

MainTrack2::MainTrack2(AudioFormatManager& formatManagerToUse)
    : formatManager(formatManagerToUse),
    thumbnailCache(5),
    thumbnail(512, formatManager, thumbnailCache),
    player(formatManager)
{

    startTimer(500);  

    addMouseListener(this, true);
}

MainTrack2::~MainTrack2()
{
    stopTimer();

}


juce::Colour trackColors2[] = {
    juce::Colour(255, 0, 0),     // Red
    juce::Colour(0, 255, 0),     // Green
    juce::Colour(0, 0, 255),     // Blue
    juce::Colour(255, 165, 0),   // Orange
    juce::Colour(128, 0, 128),   // Purple
};

void MainTrack2::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black);
    g.setColour(juce::Colours::white);

    if (!recordedTracks.empty())
    {
        int totalTracks = recordedTracks.size();
        int blockWidth = juce::jmax(50, getWidth() / totalTracks);  

        juce::Colour trackColors2[] = {
            juce::Colours::red,
            juce::Colours::orange,
            juce::Colours::yellow,
            juce::Colours::green,
            juce::Colours::blue,
            juce::Colours::indigo,
            juce::Colours::violet,
            juce::Colours::pink,
            juce::Colours::lightblue,
            juce::Colours::lightgreen
        };
        int numColors = sizeof(trackColors2) / sizeof(trackColors2[0]);

        // Draw all tracks
        for (size_t i = 0; i < recordedTracks.size(); ++i)
        {
            juce::Rectangle<int> waveformBounds(i * blockWidth, 0, blockWidth, getHeight() - 40);

            // Set a different color for each track (cycling through the color array)
            g.setColour(trackColors2[i % numColors]);

            // Use the existing class-level thumbnail
            thumbnail.setSource(new juce::FileInputSource(recordedTracks[i]));
            thumbnail.drawChannel(g, waveformBounds, 0.0, thumbnail.getTotalLength(), 0, 1.0f);

            // Add a border to each track for better visibility
            g.setColour(juce::Colours::grey);
            g.drawRect(waveformBounds, 1);

            // If this track is selected, draw a highlight border
            if (selectedTrackIndex == static_cast<int>(i))
            {
                g.setColour(juce::Colours::white);
                g.drawRect(waveformBounds, 2);
            }
        }

        double continuousPosition = (currentTrackIndex - 1) + position;
        double normalizedPosition = continuousPosition / totalTracks;
        int playheadX = (int)(normalizedPosition * getWidth());

        g.setColour(juce::Colours::lightgreen);
        g.drawLine(playheadX, 0, playheadX, getHeight(), 3.0f);
    }
    else
    {
        g.setFont(juce::Font(16.0f, juce::Font::bold));
        g.drawText("No recordings yet", getLocalBounds(), juce::Justification::centred, true);
    }
}


void MainTrack2::mouseDown(const MouseEvent& event)
{
    mouseXPosition = event.x;


    if (event.mods.isRightButtonDown())
    {

        if (!recordedTracks.empty())
        {
            int totalTracks = recordedTracks.size();
            int blockWidth = juce::jmax(50, getWidth() / totalTracks);
            int trackIndex = event.x / blockWidth;


            if (trackIndex >= 0 && trackIndex < totalTracks)
            {
                selectedTrackIndex = trackIndex;
                repaint(); 

                PopupMenu menu;
                menu.addItem(1, "Delete Track");


                PopupMenu::Options options;
                options.withTargetScreenArea(juce::Rectangle<int>(event.getScreenX(), event.getScreenY(), 1, 1));

                menu.showMenuAsync(options,
                    [this](int result)
                    {
                        if (result == 1) // Delete Track option
                        {
                            deleteSelectedTrack();
                        }
                    });
            }
        }
    }
    else 
    {
        // Determine if a track was clicked for selection
        if (!recordedTracks.empty())
        {
            int totalTracks = recordedTracks.size();
            int blockWidth = juce::jmax(50, getWidth() / totalTracks);
            int trackIndex = event.x / blockWidth;

            // Make sure the index is valid
            if (trackIndex >= 0 && trackIndex < totalTracks)
            {
                selectedTrackIndex = trackIndex;

                setPositionFromMouse(event);
            }
        }

        repaint();
    }
}


void MainTrack2::deleteSelectedTrack()
{
    if (selectedTrackIndex >= 0 && selectedTrackIndex < recordedTracks.size())
    {
        // Stop playback if the deleted track is currently playing
        if (currentTrackIndex - 1 == selectedTrackIndex)
        {
            player.stop();
        }

        // Remove the track from the vector
        recordedTracks.erase(recordedTracks.begin() + selectedTrackIndex);

        // Reset selection
        selectedTrackIndex = -1;

        // Adjust currentTrackIndex if necessary to avoid out-of-bounds access
        if (currentTrackIndex > recordedTracks.size())
        {
            currentTrackIndex = recordedTracks.size();
        }

        // Repaint to update the UI
        repaint();
    }
}

void MainTrack2::resized()
{
    repaint();  //  Ensure all recordings are properly displayed
}

void MainTrack2::loadAudioFile(const juce::File& audioFile)
{
    recordedTracks.push_back(audioFile);  //  Store multiple recordings
    repaint();
}

void MainTrack2::timerCallback()
{
    if (!recordedTracks.empty())
    {
        // Update position from the current player
        position = player.getPositionRelative();

        // Check if current track has finished
        if (position >= 0.99 && currentTrackIndex >= recordedTracks.size())
        {
            // All tracks have finished, lock position at the end
            position = 1.0;
            player.stop();
        }
        else if (position >= 0.99)  // Using 0.99 instead of 1.0 to account for floating point precision
        {
            // Start next track but keep playhead smooth by setting position to 0
            position = 0.0;
            playNextTrack();
        }

        // Trigger repaint to update the playhead
        repaint();
    }
}


void MainTrack2::mouseMove(const MouseEvent& event)
{
    mouseXPosition = event.x;
    repaint(); // Trigger a repaint to update the playhead
}

void MainTrack2::mouseEnter(const MouseEvent& event)
{
    mouseXPosition = event.x;
    repaint();
}

void MainTrack2::mouseDrag(const MouseEvent& event)
{
    mouseXPosition = event.x;
    setPositionFromMouse(event);
    repaint();
}


void MainTrack2::setPositionFromMouse(const MouseEvent& event)
{
    if (!recordedTracks.empty())
    {
        int totalTracks = recordedTracks.size();
        double clickPositionNormalized = event.x / (double)getWidth();

        // Calculate which track was clicked and the relative position within that track
        double clickPositionAbsolute = clickPositionNormalized * totalTracks;
        currentTrackIndex = (int)clickPositionAbsolute + 1; // +1 because indexing in playNextTrack starts from 1
        position = clickPositionAbsolute - (int)clickPositionAbsolute;

        if (currentTrackIndex > totalTracks) {
            currentTrackIndex = totalTracks;
            position = 1.0;
        }

        // Just update the position without playing
        if (currentTrackIndex <= totalTracks) {
            juce::File trackToPlay = recordedTracks[currentTrackIndex - 1];
            player.loadURL(URL{ trackToPlay });
            player.setPositionRelative(position);

            if (syncedTrack) {
                syncedTrack->getPlayer()->setPositionRelative(position);
            }
        }
    }
}


void MainTrack2::playNextTrack()
{
    if (recordedTracks.empty()) return;  //  No tracks to play

    if (currentTrackIndex < recordedTracks.size())  //  Play next track in list
    {
        juce::File nextTrack = recordedTracks[currentTrackIndex];
        player.loadURL(URL{ nextTrack });  //  Load next track
        player.start();
        std::cout << "Now Playing: " << nextTrack.getFullPathName() << std::endl;

        currentTrackIndex++;  //  Move to next track
    }
    else
    {
        std::cout << "All recorded tracks played!" << std::endl;

        player.stop();
 
        position = 0.0;
        repaint();
    }
}

