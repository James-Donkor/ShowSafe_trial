#pragma once

#include <JuceHeader.h>

class SpectrumAnalyzer : public juce::Component,
    private juce::Timer
{
public:
    SpectrumAnalyzer(const float* fftData, int fftSize);

    // ✅ Define the difficulty levels
    enum DifficultyLevel { Easy, Medium, Hard, Disabled };

    // ✅ Add these two public methods
    void setHighlightRange(int centerBin);
    void setDifficulty(DifficultyLevel level);


   

    void paint(juce::Graphics&) override;

private:
    void timerCallback() override;

    const float* fftDataPtr;
    int fftSize;

    // ✅ Add these private members
    int highlightStartBin = -1;
    int highlightBinCount = 0;
    DifficultyLevel difficulty = Disabled;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SpectrumAnalyzer)
};
