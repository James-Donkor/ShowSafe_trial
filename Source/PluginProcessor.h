#pragma once

#include <JuceHeader.h>

// ================================================================
// Global FFT Constants
constexpr int fftOrder = 11;             // 2^11 = 2048 samples
constexpr int fftSize = 1 << fftOrder;  // 2048
extern float lastPeakFreq;
extern int peakHoldCount;
extern const int peakHoldThreshold;



//==============================================================================
class ShowSafeAudioProcessor : public juce::AudioProcessor
{
public:
    //==============================================================================
    ShowSafeAudioProcessor();
    ~ShowSafeAudioProcessor() override;

    //==============================================================================
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

#ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
#endif

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // FFT accessors
    const float* getFFTData() const noexcept { return fftData; }
    int getFFTSize() const noexcept { return fftSize; }

    std::atomic<float> detectedFrequency{ 0.0f };

private:
    //==============================================================================
    // FFT + DSP Members
    juce::dsp::FFT forwardFFT{ fftOrder };
    juce::dsp::WindowingFunction<float> window{ fftSize, juce::dsp::WindowingFunction<float>::hann };

    float fifo[fftSize] = {};
    float fftData[2 * fftSize] = {};
    int fifoIndex = 0;
    bool nextFFTBlockReady = false;
    double sampleRate = 44100.0;

    void pushNextSampleIntoFifo(float sample);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ShowSafeAudioProcessor)
};
