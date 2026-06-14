#include <JuceHeader.h>
#include "PlaylistComponent.h"

//==============================================================================
PlaylistComponent::PlaylistComponent(AudioFormatManager& formatManagerToUse)
    : formatManager(formatManagerToUse)
{

    player = std::make_unique<DJAudioPlayer>(formatManager);

    // Set up table
    tableComponent.getHeader().addColumn("No", 1, 50);
    tableComponent.getHeader().addColumn("Track title", 2, 300); // Make title column a bit smaller
    tableComponent.getHeader().addColumn("Duration", 3, 100); // Add duration column
    tableComponent.getHeader().addColumn("Play", 4, 100); // Update column ID
    tableComponent.getHeader().addColumn("Stop", 5, 100); // Update column ID
    tableComponent.setModel(this);
    addAndMakeVisible(tableComponent);

    // Set up load button
    addAndMakeVisible(loadButton);
    loadButton.addListener(this);

    // Initialize the currently playing index to -1 (nothing playing)
    currentlyPlayingIndex = -1;
    tableComponent.addMouseListener(this, true);

    // rows selectors
    tableComponent.setMultipleSelectionEnabled(false);
    tableComponent.setClickingTogglesRowSelection(true);

    loadButton.setColour(juce::TextButton::buttonColourId, juce::Colours::black); 
    loadButton.setColour(juce::TextButton::textColourOnId, juce::Colours::white);  

    tableComponent.setColour(juce::ListBox::backgroundColourId, juce::Colour::fromRGB(25, 25, 25)); 
    tableComponent.setColour(juce::ListBox::outlineColourId, juce::Colours::black);   
    tableComponent.setColour(juce::ListBox::textColourId, juce::Colours::white);       

    selectedRow = -1;
    // Update this line in the PlaylistComponent constructor
    tableComponent.setMultipleSelectionEnabled(true); // Change from false to true
}

PlaylistComponent::~PlaylistComponent()
{
}

void PlaylistComponent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black); // Set full background to black

    g.setColour(juce::Colours::white);
    g.setFont(14.0f);
    g.drawText("Playlist", getLocalBounds().withHeight(20),
        juce::Justification::centred, true);
}


void PlaylistComponent::resized()
{
    int buttonHeight = 30;
    loadButton.setBounds(0, 0, getWidth(), buttonHeight);
    tableComponent.setBounds(0, buttonHeight, getWidth(), getHeight() - buttonHeight);
}

int PlaylistComponent::getNumRows() {
    return trackTitles.size();
}

void PlaylistComponent::paintRowBackground(Graphics& g, int rowNumber, int width, int height, bool rowIsSelected) {
    if (rowIsSelected) {
        g.fillAll(Colours::orange);
    }
    else {
        g.fillAll(Colours::darkgrey);
    }
}


