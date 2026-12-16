#pragma once
#include "PluginProcessor.h"

class HELookAndFeel : public juce::LookAndFeel_V4
{
public:
    HELookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float start, float end, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
};

class HumanErrorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit HumanErrorEditor (HumanErrorProcessor&);
    ~HumanErrorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Control
    {
        juce::String paramId, label;
        std::unique_ptr<juce::Slider> slider;
        std::unique_ptr<juce::ComboBox> combo;
        std::unique_ptr<juce::ToggleButton> toggle;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sAtt;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> cAtt;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bAtt;
        juce::Rectangle<int> bounds;
    };
    struct Panel
    {
        juce::String title;
        std::vector<int> controls; // indices into controls
        int columns = 4;
        juce::Rectangle<int> bounds;
    };

    void addPanel (const juce::String& title, int columns, std::initializer_list<const char*> ids);
    void timerCallback() override;
    void refreshPresetBox();

    HumanErrorProcessor& proc;
    HELookAndFeel lnf;
    std::vector<Control> controls;
    std::vector<Panel> panels;
    juce::ComboBox presetBox;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" };
    juce::TextButton mutateBtn { "MUTATE" }, errorBtn { "ERROR" };
    juce::Rectangle<int> dicePanel;
    int shownProgram = -1;
};
