/*
  ==============================================================================

    SpectrumAnalyzer.cpp
    Created: 6 Apr 2025 6:12:40am
    Author:  jamesdonkor

  ==============================================================================
*/

#include "SpectrumAnalyzer.h"


SpectrumAnalyzer::SpectrumAnalyzer(const float* fftData, int fftSize)
    : fftDataPtr(fftData), fftSize(fftSize)
{
    startTimerHz(60); // Refresh rate
}

void SpectrumAnalyzer::paint(juce::Graphics& g)
{
    const auto width = getWidth();
    const auto height = getHeight();
    const float binWidth = static_cast<float>(width) / (fftSize / 2);

    // 1. Background gradient — spacey effect
    g.setGradientFill(juce::ColourGradient{
        juce::Colours::black,
        0, 0,
        juce::Colours::darkblue.darker(1.5f),
        static_cast<float>(width), static_cast<float>(height),
        false
        });
    g.fillAll();

    // 2. Transparent frequency beams
    g.setColour(juce::Colours::white.withAlpha(0.03f));
    for (int i = 0; i < fftSize / 2; ++i)
    {
        float x = i * binWidth;
        g.drawLine(x, 0.0f, x, static_cast<float>(height));
    }

    // 3. FFT bar spectrum
    g.setColour(juce::Colours::lime);
    for (int i = 0; i < fftSize / 2; ++i)
    {
        float magnitude = juce::jlimit(0.0f, 1.0f, fftDataPtr[i] / 10.0f);
        float barHeight = magnitude * height;
        float x = i * binWidth;
        g.drawLine(x, height, x, height - barHeight);
    }

    // 4. Highlight range (difficulty band)
    if (highlightStartBin >= 0 && highlightBinCount > 0)
    {
        g.setColour(juce::Colours::orange.withAlpha(0.4f));
        for (int i = highlightStartBin; i < highlightStartBin + highlightBinCount && i < fftSize / 2; ++i)
        {
            float x = i * binWidth;
            g.drawLine(x, 0.0f, x, static_cast<float>(height), 1.5f);
        }
    }
}



void SpectrumAnalyzer::setHighlightRange(int centerBin)
{
    if (centerBin < 0 || centerBin >= fftSize / 2)
    {
        highlightStartBin = -1;
        return;
    }

    int halfWidth = highlightBinCount / 2;
    highlightStartBin = std::max(0, centerBin - halfWidth);
}


void SpectrumAnalyzer::timerCallback()
{
    repaint();
}

void SpectrumAnalyzer::setDifficulty(DifficultyLevel level)
{
    difficulty = level;

    switch (level)
    {
    case Easy:     highlightBinCount = 40; break;
    case Medium:   highlightBinCount = 20; break;
    case Hard:     highlightBinCount = 8;  break;
    case Disabled: highlightBinCount = 2;  break;
    }
}