void PlaylistComponent::paintCell(Graphics& g, int rowNumber, int columnId, int width, int height, bool rowIsSelected) {
    if (columnId == 1) {
        // Draw the track number
        g.drawText(std::to_string(rowNumber + 1), 2, 0, width - 4, height, Justification::centred, true);
    }
    else if (columnId == 2) {
        // Draw the track title
        g.drawText(trackTitles[rowNumber], 2, 0, width - 4, height, Justification::centredLeft, true);
    }
    else if (columnId == 3) {
        // Draw the track duration
        g.drawText(formatDuration(trackDurations[rowNumber]), 2, 0, width - 4, height, Justification::centred, true);
    }
}
Component* PlaylistComponent::refreshComponentForCell(int rowNumber, int columnId, bool isRowSelected, Component* existingComponentToUpdate) {
    if (columnId == 4) { 
        if (existingComponentToUpdate == nullptr) {
            TextButton* btn = new TextButton{ "Play" };
            String id{ "play_" + std::to_string(rowNumber) };
            btn->setComponentID(id);
            btn->addListener(this);
            existingComponentToUpdate = btn;
        }
        return existingComponentToUpdate;
    }
    else if (columnId == 5) { 
        if (existingComponentToUpdate == nullptr) {
            TextButton* btn = new TextButton{ "Stop" };
            String id{ "stop_" + std::to_string(rowNumber) };
            btn->setComponentID(id);
            btn->addListener(this);
            existingComponentToUpdate = btn;
        }
        return existingComponentToUpdate;
    }

    delete existingComponentToUpdate;
    return nullptr;
}
void PlaylistComponent::buttonClicked(Button* button) {
    if (button == &loadButton) {
        // Change to allow multiple file selection
        auto fileChooserFlags = FileBrowserComponent::canSelectFiles | FileBrowserComponent::canSelectMultipleItems;
        fChooser.launchAsync(fileChooserFlags, [this](const FileChooser& chooser)
            {
                // Get array of files instead of a single file
                Array<File> files = chooser.getResults();

                for (const File& file : files) {
                    if (file.existsAsFile()) {
                        URL fileURL = URL{ file };

                        // Generate a hash based on the file path
                        juce::String filePath = file.getFullPathName();
                        juce::uint64 hashValue = filePath.hashCode64();
                        juce::String newFileHash = juce::String(hashValue);

                        // Prevent duplicates by checking if the hash already exists
                        if (std::find(trackHashes.begin(), trackHashes.end(), newFileHash) != trackHashes.end()) {
                            std::cout << "Duplicate track detected: " << file.getFileName() << " - Not adding.\n";
                            continue; // Skip to next file if this one is a duplicate
                        }

                        // Create a reader to get the length of the audio file
                        double duration = 0.0;
                        std::unique_ptr<AudioFormatReader> reader(formatManager.createReaderFor(file));
                        if (reader != nullptr) {
                            // Get the length in seconds
                            duration = reader->lengthInSamples / reader->sampleRate;
                        }

                        // Add the track to the lists
                        trackURLs.push_back(fileURL);
                        trackTitles.push_back(file.getFileName().toStdString());
                        trackHashes.push_back(newFileHash);
                        trackDurations.push_back(duration);

                        std::cout << "Added track: " << file.getFileName()
                            << " with hash: " << newFileHash
                            << " duration: " << formatDuration(duration) << std::endl;
                    }
                }

                // Update the table after all files have been processed
                tableComponent.updateContent();
                tableComponent.repaint();
            });
    }
    else {
        String id = button->getComponentID();

        // Debug output to verify button IDs
        std::cout << "Button clicked with ID: " << id << std::endl;

        if (id.startsWith("play_")) {
            int rowNumber = std::stoi(id.substring(5).toStdString());
            std::cout << "Play button for row: " << rowNumber << std::endl;

            if (rowNumber >= 0 && rowNumber < trackURLs.size()) {
                // Stop any currently playing track
                if (currentlyPlayingIndex >= 0) {
                    player->stop();
                }

                // Play the selected track
                player->loadURL(trackURLs[rowNumber]);
                player->start();
                currentlyPlayingIndex = rowNumber;

                // Update UI
                tableComponent.repaint();
            }
        }
        else if (id.startsWith("stop_")) {
            int rowNumber = std::stoi(id.substring(5).toStdString());
            std::cout << "Stop button for row: " << rowNumber << std::endl;

            // Important: Check if any track is playing, not just this specific row
            if (currentlyPlayingIndex >= 0) {
                // Stop the currently playing track
                player->stop();
                currentlyPlayingIndex = -1;

                // Update UI
                tableComponent.repaint();
            }
        }
        else {
            // For backward compatibility with original button IDs
            try {
                int rowNumber = std::stoi(button->getComponentID().toStdString());

                if (rowNumber >= 0 && rowNumber < trackURLs.size()) {
                    if (rowNumber == currentlyPlayingIndex) {
                        // If the track is currently playing, stop it
                        player->stop();
                        currentlyPlayingIndex = -1;
                    }
                    else {
                        // Stop the previous track if one is playing
                        if (currentlyPlayingIndex >= 0) {
                            player->stop();
                        }

                        // Start playing the new track
                        player->loadURL(trackURLs[rowNumber]);
                        player->start();
                        currentlyPlayingIndex = rowNumber;
                    }

                    // Force UI update
                    tableComponent.repaint();
                }
            }
            catch (std::invalid_argument&) {
                std::cout << "Invalid button ID format: " << button->getComponentID() << std::endl;
            }
        }
    }
}

