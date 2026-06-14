#pragma once

#include "../JuceLibraryCode/JuceHeader.h"

class DJAudioPlayer : public AudioSource {

public:
    DJAudioPlayer(AudioFormatManager& _formatManager);
    ~DJAudioPlayer();

    void prepareToPlay(int samplesPerBlockExpected, double sampleRate) override;
    void getNextAudioBlock(const AudioSourceChannelInfo& bufferToFill) override;
    void releaseResources() override;

    void loadURL(URL audioURL);
    void setGain(double gain);
    void setSpeed(double ratio);
    void setPosition(double posInSecs);
    void setPositionRelative(double pos);

    void start();
    void stop();

    double getPositionRelative();

    void startRecording(const File& file);
    void stopRecording(bool autoOpenFile = false);  
    bool isRecording() const { return activeWriter != nullptr; }


    String getRecordedFileName() const;
    File getRecordedFile() const { return recordedFile; }

    double getLengthInSeconds() const { return transportSource.getLengthInSeconds(); }

    void setRecordingStartPosition(double startTimeInSeconds)
    {
        recordStartPosition = startTimeInSeconds;
    }

    bool isPlaying();

    bool isLoaded() const { return transportSource.getLengthInSeconds() > 0; }

private:
    AudioFormatManager& formatManager;
    std::unique_ptr<AudioFormatReaderSource> readerSource;
    AudioTransportSource transportSource;
    ResamplingAudioSource resampleSource{ &transportSource, false, 2 };

    TimeSliceThread writerThread{ "Audio Recorder Thread" };
    std::unique_ptr<AudioFormatWriter::ThreadedWriter> threadedWriter;
    std::atomic<AudioFormatWriter::ThreadedWriter*> activeWriter{ nullptr };
    std::unique_ptr<FileOutputStream> fileOutputStream;
    File recordedFile;
    double sampleRate = 44100.0; // Store sample rate
    double recordStartPosition = 0.0;
};