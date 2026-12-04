#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

namespace
{
juce::AudioParameterFloatAttributes percent()
{
    return juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + "%"; })
        .withValueFromStringFunction ([] (const juce::String& s) { return s.getFloatValue() / 100.0f; });
}

std::unique_ptr<juce::AudioParameterFloat> pct (const char* id, const char* name, float def)
{
    return std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name,
                                                         juce::NormalisableRange<float> (0.0f, 1.0f), def, percent());
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout VhsFxAudioProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { ParamID::format, 1 }, "Format",
                                                              juce::StringArray { "Hi-Fi", "Linear" }, 1));
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { ParamID::speed, 1 }, "Tape Speed",
                                                              juce::StringArray { "SP", "LP", "EP" }, 0));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamID::generations, 1 }, "Generations",
        juce::NormalisableRange<float> (1.0f, 10.0f, 1.0f), 3.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (
            [] (float v, int) { return "Gen " + juce::String (juce::roundToInt (v)); })));

    layout.add (pct (ParamID::saturation, "Saturation",  0.25f));
    layout.add (pct (ParamID::noise,      "Tape Noise",  0.18f));
    layout.add (pct (ParamID::noiseColor, "Noise Color", 0.50f));
    layout.add (pct (ParamID::wow,        "Wow",         0.12f));
    layout.add (pct (ParamID::flutter,    "Flutter",     0.10f));
    layout.add (pct (ParamID::dropouts,   "Dropouts",    0.05f));
    layout.add (pct (ParamID::tracking,   "Tracking",    0.00f));
    layout.add (pct (ParamID::headSwitch, "Head Switch", 0.20f));
    layout.add (pct (ParamID::bandwidth,  "Bandwidth",   0.50f));
    layout.add (pct (ParamID::crosstalk,  "Crosstalk",   0.20f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamID::width, 1 }, "Stereo Width", juce::NormalisableRange<float> (0.0f, 2.0f), 1.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (
            [] (float v, int) { return v < 0.005f ? juce::String ("Mono") : juce::String (juce::roundToInt (v * 100.0f)) + "%"; })));

    layout.add (pct (ParamID::mix, "Dry/Wet", 1.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamID::output, 1 }, "Output", juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (
            [] (float v, int) { return juce::String (v, 1) + " dB"; }).withLabel ("dB")));

    return layout;
}

VhsFxAudioProcessor::VhsFxAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    raw.format      = apvts.getRawParameterValue (ParamID::format);
    raw.speed       = apvts.getRawParameterValue (ParamID::speed);
    raw.generations = apvts.getRawParameterValue (ParamID::generations);
    raw.saturation  = apvts.getRawParameterValue (ParamID::saturation);
    raw.noise       = apvts.getRawParameterValue (ParamID::noise);
    raw.noiseColor  = apvts.getRawParameterValue (ParamID::noiseColor);
    raw.wow         = apvts.getRawParameterValue (ParamID::wow);
    raw.flutter     = apvts.getRawParameterValue (ParamID::flutter);
    raw.dropouts    = apvts.getRawParameterValue (ParamID::dropouts);
    raw.tracking    = apvts.getRawParameterValue (ParamID::tracking);
    raw.headSwitch  = apvts.getRawParameterValue (ParamID::headSwitch);
    raw.bandwidth   = apvts.getRawParameterValue (ParamID::bandwidth);
    raw.crosstalk   = apvts.getRawParameterValue (ParamID::crosstalk);
    raw.width       = apvts.getRawParameterValue (ParamID::width);
    raw.mix         = apvts.getRawParameterValue (ParamID::mix);
    raw.output      = apvts.getRawParameterValue (ParamID::output);
    currentPresetName = presets::list[0].name;
}

