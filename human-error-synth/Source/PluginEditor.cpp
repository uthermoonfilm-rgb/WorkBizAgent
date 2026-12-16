#include "PluginEditor.h"
#include <map>

namespace col
{
const juce::Colour bg     { 0xff0a0a0d };
const juce::Colour panel  { 0xff14141a };
const juce::Colour edge   { 0xff26262f };
const juce::Colour text   { 0xffd9d6cf };
const juce::Colour dim    { 0xff6f6c75 };
const juce::Colour signal { 0xffff3b30 }; // the "error" red
static juce::Font mono (float size, bool bold = false)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), size,
                                          bold ? juce::Font::bold : juce::Font::plain));
}
}

// ============================================================== look and feel
HELookAndFeel::HELookAndFeel()
{
    setColour (juce::ComboBox::backgroundColourId, col::panel);
    setColour (juce::ComboBox::outlineColourId, col::edge);
    setColour (juce::ComboBox::textColourId, col::text);
    setColour (juce::ComboBox::arrowColourId, col::signal);
    setColour (juce::PopupMenu::backgroundColourId, col::panel);
    setColour (juce::PopupMenu::textColourId, col::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, col::signal);
    setColour (juce::TextButton::buttonColourId, col::panel);
    setColour (juce::TextButton::textColourOffId, col::text);
    setColour (juce::Slider::textBoxTextColourId, col::dim);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
    setDefaultSansSerifTypefaceName (juce::Font::getDefaultMonospacedFontName());
}

void HELookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                      float start, float end, juce::Slider&)
{
    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float ang = start + pos * (end - start);

    juce::Path track, value;
    track.addCentredArc (c.x, c.y, r - 2, r - 2, 0, start, end, true);
    value.addCentredArc (c.x, c.y, r - 2, r - 2, 0, start, ang, true);
    g.setColour (col::edge);
    g.strokePath (track, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (col::signal);
    g.strokePath (value, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour (col::panel.brighter (0.15f));
    g.fillEllipse (c.x - r * 0.62f, c.y - r * 0.62f, r * 1.24f, r * 1.24f);
    g.setColour (col::text);
    juce::Path tick;
    tick.addRectangle (-1.2f, -r * 0.6f, 2.4f, r * 0.32f);
    g.fillPath (tick, juce::AffineTransform::rotation (ang).translated (c.x, c.y));
}

void HELookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (6.0f, 10.0f);
    g.setColour (b.getToggleState() ? col::signal : col::edge);
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (b.getToggleState() ? col::bg : col::text);
    g.setFont (col::mono (13.0f));
    g.drawText (b.getButtonText(), r, juce::Justification::centred);
}

// ============================================================== editor
void HumanErrorEditor::addPanel (const juce::String& title, int columns, std::initializer_list<const char*> ids)
{
    Panel p;
    p.title = title;
    p.columns = columns;
    for (auto* id : ids)
    {
        Control c;
        c.paramId = id;
        auto* param = proc.apvts.getParameter (id);
        static const std::map<juce::String, juce::String> shortNames {
            { "fAttack", "Attack" }, { "fDecay", "Decay" }, { "fSustain", "Sustain" }, { "fRelease", "Release" },
            { "aAttack", "Attack" }, { "aDecay", "Decay" }, { "aSustain", "Sustain" }, { "aRelease", "Release" },
            { "lfoRate", "Rate" }, { "lfoPitch", "> Pitch" }, { "lfoFilter", "> Filter" },
            { "delayFb", "Feedback" }, { "osc2Semi", "Osc 2 Semi" }, { "keyTrack", "Key Track" } };
        auto it = shortNames.find (id);
        c.label = it != shortNames.end() ? it->second : param->getName (14);

        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (param))
        {
            c.combo = std::make_unique<juce::ComboBox>();
            c.combo->addItemList (choice->choices, 1);
            addAndMakeVisible (*c.combo);
            c.cAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, id, *c.combo);
        }
        else if (dynamic_cast<juce::AudioParameterBool*> (param) != nullptr)
        {
            c.toggle = std::make_unique<juce::ToggleButton> (c.label.toUpperCase());
            addAndMakeVisible (*c.toggle);
            c.bAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, id, *c.toggle);
        }
        else
        {
            c.slider = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow);
            c.slider->setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
            c.slider->setColour (juce::Slider::textBoxTextColourId, col::dim.brighter (0.4f));
            c.slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 16);
            c.slider->setPopupDisplayEnabled (false, false, nullptr);
            addAndMakeVisible (*c.slider);
            c.sAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, *c.slider);
        }
        p.controls.push_back ((int) controls.size());
        controls.push_back (std::move (c));
    }
    panels.push_back (std::move (p));
}

