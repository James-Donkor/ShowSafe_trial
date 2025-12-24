#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <fstream>   // for std::ofstream
#include <juce_data_structures/juce_data_structures.h>



float lastPeakFreq = 0.0f;
int peakHoldCount = 0;
const int peakHoldThreshold = 3;

//take out old frequencies
const float magnitudeThreshold = 0.02f;  // was 0.01f
const float silenceThreshold = 0.02f;    // was 0.005f


void resetFeedbackFile() {
    juce::File jsonFile("C:/Users/jamesdonkor/Windows/ShowSafe/Builds/VisualStudio2022/feedback.json");

    // Construct JSON with correct JUCE types
    juce::DynamicObject::Ptr root = new juce::DynamicObject();
    root->setProperty("channel", 0);
    root->setProperty("frequency", 0.0);
    root->setProperty("timestamp", 0.0);

    juce::var jsonVar(static_cast<juce::DynamicObject*>(root.get()));
    jsonFile.replaceWithText(juce::JSON::toString(jsonVar));
    
}




//==============================================================================
ShowSafeAudioProcessor::ShowSafeAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor(BusesProperties()
#if ! JucePlugin_IsMidiEffect
#if ! JucePlugin_IsSynth
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
#endif
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)
#endif
    )
#endif
{
    resetFeedbackFile();

}

ShowSafeAudioProcessor::~ShowSafeAudioProcessor() 
{
    resetFeedbackFile();
}

//==============================================================================
const juce::String ShowSafeAudioProcessor::getName() const {
    return JucePlugin_Name;
}

bool ShowSafeAudioProcessor::acceptsMidi() const {
#if JucePlugin_WantsMidiInput
    return true;
#else
    return false;
#endif
}

bool ShowSafeAudioProcessor::producesMidi() const {
#if JucePlugin_ProducesMidiOutput
    return true;
#else
    return false;
#endif
}

bool ShowSafeAudioProcessor::isMidiEffect() const {
#if JucePlugin_IsMidiEffect
    return true;
#else
    return false;
#endif
}

double ShowSafeAudioProcessor::getTailLengthSeconds() const {
    return 0.0;
}

int ShowSafeAudioProcessor::getNumPrograms() {
    return 1;
}

int ShowSafeAudioProcessor::getCurrentProgram() {
    return 0;
}

void ShowSafeAudioProcessor::setCurrentProgram(int) {}
const juce::String ShowSafeAudioProcessor::getProgramName(int) { return {}; }
void ShowSafeAudioProcessor::changeProgramName(int, const juce::String&) {}

//==============================================================================
void ShowSafeAudioProcessor::prepareToPlay(double newSampleRate, int samplesPerBlock)
{
    juce::ignoreUnused(samplesPerBlock);
    sampleRate = newSampleRate;
}

void ShowSafeAudioProcessor::releaseResources() {}

#ifndef JucePlugin_PreferredChannelConfigurations
bool ShowSafeAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
#if JucePlugin_IsMidiEffect
    juce::ignoreUnused(layouts);
    return true;
#else
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

#if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
#endif

    return true;
#endif
}
#endif

void ShowSafeAudioProcessor::pushNextSampleIntoFifo(float sample)
{
    if (fifoIndex == fftSize) return;

    fifo[fifoIndex++] = sample;

    if (fifoIndex == fftSize)
    {
        std::copy(std::begin(fifo), std::end(fifo), fftData);
        window.multiplyWithWindowingTable(fftData, fftSize);
        forwardFFT.performFrequencyOnlyForwardTransform(fftData);
        fifoIndex = 0;
        nextFFTBlockReady = true;
    }
}

void ShowSafeAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    auto totalNumInputChannels = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    // Clear unused output channels
    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    auto* readChannel = buffer.getReadPointer(0); // Use input channel 0
    auto numSamples = buffer.getNumSamples();

    // Feed samples into FIFO for FFT
    for (int i = 0; i < numSamples; ++i)
        pushNextSampleIntoFifo(readChannel[i]);

    // Optional passthrough: copy input to output
    for (int channel = 0; channel < totalNumOutputChannels; ++channel)
    {
        auto* writePtr = buffer.getWritePointer(channel);
        for (int i = 0; i < numSamples; ++i)
            writePtr[i] = buffer.getReadPointer(channel)[i];
    }

    // If FFT data is ready, analyze it
    if (nextFFTBlockReady)
    {
        float peakValue = 0.0f;
        int peakIndex = 0;

        for (int i = 0; i < fftSize / 2; ++i)
        {
            if (fftData[i] > peakValue)
            {
                peakValue = fftData[i];
                peakIndex = i;
            }
        }

        float frequency = (peakIndex * sampleRate) / fftSize;
        detectedFrequency.store(frequency);

        DBG("🔥 Peak Frequency: " << frequency << " Hz");

        if (fftData[peakIndex] < magnitudeThreshold)
        {
            DBG("📉 Peak too weak — resetting hold");
            peakHoldCount = 0;
            lastPeakFreq = 0.0f;
        }
        else if (std::abs(frequency - lastPeakFreq) < 50.0f)
        {
            peakHoldCount++;
        }
        else
        {
            peakHoldCount = 0;
            lastPeakFreq = frequency;
        }

        // 👇 Additional check: RMS drop-off means nothing is feeding back
        float currentRMS = std::sqrt(std::accumulate(fftData, fftData + (fftSize / 2), 0.0f) / (fftSize / 2));
        if (currentRMS < silenceThreshold)
        {
            DBG("🛑 RMS too low — clearing frequency tracking");
            peakHoldCount = 0;
            lastPeakFreq = 0.0f;

            detectedFrequency.store(0.0f); 

            return; // skip writing to JSON
        }


        if (peakHoldCount >= peakHoldThreshold && frequency > 50.0f && frequency < 20000.0f)
        {
            double timestamp = juce::Time::getCurrentTime().toMilliseconds() / 1000.0;


            DBG("📤 Writing JSON timestamp: " << timestamp);

            juce::File jsonFile("C:/Users/jamesdonkor/Windows/ShowSafe/Builds/VisualStudio2022/feedback.json");
            juce::DynamicObject::Ptr root = new juce::DynamicObject();
            root->setProperty("channel", 0);
            root->setProperty("frequency", frequency);
            root->setProperty("timestamp", timestamp);

            juce::var jsonVar(static_cast<juce::DynamicObject*>(root.get()));
            jsonFile.replaceWithText(juce::JSON::toString(jsonVar));

            DBG("📤 Wrote to feedback.json: " << frequency << " Hz @ " << timestamp << " s");
            peakHoldCount = 0;
        }


        nextFFTBlockReady = false;
    }
}



//==============================================================================
bool ShowSafeAudioProcessor::hasEditor() const {
    return true;
}

juce::AudioProcessorEditor* ShowSafeAudioProcessor::createEditor() {
    return new ShowSafeAudioProcessorEditor(*this);
}

//==============================================================================
void ShowSafeAudioProcessor::getStateInformation(juce::MemoryBlock& destData) {}

void ShowSafeAudioProcessor::setStateInformation(const void* data, int sizeInBytes) {}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ShowSafeAudioProcessor();
}


