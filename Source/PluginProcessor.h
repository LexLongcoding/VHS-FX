#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "dsp/VhsEngine.h"

namespace ParamID
{
    inline constexpr const char* format      = "format";
    inline constexpr const char* speed       = "speed";
    inline constexpr const char* generations = "generations";
    inline constexpr const char* saturation  = "saturation";
    inline constexpr const char* noise       = "noise";
    inline constexpr const char* noiseColor  = "noiseColor";
    inline constexpr const char* wow         = "wow";
    inline constexpr const char* flutter     = "flutter";
    inline constexpr const char* dropouts    = "dropouts";
    inline constexpr const char* tracking    = "tracking";
    inline constexpr const char* headSwitch  = "headSwitch";
    inline constexpr const char* bandwidth   = "bandwidth";
    inline constexpr const char* crosstalk   = "crosstalk";
    inline constexpr const char* width       = "width";
    inline constexpr const char* mix         = "mix";
    inline constexpr const char* output      = "output";
}

class VhsFxAudioProcessor : public juce::AudioProcessor,
                            private juce::AsyncUpdater
{
public:
    VhsFxAudioProcessor();
    ~VhsFxAudioProcessor() override { cancelPendingUpdate(); }

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    using AudioProcessor::processBlockBypassed;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.15; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // ---- user presets (message thread) ----------------------------------
    static juce::File getUserPresetDirectory();
    juce::StringArray getUserPresetNames() const;
    bool saveUserPreset (const juce::String& name);
    bool loadUserPreset (const juce::String& name);
    bool deleteUserPreset (const juce::String& name);
    bool userPresetExists (const juce::String& name) const;
    juce::String getCurrentPresetName() const { return currentPresetName; }
    bool isCurrentPresetUser() const noexcept { return currentPresetIsUser; }

    // ---- read by the UI (message thread) -------------------------------
    float getLevel (int ch) const noexcept { return ch == 0 ? meterL.load() : meterR.load(); }
    float getActivity() const noexcept     { return activity.load(); }
    bool  isTapeRolling() const noexcept   { return rolling.load(); }
    float getCounterSeconds() const noexcept { return counterSeconds.load(); }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void pullParams();

    vhs::Engine engine;
    vhs::Params params;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
    juce::AudioBuffer<float> work;
    int maxBlock = 512;

    // ---- latency reporting --------------------------------------------
    // Every tape generation delays the signal by vhs::TapeStage::kBaseDelaySec (the
    // wow/flutter delay line), plus the oversampling filters. The total is reported to
    // the host so it can line the track up. The engine pads every generation setting to
    // the 10-generation delay, so this value is constant and never changes mid-playback.
    int computeLatency() const;
    void handleAsyncUpdate() override;
    std::atomic<int> wantedLatency { 0 };

    // Delay line matching the reported latency, so host bypass stays in time.
    void pushBypassHistory (const juce::AudioBuffer<float>& buffer, int numIn, int numSamples);
    juce::AudioBuffer<float> bypassHistory;
    int bypassWrite = 0;
    double sr = 44100.0;
    int currentProgram = 0;
    juce::String currentPresetName;
    bool currentPresetIsUser = false;

    struct Raw
    {
        std::atomic<float>* format{}, *speed{}, *generations{}, *saturation{}, *noise{}, *noiseColor{},
                          *wow{}, *flutter{}, *dropouts{}, *tracking{}, *headSwitch{}, *bandwidth{},
                          *crosstalk{}, *width{}, *mix{}, *output{};
    } raw;

    std::atomic<float> meterL { 0.0f }, meterR { 0.0f };
    std::atomic<float> activity { 0.0f };
    std::atomic<bool>  rolling { false };
    std::atomic<float> counterSeconds { 0.0f };
    int  signalHoldSamples = 0;
    float activityHold = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VhsFxAudioProcessor)
};