HumanErrorEditor::HumanErrorEditor (HumanErrorProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);

    addPanel ("SCULPT  //  MACROS - TURN THESE FIRST", 4, { "macroTone", "macroGrit", "macroSpace", "macroMotion" });
    addPanel ("OSCILLATORS", 6, { "osc1Wave", "osc2Wave", "osc2Semi", "osc2Fine", "oscMix", "fm",
                                  "sub", "noise", "unison", "detune" });
    addPanel ("FILTER / LADDER", 2, { "cutoff", "reso", "filterEnv", "keyTrack" });
    addPanel ("HUMAN ERROR", 1, { "drift", "drive", "crush" });
    addPanel ("FILTER ENV", 4, { "fAttack", "fDecay", "fSustain", "fRelease" });
    addPanel ("AMP ENV", 4, { "aAttack", "aDecay", "aSustain", "aRelease" });
    addPanel ("MOTION", 3, { "lfoRate", "lfoPitch", "lfoFilter", "glide", "mono" });
    addPanel ("SPACE", 3, { "delayTime", "delayMix", "delayFb", "reverbMix", "reverbSize", "volume" });

    for (int i = 0; i < proc.getNumPrograms(); ++i)
        presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedItemIndex();
        if (idx >= 0 && idx != proc.getCurrentProgram()) proc.setCurrentProgram (idx);
        shownProgram = proc.getCurrentProgram();
    };
    auto step = [this] (int d)
    {
        const int n = proc.getNumPrograms();
        proc.setCurrentProgram ((proc.getCurrentProgram() + d + n) % n);
        refreshPresetBox();
    };
    prevBtn.onClick = [step] { step (-1); };
    nextBtn.onClick = [step] { step (1); };
    mutateBtn.setTooltip ("Nudge every knob a little: a cousin of the current sound");
    errorBtn.setTooltip ("Roll a brand new patch (always playable)");
    mutateBtn.onClick = [this] { proc.randomise (false); };
    errorBtn.onClick  = [this] { proc.randomise (true); };
    errorBtn.setColour (juce::TextButton::buttonColourId, col::signal);
    errorBtn.setColour (juce::TextButton::textColourOffId, col::bg);
    addAndMakeVisible (mutateBtn);
    addAndMakeVisible (errorBtn);
    addAndMakeVisible (presetBox);
    addAndMakeVisible (prevBtn);
    addAndMakeVisible (nextBtn);
    refreshPresetBox();
    startTimerHz (5);

    setSize (1000, 740);
}

HumanErrorEditor::~HumanErrorEditor() { setLookAndFeel (nullptr); }

void HumanErrorEditor::refreshPresetBox()
{
    shownProgram = proc.getCurrentProgram();
    presetBox.setSelectedItemIndex (shownProgram, juce::dontSendNotification);
}

void HumanErrorEditor::timerCallback()
{
    if (proc.getCurrentProgram() != shownProgram) refreshPresetBox(); // host changed program
}

