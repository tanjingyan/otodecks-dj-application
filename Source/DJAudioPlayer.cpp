#include "DJAudioPlayer.h"

DJAudioPlayer::DJAudioPlayer(AudioFormatManager& _formatManager)
    : formatManager(_formatManager), writerThread("Audio Recorder Thread")
{
    writerThread.startThread();
}

DJAudioPlayer::~DJAudioPlayer()
{
    transportSource.stop();
    transportSource.setSource(nullptr);
    stopRecording();
    writerThread.stopThread(1000);
}

void DJAudioPlayer::prepareToPlay(int samplesPerBlockExpected, double _sampleRate)
{
    sampleRate = _sampleRate;  // Store sample rate for recording
    transportSource.prepareToPlay(samplesPerBlockExpected, sampleRate);
    resampleSource.prepareToPlay(samplesPerBlockExpected, sampleRate);
}

void DJAudioPlayer::getNextAudioBlock(const AudioSourceChannelInfo& bufferToFill)
{
    resampleSource.getNextAudioBlock(bufferToFill);

    // If recording is active, write audio to the file
    if (auto* writer = activeWriter.load())
    {
        writer->write(bufferToFill.buffer->getArrayOfReadPointers(), bufferToFill.numSamples);
    }
}

void DJAudioPlayer::releaseResources()
{
    transportSource.releaseResources();
    resampleSource.releaseResources();
}

void DJAudioPlayer::loadURL(URL audioURL)
{
    auto* reader = formatManager.createReaderFor(audioURL.createInputStream(false));
    if (reader != nullptr) 
    {
        std::unique_ptr<AudioFormatReaderSource> newSource(new AudioFormatReaderSource(reader, true));
        transportSource.setSource(newSource.get(), 0, nullptr, reader->sampleRate);
        readerSource.reset(newSource.release());
    }
}

void DJAudioPlayer::setGain(double gain)
{
    if (gain < 0 || gain > 1.0)
    {
        std::cout << "DJAudioPlayer::setGain gain should be between 0 and 1" << std::endl;
    }
    else {
        transportSource.setGain(gain);
    }
}

void DJAudioPlayer::setSpeed(double ratio)
{
    if (ratio < 0 || ratio > 100.0)
    {
        std::cout << "DJAudioPlayer::setSpeed ratio should be between 0 and 100" << std::endl;
    }
    else {
        resampleSource.setResamplingRatio(ratio);
    }
}

void DJAudioPlayer::setPosition(double posInSecs)
{
    transportSource.setPosition(posInSecs);
}

void DJAudioPlayer::setPositionRelative(double pos)
{
    if (pos < 0 || pos > 1.0)
    {
        std::cout << "DJAudioPlayer::setPositionRelative pos should be between 0 and 1" << std::endl;
    }
    else {
        double posInSecs = transportSource.getLengthInSeconds() * pos;
        setPosition(posInSecs);
    }
}

void DJAudioPlayer::start()
{
    transportSource.start();
}

void DJAudioPlayer::stop()
{
    transportSource.stop();
}

double DJAudioPlayer::getPositionRelative()
{
    return transportSource.getCurrentPosition() / transportSource.getLengthInSeconds();
}

void DJAudioPlayer::startRecording(const File& file)
{
    // Ensure clean state before starting again
    stopRecording(); 
    recordedFile = file;

    fileOutputStream = std::make_unique<FileOutputStream>(file);
    if (!fileOutputStream || !fileOutputStream->openedOk())
    {
        std::cout << "Failed to create output stream for recording." << std::endl;
        fileOutputStream.reset();
        return;
    }

    WavAudioFormat wavFormat;
    auto writer = std::unique_ptr<AudioFormatWriter>(
        wavFormat.createWriterFor(fileOutputStream.release(), sampleRate, 2, 16, {}, 0));

    if (writer)
    {
        threadedWriter = std::make_unique<AudioFormatWriter::ThreadedWriter>(
            writer.release(), writerThread, 32768);
        activeWriter.store(threadedWriter.get());
        std::cout << "Recording started." << std::endl;
    }
    else
    {
        std::cout << "Failed to create WAV writer for recording." << std::endl;
        fileOutputStream.reset();
    }
}

void DJAudioPlayer::stopRecording(bool autoOpenFile)
{
    activeWriter.store(nullptr);
    threadedWriter.reset();  
    fileOutputStream = nullptr; 

    std::cout << "Recording stopped. File saved: " << recordedFile.getFullPathName() << std::endl;

    if (autoOpenFile && recordedFile.existsAsFile())
        recordedFile.startAsProcess();

    recordedFile = File();
}

String DJAudioPlayer::getRecordedFileName() const
{
    return recordedFile.existsAsFile() ? recordedFile.getFileName() : "No Recording";
}

bool DJAudioPlayer::isPlaying() {
    return transportSource.isPlaying();
}