bool VhsFxAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void VhsFxAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    maxBlock = juce::jmax (1, samplesPerBlock);

    // 2x oversampling around the whole engine keeps the saturation alias-free.
    oversampler = std::make_unique<juce::dsp::Oversampling<float>> (
        2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
    oversampler->initProcessing ((size_t) maxBlock);
    // room for the largest possible latency (10 generations) plus margin
    const int maxLatency = juce::roundToInt (oversampler->getLatencyInSamples())
                         + (int) std::ceil (vhs::TapeStage::kBaseDelaySec * vhs::kMaxGenerations * sampleRate) + 64;
    bypassHistory.setSize (2, maxLatency + juce::jmax (maxBlock, 4096) * 2, false, true, false);
    bypassWrite = 0;

    work.setSize (2, maxBlock, false, true, false);

    pullParams();
    engine.setParams (params);
    engine.prepare (sampleRate * 2.0);

    wantedLatency.store (computeLatency());
    setLatencySamples (wantedLatency.load());
}

int VhsFxAudioProcessor::computeLatency() const
{
    const int gens = juce::jlimit (1, vhs::kMaxGenerations, juce::roundToInt (raw.generations->load()));
    const double osLatency = oversampler != nullptr ? (double) oversampler->getLatencyInSamples() : 0.0;
    return juce::roundToInt (osLatency + gens * vhs::TapeStage::kBaseDelaySec * sr);
}

void VhsFxAudioProcessor::handleAsyncUpdate()
{
    const int l = wantedLatency.load();
    if (l != getLatencySamples())
        setLatencySamples (l);
}

void VhsFxAudioProcessor::pushBypassHistory (const juce::AudioBuffer<float>& buffer, int numIn, int n)
{
    const int size = bypassHistory.getNumSamples();
    if (size == 0 || numIn == 0) return;
    for (int c = 0; c < 2; ++c)
    {
        const float* src = buffer.getReadPointer (juce::jmin (c, numIn - 1));
        float* dst = bypassHistory.getWritePointer (c);
        int w = bypassWrite;
        for (int i = 0; i < n; ++i) { dst[w] = src[i]; if (++w == size) w = 0; }
    }
    bypassWrite = (bypassWrite + n) % size;
}

void VhsFxAudioProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    const int numIn = getTotalNumInputChannels(), numOut = getTotalNumOutputChannels();
    const int n = buffer.getNumSamples();
    const int size = bypassHistory.getNumSamples();
    if (n == 0 || numIn == 0 || size == 0) return;
    if (n + getLatencySamples() > size) return;   // absurdly large host block: plain pass-through

    const int startWrite = bypassWrite;
    pushBypassHistory (buffer, numIn, n);

    // output = input delayed by the reported latency, so bypass doesn't jump in time
    const int latency = juce::jmax (0, getLatencySamples());
    for (int c = 0; c < numOut; ++c)
    {
        const float* hist = bypassHistory.getReadPointer (juce::jmin (c, 1));
        float* out = buffer.getWritePointer (c);
        int r = ((startWrite - latency) % size + size) % size;
        for (int i = 0; i < n; ++i) { out[i] = hist[r]; if (++r == size) r = 0; }
    }
}

void VhsFxAudioProcessor::pullParams()
{
    params.format      = raw.format->load() < 0.5f ? vhs::Format::HiFi : vhs::Format::Linear;
    params.speed       = (vhs::Speed) juce::jlimit (0, 2, juce::roundToInt (raw.speed->load()));
    params.generations = raw.generations->load();
    params.saturation  = raw.saturation->load();
    params.noise       = raw.noise->load();
    params.noiseColor  = raw.noiseColor->load();
    params.wow         = raw.wow->load();
    params.flutter     = raw.flutter->load();
    params.dropouts    = raw.dropouts->load();
    params.tracking    = raw.tracking->load();
    params.headSwitch  = raw.headSwitch->load();
    params.bandwidth   = raw.bandwidth->load();
    params.crosstalk   = raw.crosstalk->load();
    params.width       = raw.width->load();
    params.mix         = raw.mix->load();
    params.outputDb    = raw.output->load();
}

void VhsFxAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    const int total  = buffer.getNumSamples();
    for (int c = numIn; c < numOut; ++c) buffer.clear (c, 0, total);
    if (total == 0 || numIn == 0 || oversampler == nullptr) return;

    pullParams();
    engine.setParams (params);

    const int latencyNow = computeLatency();
    if (latencyNow != wantedLatency.load())
    {
        wantedLatency.store (latencyNow);
        triggerAsyncUpdate();
    }
    pushBypassHistory (buffer, numIn, total);   // keeps bypass seamless when the host engages it

    // "Is the tape rolling?" — host transport or audible input.
    bool hostPlaying = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            hostPlaying = pos->getIsPlaying();

    float peakIn = 0.0f;
    for (int c = 0; c < numIn; ++c) peakIn = juce::jmax (peakIn, buffer.getMagnitude (c, 0, total));
    if (peakIn > 0.0005f) signalHoldSamples = (int) (sr * 0.4);
    else                  signalHoldSamples = juce::jmax (0, signalHoldSamples - total);

    const bool isRolling = hostPlaying || signalHoldSamples > 0;
    rolling.store (isRolling);
    if (isRolling) counterSeconds.store (counterSeconds.load() + (float) (total / sr));

    // process in chunks no larger than the oversampler was prepared for
    float peak[2] = { 0.0f, 0.0f };
    float act = 0.0f;
    for (int start = 0; start < total; start += maxBlock)
    {
        const int n = juce::jmin (maxBlock, total - start);
        work.copyFrom (0, 0, buffer, 0, start, n);
        work.copyFrom (1, 0, buffer, numIn > 1 ? 1 : 0, start, n);

        juce::dsp::AudioBlock<float> block (work.getArrayOfWritePointers(), 2, (size_t) n);
        auto up = oversampler->processSamplesUp (block);
        engine.process (up.getChannelPointer (0), up.getChannelPointer (1), (int) up.getNumSamples());
        oversampler->processSamplesDown (block);
        act = juce::jmax (act, engine.getActivity());

        if (numOut > 1)
        {
            buffer.copyFrom (0, start, work, 0, 0, n);
            buffer.copyFrom (1, start, work, 1, 0, n);
        }
        else
        {
            buffer.copyFrom (0, start, work.getReadPointer (0), n, 0.5f);
            buffer.addFrom  (0, start, work.getReadPointer (1), n, 0.5f);
        }
        peak[0] = juce::jmax (peak[0], work.getMagnitude (0, 0, n));
        peak[1] = juce::jmax (peak[1], work.getMagnitude (1, 0, n));
    }

    // meters: instant attack, ~300 ms release
    const float rel = std::exp (-(float) total / (float) (0.3 * sr));
    meterL.store (juce::jmax (peak[0], meterL.load() * rel));
    meterR.store (juce::jmax (peak[1], meterR.load() * rel));

    activityHold = juce::jmax (act, activityHold * std::exp (-(float) total / (float) (0.15 * sr)));
    activity.store (activityHold);
}

//==============================================================================
int VhsFxAudioProcessor::getNumPrograms() { return presets::count; }

const juce::String VhsFxAudioProcessor::getProgramName (int index)
{
    return juce::isPositiveAndBelow (index, presets::count) ? juce::String (presets::list[index].name) : juce::String();
}

void VhsFxAudioProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, presets::count)) return;
    currentProgram = index;
    currentPresetName = presets::list[index].name;
    currentPresetIsUser = false;
    const auto& p = presets::list[index];

    auto set = [this] (const char* id, float value)
    {
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (value));
    };
    set (ParamID::format, (float) p.format);
    set (ParamID::speed, (float) p.speed);
    set (ParamID::generations, p.generations);
    set (ParamID::saturation, p.saturation);
    set (ParamID::noise, p.noise);
    set (ParamID::noiseColor, p.noiseColor);
    set (ParamID::wow, p.wow);
    set (ParamID::flutter, p.flutter);
    set (ParamID::dropouts, p.dropouts);
    set (ParamID::tracking, p.tracking);
    set (ParamID::headSwitch, p.headSwitch);
    set (ParamID::bandwidth, p.bandwidth);
    set (ParamID::crosstalk, p.crosstalk);
    set (ParamID::width, p.width);
    set (ParamID::mix, p.mix);
    set (ParamID::output, p.output);
}