void HumanErrorEditor::paint (juce::Graphics& g)
{
    g.fillAll (col::bg);

    // faint scanlines: the machine world bleeding through
    g.setColour (juce::Colours::white.withAlpha (0.018f));
    for (int y = 0; y < getHeight(); y += 3) g.drawHorizontalLine (y, 0.0f, (float) getWidth());

    g.setColour (col::text);
    g.setFont (col::mono (28.0f, true));
    g.drawText ("HUMAN ERROR", 22, 14, 320, 34, juce::Justification::centredLeft);
    g.setColour (col::signal);
    g.fillRect (24, 50, 10, 3);
    g.setColour (col::dim);
    g.setFont (col::mono (11.0f));
    g.drawText ("UNAUTHORIZED SOUND  //  WHERE WE FADE", 40, 44, 360, 14, juce::Justification::centredLeft);

    g.setColour (col::panel);
    g.fillRoundedRectangle (dicePanel.toFloat(), 6.0f);
    g.setColour (col::edge);
    g.drawRoundedRectangle (dicePanel.toFloat().reduced (0.5f), 6.0f, 1.0f);
    g.setColour (col::signal);
    g.setFont (col::mono (11.0f, true));
    g.drawText ("DICE", dicePanel.getX() + 12, dicePanel.getY() + 6, 100, 16, juce::Justification::centredLeft);

    for (auto& p : panels)
    {
        g.setColour (col::panel);
        g.fillRoundedRectangle (p.bounds.toFloat(), 6.0f);
        g.setColour (col::edge);
        g.drawRoundedRectangle (p.bounds.toFloat().reduced (0.5f), 6.0f, 1.0f);
        g.setColour (p.title == "HUMAN ERROR" || p.title.startsWith ("SCULPT") ? col::signal : col::dim);
        g.setFont (col::mono (11.0f, true));
        g.drawText (p.title, p.bounds.getX() + 12, p.bounds.getY() + 6, p.bounds.getWidth() - 24, 16,
                    juce::Justification::centredLeft);

        g.setColour (col::text.withAlpha (0.8f));
        g.setFont (col::mono (10.5f));
        for (int idx : p.controls)
        {
            auto& c = controls[(size_t) idx];
            if (c.toggle) continue;
            g.drawText (c.label.toUpperCase(), c.bounds.getX(), c.bounds.getY(), c.bounds.getWidth(), 14,
                        juce::Justification::centred);
        }
    }
}

void HumanErrorEditor::resized()
{
    auto area = getLocalBounds().reduced (14);
    auto top = area.removeFromTop (54);
    auto presetArea = top.removeFromRight (360).withSizeKeepingCentre (360, 30);
    nextBtn.setBounds (presetArea.removeFromRight (30));
    presetArea.removeFromRight (4);
    prevBtn.setBounds (presetArea.removeFromLeft (30));
    presetArea.removeFromLeft (4);
    presetBox.setBounds (presetArea);
    area.removeFromTop (6);

    const int gap = 10;
    auto macroRow = area.removeFromTop (130);
    area.removeFromTop (gap);
    dicePanel = macroRow.removeFromRight (230);
    {
        auto d = dicePanel.reduced (12).withTrimmedTop (18);
        mutateBtn.setBounds (d.removeFromTop (d.getHeight() / 2).reduced (0, 4));
        errorBtn.setBounds (d.reduced (0, 4));
    }
    macroRow.removeFromRight (gap);
    auto row1 = area.removeFromTop ((area.getHeight() - gap) / 2);
    area.removeFromTop (gap);
    auto row2 = area;

    auto place = [&] (Panel& p, juce::Rectangle<int> r)
    {
        p.bounds = r;
        auto inner = r.reduced (8).withTrimmedTop (18);
        const int n = (int) p.controls.size();
        const int cols = p.columns;
        const int rows = (n + cols - 1) / cols;
        const int cw = inner.getWidth() / cols;
        const int chh = inner.getHeight() / rows;
        for (int i = 0; i < n; ++i)
        {
            auto& c = controls[(size_t) p.controls[(size_t) i]];
            juce::Rectangle<int> cell (inner.getX() + (i % cols) * cw, inner.getY() + (i / cols) * chh, cw, chh);
            c.bounds = cell;
            auto body = cell.withTrimmedTop (14).reduced (4, 2);
            if (c.slider) c.slider->setBounds (body);
            if (c.combo)  c.combo->setBounds (body.withSizeKeepingCentre (body.getWidth(), 26));
            if (c.toggle) c.toggle->setBounds (cell.withSizeKeepingCentre (cell.getWidth(), 44));
        }
    };

    place (panels[0], macroRow);
    const int w = row1.getWidth();
    place (panels[1], row1.removeFromLeft ((int) (w * 0.56f)));
    row1.removeFromLeft (gap);
    place (panels[3], row1.removeFromRight ((int) (w * 0.12f)));
    row1.removeFromRight (gap);
    place (panels[2], row1);

    const int w2 = row2.getWidth();
    place (panels[4], row2.removeFromLeft ((int) (w2 * 0.25f)));
    row2.removeFromLeft (gap);
    place (panels[5], row2.removeFromLeft ((int) (w2 * 0.25f)));
    row2.removeFromLeft (gap);
    place (panels[6], row2.removeFromLeft ((int) (w2 * 0.21f)));
    row2.removeFromLeft (gap);
    place (panels[7], row2);
}
