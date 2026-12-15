#include "PluginProcessor.h"
#include "PluginEditor.h"

#include "Modules/Oscillator.h"
#include "Modules/Output.h"

#include "juce_audio_basics/juce_audio_basics.h"
#include <memory>

//==============================================================================
ModularSynthProcessor::ModularSynthProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
    const int oscId = modularGraph_.addModule(std::make_unique<Oscillator>());
    const int outId = modularGraph_.addModule(std::make_unique<Output>());
    modularGraph_.connect({ oscId, 0, outId, 0 });
}

ModularSynthProcessor::~ModularSynthProcessor() {}

//==============================================================================
const juce::String ModularSynthProcessor::getName() const
{
    return JucePlugin_Name;
}

bool ModularSynthProcessor::acceptsMidi() const
{
    return true;
}

bool ModularSynthProcessor::producesMidi() const
{
    return false;
}

bool ModularSynthProcessor::isMidiEffect() const
{
    return false;
}

double ModularSynthProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int ModularSynthProcessor::getNumPrograms()
{
    return 1; // NB: some hosts don't cope very well if you tell them there are 0
              // programs, so this should be at least 1, even if you're not really
              // implementing programs.
}

int ModularSynthProcessor::getCurrentProgram()
{
    return 0;
}

void ModularSynthProcessor::setCurrentProgram(int index)
{
    juce::ignoreUnused(index);
}

const juce::String ModularSynthProcessor::getProgramName(int index)
{
    juce::ignoreUnused(index);
    return {};
}

void ModularSynthProcessor::changeProgramName(int index, const juce::String& newName)
{
    juce::ignoreUnused(index, newName);
}

//==============================================================================
void ModularSynthProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    modularGraph_.prepare(sampleRate, samplesPerBlock);
    compiledGraph_.compile(modularGraph_, sampleRate, samplesPerBlock);
}

void ModularSynthProcessor::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any
    // spare memory, etc.
}

bool ModularSynthProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    // This is the place where you check if the layout is supported.
    // In this template code we only support mono or stereo.
    // Some plugin hosts, such as certain GarageBand versions, will only
    // load plugins that support stereo bus layouts.

    const int outputChannels = layouts.getMainOutputChannelSet().size();

    if (outputChannels < 1 || outputChannels > 8)
        return false;

    return true;
}

void ModularSynthProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                         juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    compiledGraph_.process(numSamples);
    compiledGraph_.copyOutputToBuffer(buffer, numSamples);

    return;

    /*
    int totalNumInputChannels = getTotalNumInputChannels();
    int totalNumOutputChannels = getTotalNumOutputChannels();

    // In case we have more outputs than inputs, this code clears any output
    // channels that didn't contain input data, (because these aren't
    // guaranteed to be empty - they may contain garbage).
    // This is here to avoid people getting screaming feedback
    // when they first compile a plugin, but obviously you don't need to keep
    // this code if your algorithm always overwrites all the output channels.
    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    // This is the place where you'd normally do the guts of your plugin's
    // audio processing...
    // Make sure to reset the state if your inner loop is processing
    // the samples and the outer loop is handling the channels.
    // Alternatively, you can process the samples with the channels
    // interleaved by keeping the same state.
    for (int channel = 0; channel < totalNumInputChannels; ++channel)
    {
        auto* channelData = buffer.getWritePointer(channel);
        juce::ignoreUnused(channelData);
        // ..do something to the data...
    }
    */
}

//==============================================================================
bool ModularSynthProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* ModularSynthProcessor::createEditor()
{
    return new ModularSynthEditor(*this);
}

//==============================================================================
void ModularSynthProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    // You should use this method to store your parameters in the memory block.
    // You could do that either as raw data, or use the XML or ValueTree classes
    // as intermediaries to make it easy to save and load complex data.
    juce::ignoreUnused(destData);
}

void ModularSynthProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    // You should use this method to restore your parameters from this memory
    // block, whose contents will have been created by the getStateInformation()
    // call.
    juce::ignoreUnused(data, sizeInBytes);
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ModularSynthProcessor();
}
