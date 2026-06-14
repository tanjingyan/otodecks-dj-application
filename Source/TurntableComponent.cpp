#include "TurntableComponent.h"
#include <JuceHeader.h>
#include <iostream> // Debugging

TurntableComponent::TurntableComponent() :
    sliderValue(0.0),
    isDragging(false),
    playing(false),
    rotationAngle(0.0),
    currentSpeed(50.0),
    previousAngle(0.0f),
    currentMouseAngle(0.0f),
    isAntiClockwise(false),
    angularVelocity(0.0f),
    scratchControlValue(0.5f),
    isDraggingScratchControl(false),
    scratchIntensity(0.5f),
    scratchControlColor(juce::Colours::orange)
{
    // Increased turntable base size back to original
    turntableImage = juce::Image(juce::Image::ARGB, 350, 350, true); // Change RGB to ARGB for transparency
    juce::Graphics g(turntableImage);
    g.setColour(juce::Colours::black);
    g.fillEllipse(0, 0, 350, 350);
    g.setColour(juce::Colours::darkgrey);
    g.drawEllipse(0, 0, 350, 350, 2);

    // Increased vinyl size
    vinylImage = juce::Image(juce::Image::RGB, 150, 150, true); 
    juce::Graphics g2(vinylImage);
    g2.setColour(juce::Colours::red);
    g2.fillEllipse(0, 0, 150, 150);

    // Adjust record grooves for the larger vinyl
    g2.setColour(juce::Colours::darkgrey.darker(0.7f));
    for (int i = 7; i < 75; i += 6) 
    {
        g2.drawEllipse(75 - i, 75 - i, i * 2, i * 2, 1.5f); 
    }

    // Adjust center hole
    g2.setColour(juce::Colours::darkgrey.darker(0.5f));
    g2.fillEllipse(65, 65, 20, 20); 


    // Initialize audio format manager
    formatManager.registerBasicFormats();

    startTimer(16);
}

TurntableComponent::~TurntableComponent()
{
    stopTimer();
    transportSource.stop();
    transportSource.setSource(nullptr);
    scratchSource.reset();
}

// Then modify the paint method to respect the component bounds
void TurntableComponent::paint(juce::Graphics& g)
{
    const int topPadding = 10;
    const float centerX = getWidth() / 2.0f;

    // Shift the center point up slightly to make more room below
    const float centerY = topPadding + (getHeight() - topPadding) / 2.0f;

    // Calculate available space
    const float availableHeight = getHeight() - topPadding;
    const float availableWidth = getWidth();

    // Use more of the available space by reducing the padding in the scale factor calculation
    float scaleFactor = juce::jmin(
        availableWidth / (turntableImage.getWidth() + 30.0f), 
        availableHeight / (turntableImage.getHeight() + 30.0f) 
    );

    // Scale images and radii based on the scale factor
    float scaledTurntableWidth = turntableImage.getWidth() * scaleFactor;
    float scaledTurntableHeight = turntableImage.getHeight() * scaleFactor;
    float scaledVinylWidth = vinylImage.getWidth() * scaleFactor;
    float scaledVinylHeight = vinylImage.getHeight() * scaleFactor;

    // Adjust slider radius for proper scaling
    const float sliderRadius = (scaledVinylWidth / 2.0f) + (25.0f * scaleFactor);

    // Define a radius for the scratch control slider
    const float scratchControlRadius = sliderRadius + (75.0f * scaleFactor);

    // Draw the outer circular slider track
    g.setColour(juce::Colours::black.darker(0.7f));
    g.drawEllipse(centerX - sliderRadius, centerY - sliderRadius,
        sliderRadius * 2, sliderRadius * 2, 2.0f);

    // Draw the scratching control track (outer circle)
    g.setColour(juce::Colours::black);
    g.drawEllipse(centerX - scratchControlRadius, centerY - scratchControlRadius,
        scratchControlRadius * 2, scratchControlRadius * 2, 3.0f);

    // Draw the turntable base
    g.drawImageTransformed(turntableImage,
        juce::AffineTransform::scale(scaleFactor).translated(
            centerX - (scaledTurntableWidth / 2.0f),
            centerY - (scaledTurntableHeight / 2.0f)
        )
    );

    // Draw the rotating vinyl record
    g.saveState();

    juce::AffineTransform transform = juce::AffineTransform::rotation(
        (float)rotationAngle,
        centerX,
        centerY
    );
    g.addTransform(transform);

    // Draw the vinyl
    g.drawImageTransformed(vinylImage,
        juce::AffineTransform::scale(scaleFactor).translated(
            centerX - (scaledVinylWidth / 2.0f),
            centerY - (scaledVinylHeight / 2.0f)
        )
    );

    // Draw an indicator line to show rotation 
    g.setColour(juce::Colours::grey.brighter(0.2f));
    g.drawLine(centerX, centerY, centerX + (90.0f * scaleFactor), centerY, 3.0f); 
    g.restoreState();

    // Draw the scratch control slider (circle on the track)
    float scratchAngle = scratchControlValue * juce::MathConstants<float>::twoPi;
    float scratchX = centerX + std::cos(scratchAngle) * scratchControlRadius;
    float scratchY = centerY + std::sin(scratchAngle) * scratchControlRadius;

    // Draw handle control
    float handleSize = 15.0f * scaleFactor;
    g.setColour(scratchControlColor);
    g.fillEllipse(scratchX - handleSize / 2, scratchY - handleSize / 2, handleSize, handleSize);

    // Draw label to indicate scratch control 
    g.setColour(juce::Colours::white);
    g.setFont(14.0f * scaleFactor);

}

