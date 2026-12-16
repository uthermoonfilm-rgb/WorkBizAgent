#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "Voice.h"

struct Preset
{
    const char* name;
    std::vector<std::pair<const char*, float>> values;
};

class HumanErrorProcessor : public juce::AudioProcessor
{
public:
    HumanErrorProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Human Error"; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 6.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static const std::vector<Preset>& presets();
    void randomise (bool wild); // false = MUTATE (nudge), true = ERROR (new patch)

private:
    void handleMidi (const juce::MidiMessage&);
    void startNote (int note, float vel);
    void stopNote (int note);
    he::VoiceParams snapshot();
    float param (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    static constexpr int kVoices = 8;
    std::array<he::Voice, kVoices> voices;
    std::vector<int> heldNotes;
    float lastPitch = -1.0f;
    float bendSemis = 0.0f, modWheel = 0.0f;
    bool sustain = false;
    std::vector<int> sustained;

    juce::Random rng;
    double sr = 44100.0;
    float lfoPhase = 0, driftWalk = 0, driftTarget = 0;
    int driftCounter = 0;

    // fx
    float crushHoldL = 0, crushHoldR = 0, crushCounter = 0;
    juce::AudioBuffer<float> delayBuf;
    int delayWrite = 0;
    float delaySmoothed = 0.25f;
    float dlLpL = 0, dlLpR = 0;
    juce::Reverb reverb;
    juce::SmoothedValue<float> cutoffSmoothed;

    int currentProgram = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HumanErrorProcessor)
};
