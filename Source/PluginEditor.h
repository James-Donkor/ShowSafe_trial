#pragma once

#include <JuceHeader.h>
#include "SpectrumAnalyzer.h"

class ShowSafeAudioProcessor;
class SpectrumAnalyzer;

class ShowSafeAudioProcessorEditor : public juce::AudioProcessorEditor,
    private juce::Timer, public juce::TableListBoxModel {
public:
    ShowSafeAudioProcessorEditor(ShowSafeAudioProcessor&);
    ~ShowSafeAudioProcessorEditor() override;

    void handleDifficultyButton(SpectrumAnalyzer::DifficultyLevel level);


    void paint(juce::Graphics&) override;
    void resized() override;

    int getNumRows() override;

    void paintRowBackground(juce::Graphics& g, int rowNumber, int width, int height, bool rowIsSelected) override;
    void paintCell(juce::Graphics& g, int rowNumber, int columnId, int width, int height, bool rowIsSelected) override;


private:
    void timerCallback() override;

    ShowSafeAudioProcessor& audioProcessor;
    juce::Label freqLabel;
    std::unique_ptr<SpectrumAnalyzer> spectrumAnalyzer;

    
    juce::TextButton easyButton{ "EASY" };
    juce::TextButton mediumButton{ "MEDIUM" };
    juce::TextButton hardButton{ "HARD" };
    juce::TextButton disableButton{ "DISABLE" };

    juce::TableListBox feedbackTable;
    juce::OwnedArray<juce::StringArray> feedbackData;

    enum TableColumns { TimeCol = 1, FreqCol, BandCol };


    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ShowSafeAudioProcessorEditor)
};