void PlaylistComponent::mouseUp(const MouseEvent& event) {
    if (event.mods.isRightButtonDown()) {
        return; 
    }

    Point<int> tablePos = event.position.toInt();
    Component* sourceComp = event.eventComponent;

    while (sourceComp != &tableComponent && sourceComp != nullptr) {
        tablePos += sourceComp->getPosition();
        sourceComp = sourceComp->getParentComponent();
    }

    int row = tableComponent.getRowContainingPosition(tablePos.x, tablePos.y);

    if (row >= 0 && row < trackTitles.size()) {
        tableComponent.selectRow(row);
        selectedRow = row;
        tableComponent.updateContent();
        std::cout << "Selected track: " << trackTitles[row] << " (row " << row << ")" << std::endl;
    }
}

void PlaylistComponent::mouseDrag(const MouseEvent& event) {
    // Get position relative to the table component
    Point<int> tablePos = event.position.toInt();
    Component* sourceComp = event.eventComponent;

    // Convert coordinates to the table's coordinate space
    while (sourceComp != &tableComponent && sourceComp != nullptr) {
        tablePos += sourceComp->getPosition();
        sourceComp = sourceComp->getParentComponent(); 
    }

    int row = tableComponent.getRowContainingPosition(tablePos.x, tablePos.y);

    if (row >= 0 && row < trackURLs.size()) {
        String filePath = trackURLs[row].getLocalFile().getFullPathName();
        std::cout << "Dragging file: " << filePath << std::endl;
        performExternalDragDropOfFiles({ filePath }, true);
    }
}

void PlaylistComponent::mouseDown(const MouseEvent& event)
{
    // Get position relative to the table component
    Point<int> tablePos = event.position.toInt();
    Component* sourceComp = event.eventComponent;

    // Convert coordinates to the table's coordinate space
    while (sourceComp != &tableComponent && sourceComp != nullptr) {
        tablePos += sourceComp->getPosition();
        sourceComp = sourceComp->getParentComponent();
    }

    int row = tableComponent.getRowContainingPosition(tablePos.x, tablePos.y);

    if (row >= 0 && row < trackURLs.size())
    {
        // Ensure right-click also selects the row properly
        if (event.mods.isRightButtonDown()) {
            tableComponent.selectRow(row);
            selectedRow = row;
        }

        // Create a popup menu on right-click
        if (event.mods.isRightButtonDown())
        {
            PopupMenu menu;
            menu.addItem(1, "Load to Deck 1");
            menu.addItem(2, "Load to Deck 2");

            menu.showMenuAsync(
                PopupMenu::Options().withTargetComponent(this)
                .withTargetScreenArea(juce::Rectangle<int>(event.getScreenX(), event.getScreenY(), 1, 1)),
                [this, row](int result) {
                    if (result == 1 && loadToDeck1Callback)
                    {
                        std::cout << "Loading to Deck 1: " << trackTitles[row] << std::endl;
                        // Pass both URL and title
                        loadToDeck1Callback(trackURLs[row], trackTitles[row]);
                    }
                    else if (result == 2 && loadToDeck2Callback)
                    {
                        std::cout << "Loading to Deck 2: " << trackTitles[row] << std::endl;
                        loadToDeck2Callback(trackURLs[row], trackTitles[row]);
                    }
                }
            );
        }
    }
}

// Add this helper function to format duration
String PlaylistComponent::formatDuration(double seconds)
{
    int totalSeconds = static_cast<int>(seconds);
    int minutes = totalSeconds / 60;
    int remainingSeconds = totalSeconds % 60;

    return String(minutes) + ":" + (remainingSeconds < 10 ? "0" : "") + String(remainingSeconds);
}