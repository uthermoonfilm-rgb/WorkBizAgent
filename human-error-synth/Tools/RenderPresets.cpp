// Offline renderer: plays a short phrase through every factory preset and writes WAVs.
// Usage: HumanErrorRender <output-folder>
#include "../Source/PluginProcessor.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include "../Source/PluginEditor.h"

struct Note { double beat; int note; double len; float vel; };

static std::vector<Note> phraseFor (const juce::String& name)
{
    auto chords = [] (std::vector<std::vector<int>> cs, double len)
    {
        std::vector<Note> v;
        for (size_t i = 0; i < cs.size(); ++i)
            for (int n : cs[i]) v.push_back ({ i * len, n, len * 0.95, 0.8f });
        return v;
    };
    if (name == "Basement 808")
        return { {0,33,1.5,1}, {2,33,0.5,0.9f}, {2.75,36,0.75,0.9f}, {4,31,1.5,1}, {6,28,1.5,1} };
    if (name == "Machine Hum" || name == "Concrete Sub")
    {
        std::vector<Note> v; // rolling 16th offbeat techno bass
        const int line[] { 33, 33, 45, 33, 33, 33, 45, 36 };
        for (int i = 0; i < 32; ++i) if (i % 4 != 0) v.push_back ({ i * 0.25, line[i % 8], 0.2, 0.9f });
        return v;
    }
    if (name == "Warehouse Acid" || name == "Rubber Acid")
    {
        std::vector<Note> v;
        const int line[] { 36, 36, 48, 39, 36, 43, 36, 46, 36, 48, 36, 41, 39, 36, 51, 36 };
        for (int i = 0; i < 32; ++i)
            v.push_back ({ i * 0.25, line[i % 16], (i % 3 == 0) ? 0.3 : 0.2, (i % 4 == 2) ? 1.0f : 0.7f });
        return v;
    }
    if (name == "Ghost Choir" || name == "Signal Lost" || name == "Last Human" || name == "Halo Saw Pad" || name == "Scanner Sweep")
        return chords ({ {57, 60, 64, 67}, {53, 57, 60, 64}, {55, 59, 62, 66}, {52, 55, 59, 62} }, 2.0);
    if (name == "Resistance Stab" || name == "Dub Chord")
    {
        std::vector<Note> v;
        const double hits[] { 0.5, 1.75, 3.0, 4.5, 5.75, 7.0 };
        for (double h : hits) for (int n : { 57, 60, 64, 67 }) v.push_back ({ h, n, 0.25, 0.9f });
        return v;
    }
    if (name == "Chrome Arp" || name == "Fried Pluck")
    {
        std::vector<Note> v;
        const int arp[] { 0, 3, 7, 10, 12, 10, 7, 3 };
        for (int i = 0; i < 32; ++i) v.push_back ({ i * 0.25, 57 + arp[i % 8] + (i >= 16 ? -4 : 0), 0.2, 0.85f });
        return v;
    }
    if (name == "Glass Halo" || name == "Toy Ritual" || name == "Wire Bell" || name == "Lullaby Static")
        return { {0,76,0.5,0.8f}, {0.75,79,0.5,0.7f}, {1.5,83,0.5,0.8f}, {2.5,81,1,0.7f},
                 {4,76,0.5,0.8f}, {4.75,79,0.5,0.7f}, {5.5,86,0.5,0.8f}, {6.5,84,1,0.7f} };
    // leads: Blown Speaker, Siren Signal, Overclock, Init
    return { {0,64,0.5,1}, {0.75,64,0.25,0.8f}, {1,67,0.5,1}, {2,71,0.75,1}, {3,69,0.5,0.9f},
             {4,64,1.0,1}, {5.5,62,0.5,0.9f}, {6,64,1.5,1} };
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File outDir (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());
    outDir.createDirectory();

    { // UI snapshot for review
        HumanErrorProcessor snapProc;
        snapProc.setCurrentProgram (7);
        std::unique_ptr<juce::AudioProcessorEditor> ed (snapProc.createEditor());
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
        auto f = outDir.getChildFile ("ui.png");
        f.deleteFile();
        juce::FileOutputStream os (f);
        juce::PNGImageFormat().writeImageToStream (img, os);
    }

    const double sr = 44100.0, bpm = 140.0;
    const int block = 256;
    HumanErrorProcessor proc;

    const int numPresets = proc.getNumPrograms();
    auto setP = [&proc] (const char* id, float v)
    {
        if (auto* rp = proc.apvts.getParameter (id)) rp->setValueNotifyingHost (rp->convertTo0to1 (v));
    };
    for (int p = 0; p < numPresets + 5; ++p)
    {
        juce::String name, phrase;
        if (p < numPresets) { proc.setCurrentProgram (p); name = phrase = proc.getProgramName (p); }
        else if (p == numPresets)     { proc.setCurrentProgram (7);  setP ("macroGrit", 1); setP ("macroSpace", 0.7f);
                                        name = "MACRO Acid + Grit + Space"; phrase = "Warehouse Acid"; }
        else if (p == numPresets + 1) { proc.setCurrentProgram (12); setP ("macroTone", -0.7f); setP ("macroMotion", 1);
                                        name = "MACRO Last Human dark + Motion"; phrase = "Last Human"; }
        else
        {
            proc.setCurrentProgram (0);
            juce::Random::getSystemRandom().setSeed (p);
            proc.randomise (true);
            name = "ERROR roll " + juce::String (p - numPresets - 1);
            phrase = (p % 2) ? "Ghost Choir" : "Init";
        }
        proc.prepareToPlay (sr, block);
        const auto notes = phraseFor (phrase);

        const double spb = 60.0 / bpm;
        double endBeat = 0;
        for (auto& n : notes) endBeat = std::max (endBeat, n.beat + n.len);
        const int total = (int) ((endBeat * spb + 2.5) * sr);

        juce::MidiBuffer all;
        for (auto& n : notes)
        {
            all.addEvent (juce::MidiMessage::noteOn (1, n.note, n.vel), (int) (n.beat * spb * sr));
            all.addEvent (juce::MidiMessage::noteOff (1, n.note), (int) ((n.beat + n.len) * spb * sr));
        }

        juce::AudioBuffer<float> out (2, total);
        juce::AudioBuffer<float> buf (2, block);
        for (int pos = 0; pos < total; pos += block)
        {
            const int n = std::min (block, total - pos);
            buf.setSize (2, n, false, false, true);
            juce::MidiBuffer m;
            for (const auto meta : all)
                if (meta.samplePosition >= pos && meta.samplePosition < pos + n)
                    m.addEvent (meta.getMessage(), meta.samplePosition - pos);
            proc.processBlock (buf, m);
            for (int c = 0; c < 2; ++c) out.copyFrom (c, pos, buf, c, 0, n);
        }

        const float peak = out.getMagnitude (0, total);
        const float rms = (out.getRMSLevel (0, 0, total) + out.getRMSLevel (1, 0, total)) * 0.5f;
        bool bad = false;
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < total; ++i) if (! std::isfinite (out.getSample (c, i))) bad = true;
        std::printf ("%-18s peak %.3f  rms %.3f %s\n", name.toRawUTF8(), peak, rms, bad ? "NaN!" : "");

        auto file = outDir.getChildFile (juce::String (p + 1).paddedLeft ('0', 2) + "_" + name.replace (" + ", "_").replace (" ", "_") + ".wav");
        file.deleteFile();
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (file), sr, 2, 24, {}, 0));
        if (w) w->writeFromAudioSampleBuffer (out, 0, total);
    }
    return 0;
}
