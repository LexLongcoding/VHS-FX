#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "ui/VhsLookAndFeel.h"
#include "ui/CassetteView.h"
#include "ui/VfdDisplay.h"
#include "ui/KeySelector.h"

/** Fixed 1040x620 design canvas; the editor scales it to any window size. */
class MainPanel : public juce::Component
{
public:
    static constexpr int kWidth = 1040, kHeight = 620;

    explicit MainPanel (VhsFxAudioProcessor&);
    ~MainPanel() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::String id, label;
        juce::Colour accent;
        juce::Rectangle<int> cell;
        juce::Slider slider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void addKnob (const char* id, const juce::String& label, juce::Colour accent, juce::Rectangle<int> cell);
    void renderBackground();
    void paintStatic (juce::Graphics&);
    void selectPreset (int index);
    void loadUserPreset (const juce::String& name);
    void rebuildPresetMenu();
    void stepPreset (int delta);
    void showSaveDialog();
    void confirmDelete();
    void showDialog (const juce::String& title, const juce::String& message, const juce::String& okText,
                     bool withNameField, const juce::String& initialName,
                     std::function<void (const juce::String&)> onOk);

    static constexpr int kUserIdBase = 1000;

    VhsFxAudioProcessor& proc;
    VhsLookAndFeel lnf;

    CassetteView cassette;
    VfdDisplay vfd;
    KeySelector formatKeys, speedKeys;
    juce::ComboBox presetBox;
    juce::ArrowButton prevButton { "prev", 0.5f, juce::Colour (0xff6ff7e6) },
                      nextButton { "next", 0.0f, juce::Colour (0xff6ff7e6) };

    juce::TextButton saveButton { "SAVE" }, deleteButton { "DEL" };
    juce::StringArray userPresets;

    juce::Slider genKnob;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> genAttachment;

    std::vector<std::unique_ptr<Knob>> knobs;
    juce::Image background;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainPanel)
};

class VhsFxAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit VhsFxAudioProcessorEditor (VhsFxAudioProcessor&);
    ~VhsFxAudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    MainPanel panel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VhsFxAudioProcessorEditor)
};