void TurntableComponent::resized()
{
    repaint();
}

void TurntableComponent::setRotationSpeed(double speed)
{
    currentSpeed = std::pow(speed, 2) * 25;
}

void TurntableComponent::setPlaying(bool isPlaying)
{
    playing = isPlaying;
}

void TurntableComponent::timerCallback()
{
    if (playing)
    {
        double radiansPerFrame = currentSpeed * juce::MathConstants<double>::twoPi / (60.0 * 60.0);
        rotationAngle += radiansPerFrame;

        if (rotationAngle > juce::MathConstants<double>::twoPi)
            rotationAngle -= juce::MathConstants<double>::twoPi;

        std::cout << "Rotation Angle: " << rotationAngle << " | Speed: " << currentSpeed;
        if (isDragging && isAntiClockwise)
            std::cout << " | SCRATCHING! | Intensity: " << (scratchIntensity * 100) << "%";
        std::cout << std::endl;

        repaint();
    }
}

bool TurntableComponent::isPointNearScratchControl(const juce::Point<float>& point)
{
    const int topPadding = 10; // Same as in paint method
    const float centerX = getWidth() / 2.0f;
    const float centerY = topPadding + (getHeight() - topPadding) / 2.0f;

    // Calculate available space
    const float availableHeight = getHeight() - topPadding;
    const float availableWidth = getWidth();

    // Use same scaling approach as in paint method
    float scaleFactor = juce::jmin(
        availableWidth / (turntableImage.getWidth() + 30.0f),
        availableHeight / (turntableImage.getHeight() + 30.0f)
    );

    float sliderRadius = (vinylImage.getWidth() * scaleFactor / 2.0f) + (25.0f * scaleFactor);
    float scratchControlRadius = sliderRadius + (75.0f * scaleFactor); 

    // Get current scratch control position
    float scratchAngle = scratchControlValue * juce::MathConstants<float>::twoPi;
    float scratchX = centerX + std::cos(scratchAngle) * scratchControlRadius;
    float scratchY = centerY + std::sin(scratchAngle) * scratchControlRadius;

    // Check if point is within the scratch control handle
    float handleSize = 15.0f * scaleFactor;
    juce::Rectangle<float> handleBounds(scratchX - handleSize / 2, scratchY - handleSize / 2, handleSize, handleSize);

    return handleBounds.contains(point) ||
        (std::abs(point.getDistanceFrom(juce::Point<float>(centerX, centerY)) - scratchControlRadius) < (10.0f * scaleFactor));
}

float TurntableComponent::calculateAngularVelocity(float currentAngle, float previousAngle)
{
    // Handle angle wrap-around
    float deltaAngle = currentAngle - previousAngle;

    if (deltaAngle > juce::MathConstants<float>::pi)
        deltaAngle -= juce::MathConstants<float>::twoPi;
    else if (deltaAngle < -juce::MathConstants<float>::pi)
        deltaAngle += juce::MathConstants<float>::twoPi;

    return deltaAngle;
}


void TurntableComponent::prepareToPlay(int samplesPerBlockExpected, double sampleRate)
{
    transportSource.prepareToPlay(samplesPerBlockExpected, sampleRate);
}

void TurntableComponent::getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill)
{
    if (scratchSource.get() == nullptr)
    {
        bufferToFill.clearActiveBufferRegion();
        return;
    }

    transportSource.getNextAudioBlock(bufferToFill);
}

void TurntableComponent::releaseResources()
{
    transportSource.releaseResources();
}
