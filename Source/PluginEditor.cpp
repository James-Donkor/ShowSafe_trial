#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "SpectrumAnalyzer.h"
#include <cmath>

ShowSafeAudioProcessorEditor::ShowSafeAudioProcessorEditor(ShowSafeAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    addAndMakeVisible(freqLabel);
    freqLabel.setText("Peak: 0 Hz", juce::dontSendNotification);
    freqLabel.setJustificationType(juce::Justification::centred);

    spectrumAnalyzer = std::make_unique<SpectrumAnalyzer>(
        audioProcessor.getFFTData(),
        audioProcessor.getFFTSize()
    );

    spectrumAnalyzer->setDifficulty(SpectrumAnalyzer::Medium);

    addAndMakeVisible(*spectrumAnalyzer);

    
    //addAndMakeVisible(easyButton);
    //addAndMakeVisible(mediumButton);
    //addAndMakeVisible(hardButton);
    //addAndMakeVisible(disableButton);

    easyButton.onClick = [this] { handleDifficultyButton(SpectrumAnalyzer::Easy); };
    mediumButton.onClick = [this] { handleDifficultyButton(SpectrumAnalyzer::Medium); };
    hardButton.onClick = [this] { handleDifficultyButton(SpectrumAnalyzer::Hard); };
    disableButton.onClick = [this] { handleDifficultyButton(SpectrumAnalyzer::Disabled); };

    addAndMakeVisible(feedbackTable);
    feedbackTable.setModel(this);
    feedbackTable.getHeader().addColumn("Time", TimeCol, 100);
    feedbackTable.getHeader().addColumn("Frequency", FreqCol, 100);
    feedbackTable.getHeader().addColumn("Band", BandCol, 100);
    feedbackTable.setColour(juce::TableListBox::backgroundColourId, juce::Colours::black);


    for (auto* button : { &easyButton, &mediumButton, &hardButton, &disableButton })
    {
        button->setColour(juce::TextButton::buttonColourId, juce::Colours::darkgrey);
        button->setColour(juce::TextButton::buttonOnColourId, juce::Colours::orange);
        button->setColour(juce::TextButton::textColourOffId, juce::Colours::white);
        button->setClickingTogglesState(false);
    }



    startTimerHz(20);
    setSize(700, 400);  

}

ShowSafeAudioProcessorEditor::~ShowSafeAudioProcessorEditor() {}

void ShowSafeAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::darkslategrey);
    g.setColour(juce::Colours::white);
    g.setFont(15.0f);
    g.fillAll(juce::Colours::darkslategrey);  

}

void ShowSafeAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();

   
    auto labelArea = area.removeFromTop(40);
    freqLabel.setBounds(labelArea);

   
    auto rightPanel = area.removeFromRight(300).reduced(4);
    feedbackTable.setBounds(rightPanel);

    
    auto buttonRow = area.removeFromBottom(60).reduced(4);
    int buttonWidth = buttonRow.getWidth() / 4;
    easyButton.setBounds(buttonRow.removeFromLeft(buttonWidth).reduced(4));
    mediumButton.setBounds(buttonRow.removeFromLeft(buttonWidth).reduced(4));
    hardButton.setBounds(buttonRow.removeFromLeft(buttonWidth).reduced(4));
    disableButton.setBounds(buttonRow.removeFromLeft(buttonWidth).reduced(4));

    
    spectrumAnalyzer->setBounds(area.reduced(4));
}



void ShowSafeAudioProcessorEditor::handleDifficultyButton(SpectrumAnalyzer::DifficultyLevel level)
{
    if (spectrumAnalyzer)
        spectrumAnalyzer->setDifficulty(level);
}


void ShowSafeAudioProcessorEditor::timerCallback()
{
    juce::File jsonFile("C:/Users/jamesdonkor/Windows/ShowSafe/Builds/VisualStudio2022/feedback.json");

    if (jsonFile.existsAsFile())
    {
        juce::var jsonVar = juce::JSON::parse(jsonFile);

        if (auto* obj = jsonVar.getDynamicObject())
        {
            float freq = (float)obj->getProperty("frequency");
            double timestamp = (double)obj->getProperty("timestamp");
            int band = obj->hasProperty("band") ? (int)obj->getProperty("band") : -1;

            static double lastLoggedTime = -1.0;

            if (freq > 20.0f && freq < 20000.0f)
            {
                
                freqLabel.setText("Peak Frequency: " + juce::String(freq, 1) + " Hz", juce::dontSendNotification);

                
                int peakIndex = static_cast<int>((freq / audioProcessor.getSampleRate()) * audioProcessor.getFFTSize());
                spectrumAnalyzer->setHighlightRange(peakIndex);

                
                if (timestamp != lastLoggedTime && band >= 0)
                {
                    juce::StringArray row;
                    row.add(juce::Time::getCurrentTime().toString(true, true));   
                    row.add(juce::String(freq, 1) + " Hz");                       
                    row.add("Band " + juce::String(band));                       

                    feedbackData.add(new juce::StringArray(row));
                    feedbackTable.updateContent();
                    feedbackTable.repaint();

                    lastLoggedTime = timestamp;
                }
            }
            else
            {
                freqLabel.setText("Waiting for input...", juce::dontSendNotification);
            }
        }
    }

    repaint();
}


int ShowSafeAudioProcessorEditor::getNumRows() {
    return feedbackData.size();
}

void ShowSafeAudioProcessorEditor::paintRowBackground(juce::Graphics& g, int rowNumber, int width, int height, bool rowIsSelected) {
    g.fillAll(rowIsSelected ? juce::Colours::darkblue : juce::Colours::darkgrey);
}

void ShowSafeAudioProcessorEditor::paintCell(juce::Graphics& g, int rowNumber, int columnId,
    int width, int height, bool rowIsSelected) {
    if (auto* row = feedbackData[rowNumber]) {
        g.setColour(juce::Colours::white);
        juce::String text;

        switch (columnId) {
        case TimeCol:  text = (*row)[0]; break;
        case FreqCol:  text = (*row)[1]; break;
        case BandCol:  text = (*row)[2]; break;
        }

        g.drawText(text, 2, 0, width - 4, height, juce::Justification::centredLeft);
    }
}