//==============================================================================
void VhsFxAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    state.setProperty ("presetName", currentPresetName, nullptr);
    state.setProperty ("presetIsUser", currentPresetIsUser, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void VhsFxAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentProgram = juce::jlimit (0, presets::count - 1, (int) tree.getProperty ("program", 0));
            currentPresetName = tree.getProperty ("presetName", presets::list[currentProgram].name).toString();
            currentPresetIsUser = (bool) tree.getProperty ("presetIsUser", false);
            apvts.replaceState (tree);
        }
}

//==============================================================================
// User presets: one XML file per preset (same format as the plugin state).
//   Windows: %APPDATA%\VHS FX\Presets
//   macOS:   ~/Library/Application Support/VHS FX/Presets
//   Linux:   ~/.config/VHS FX/Presets
namespace { const juce::String presetExt (".vhsfx"); }

juce::File VhsFxAudioProcessor::getUserPresetDirectory()
{
    auto base = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    base = base.getChildFile ("Application Support");
   #endif
    return base.getChildFile ("VHS FX").getChildFile ("Presets");
}

juce::StringArray VhsFxAudioProcessor::getUserPresetNames() const
{
    juce::StringArray names;
    for (const auto& f : getUserPresetDirectory().findChildFiles (juce::File::findFiles, false, "*" + presetExt))
        names.add (f.getFileNameWithoutExtension());
    names.sortNatural();
    return names;
}

bool VhsFxAudioProcessor::userPresetExists (const juce::String& name) const
{
    return getUserPresetDirectory().getChildFile (juce::File::createLegalFileName (name) + presetExt).existsAsFile();
}

bool VhsFxAudioProcessor::saveUserPreset (const juce::String& rawName)
{
    const auto name = juce::File::createLegalFileName (rawName.trim());
    if (name.isEmpty()) return false;

    auto dir = getUserPresetDirectory();
    if (! dir.isDirectory() && ! dir.createDirectory()) return false;

    auto state = apvts.copyState();
    state.setProperty ("presetName", name, nullptr);
    auto xml = state.createXml();
    if (xml == nullptr || ! xml->writeTo (dir.getChildFile (name + presetExt))) return false;

    currentPresetName = name;
    currentPresetIsUser = true;
    return true;
}

bool VhsFxAudioProcessor::loadUserPreset (const juce::String& name)
{
    const auto file = getUserPresetDirectory().getChildFile (juce::File::createLegalFileName (name) + presetExt);
    auto xml = juce::XmlDocument::parse (file);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return false;

    auto tree = juce::ValueTree::fromXml (*xml);
    tree.removeProperty ("program", nullptr);
    tree.removeProperty ("presetName", nullptr);
    tree.removeProperty ("presetIsUser", nullptr);

    // apply parameter by parameter so the host sees the changes (automation / undo)
    for (int i = 0; i < tree.getNumChildren(); ++i)
    {
        const auto child = tree.getChild (i);
        const auto id = child.getProperty ("id").toString();
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 ((float) child.getProperty ("value", 0.0)));
    }

    currentPresetName = name;
    currentPresetIsUser = true;
    return true;
}

bool VhsFxAudioProcessor::deleteUserPreset (const juce::String& name)
{
    const auto file = getUserPresetDirectory().getChildFile (juce::File::createLegalFileName (name) + presetExt);
    const bool ok = file.existsAsFile() && file.deleteFile();
    if (ok && currentPresetIsUser && currentPresetName == name)
        currentPresetIsUser = false;
    return ok;
}

juce::AudioProcessorEditor* VhsFxAudioProcessor::createEditor() { return new VhsFxAudioProcessorEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VhsFxAudioProcessor(); }
