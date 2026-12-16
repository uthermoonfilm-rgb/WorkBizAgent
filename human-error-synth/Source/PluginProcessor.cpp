#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

// ============================================================== parameters
juce::AudioProcessorValueTreeState::ParameterLayout HumanErrorProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    const juce::StringArray waves { "Saw", "Square", "Triangle", "Sine" };

    auto fl = [&] (const char* id, const char* name, float lo, float hi, float def, float centre = -1.0f)
    {
        juce::NormalisableRange<float> r (lo, hi);
        if (centre > 0) r.setSkewForCentre (centre);
        const juce::String sid (id);
        auto fmt = [sid] (float v, int) -> juce::String
        {
            if (sid == "cutoff")   return v >= 1000 ? juce::String (v / 1000.0f, 1) + " kHz" : juce::String ((int) v) + " Hz";
            if (sid == "lfoRate")  return juce::String (v, 2) + " Hz";
            if (sid == "volume")   return juce::String (v, 1) + " dB";
            if (sid == "osc2Fine") return juce::String ((int) std::round (v)) + " ct";
            if (sid == "filterEnv") return juce::String ((int) std::round (v * 100)) + "%";
            if (sid.endsWith ("Attack") || sid.endsWith ("Decay") || sid.endsWith ("Release") || sid == "glide")
                return v < 1.0f ? juce::String ((int) std::round (v * 1000)) + " ms" : juce::String (v, 2) + " s";
            return juce::String ((int) std::round (v * 100)) + "%";
        };
        p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, r, def,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (fmt)));
    };
    auto ch = [&] (const char* id, const char* name, juce::StringArray c, int def)
    { p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, c, def)); };
    auto in = [&] (const char* id, const char* name, int lo, int hi, int def)
    { p.push_back (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { id, 1 }, name, lo, hi, def)); };

    ch ("osc1Wave", "Osc 1 Wave", waves, 0);
    ch ("osc2Wave", "Osc 2 Wave", waves, 0);
    in ("osc2Semi", "Osc 2 Semi", -24, 24, 0);
    fl ("osc2Fine", "Osc 2 Fine", -50.0f, 50.0f, 7.0f);
    fl ("oscMix", "Osc Mix", 0, 1, 0.5f);
    fl ("fm", "FM", 0, 1, 0);
    fl ("sub", "Sub", 0, 1, 0.2f);
    fl ("noise", "Noise", 0, 1, 0);
    in ("unison", "Unison", 1, he::kMaxUnison, 3);
    fl ("detune", "Detune", 0, 1, 0.25f);
    fl ("drift", "Drift", 0, 1, 0.3f);

    fl ("cutoff", "Cutoff", 20.0f, 18000.0f, 3000.0f, 1000.0f);
    fl ("reso", "Resonance", 0, 1, 0.25f);
    fl ("filterEnv", "Filter Env", -1, 1, 0.3f);
    fl ("keyTrack", "Key Track", 0, 1, 0.5f);

    fl ("fAttack", "Filter Attack", 0.001f, 5.0f, 0.005f, 0.3f);
    fl ("fDecay", "Filter Decay", 0.005f, 5.0f, 0.4f, 0.5f);
    fl ("fSustain", "Filter Sustain", 0, 1, 0.3f);
    fl ("fRelease", "Filter Release", 0.005f, 8.0f, 0.4f, 0.6f);
    fl ("aAttack", "Amp Attack", 0.001f, 5.0f, 0.005f, 0.3f);
    fl ("aDecay", "Amp Decay", 0.005f, 5.0f, 0.3f, 0.5f);
    fl ("aSustain", "Amp Sustain", 0, 1, 0.8f);
    fl ("aRelease", "Amp Release", 0.005f, 8.0f, 0.3f, 0.6f);

    fl ("lfoRate", "LFO Rate", 0.05f, 20.0f, 4.0f, 2.0f);
    fl ("lfoPitch", "LFO > Pitch", 0, 1, 0);
    fl ("lfoFilter", "LFO > Filter", 0, 1, 0);
    fl ("glide", "Glide", 0.0f, 2.0f, 0.0f, 0.2f);
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "mono", 1 }, "Mono", false));

    fl ("drive", "Drive", 0, 1, 0.1f);
    fl ("crush", "Crush", 0, 1, 0);

    ch ("delayTime", "Delay Time", { "1/16", "1/8", "1/8 D", "1/4", "1/4 D" }, 2);
    fl ("delayMix", "Delay Mix", 0, 1, 0.15f);
    fl ("delayFb", "Delay Feedback", 0, 0.95f, 0.35f);
    fl ("reverbMix", "Reverb Mix", 0, 1, 0.2f);
    fl ("reverbSize", "Reverb Size", 0, 1, 0.6f);
    fl ("volume", "Volume", -24.0f, 6.0f, -3.0f);

    return { p.begin(), p.end() };
}

// ============================================================== presets
const std::vector<Preset>& HumanErrorProcessor::presets()
{
    static const std::vector<Preset> list {
        { "Init", {} },
        { "Blown Speaker", { {"osc2Fine",12}, {"unison",7}, {"detune",0.55f}, {"cutoff",6000}, {"reso",0.15f},
            {"filterEnv",0.2f}, {"drive",0.85f}, {"aAttack",0.003f}, {"aSustain",0.9f}, {"aRelease",0.15f},
            {"sub",0.3f}, {"reverbMix",0.15f}, {"delayMix",0.12f}, {"drift",0.2f} } },
        { "Glass Halo", { {"osc1Wave",3}, {"osc2Wave",3}, {"osc2Semi",19}, {"osc2Fine",0}, {"fm",0.55f}, {"oscMix",0.15f},
            {"unison",2}, {"detune",0.08f}, {"cutoff",9000}, {"reso",0.05f}, {"filterEnv",0.1f}, {"sub",0},
            {"aAttack",0.002f}, {"aDecay",1.2f}, {"aSustain",0.15f}, {"aRelease",1.5f},
            {"reverbMix",0.45f}, {"reverbSize",0.85f}, {"delayMix",0.25f}, {"drift",0.15f}, {"drive",0.05f} } },
        { "Ghost Choir", { {"osc2Wave",2}, {"osc2Fine",9}, {"unison",5}, {"detune",0.3f}, {"noise",0.12f},
            {"cutoff",700}, {"reso",0.45f}, {"filterEnv",0.15f}, {"lfoRate",0.2f}, {"lfoFilter",0.25f},
            {"aAttack",1.2f}, {"aDecay",1.0f}, {"aSustain",0.85f}, {"aRelease",2.5f}, {"fAttack",1.5f},
            {"reverbMix",0.6f}, {"reverbSize",0.95f}, {"drift",0.5f}, {"drive",0.15f} } },
        { "Basement 808", { {"osc1Wave",3}, {"oscMix",0}, {"unison",1}, {"sub",0.4f}, {"cutoff",2500}, {"reso",0},
            {"filterEnv",0}, {"keyTrack",0}, {"mono",1}, {"glide",0.08f}, {"aAttack",0.001f}, {"aDecay",1.2f},
            {"aSustain",0.55f}, {"aRelease",0.25f}, {"drive",0.7f}, {"reverbMix",0}, {"delayMix",0},
            {"drift",0.05f}, {"volume",1} } },
        { "Toy Ritual", { {"volume",2}, {"osc1Wave",2}, {"osc2Wave",3}, {"osc2Semi",24}, {"osc2Fine",0}, {"oscMix",0.3f}, {"fm",0.2f},
            {"unison",1}, {"sub",0}, {"cutoff",5000}, {"filterEnv",0}, {"aAttack",0.001f}, {"aDecay",0.35f},
            {"aSustain",0}, {"aRelease",0.4f}, {"crush",0.45f}, {"drift",0.6f}, {"lfoRate",5.5f},
            {"lfoPitch",0.02f}, {"reverbMix",0.35f}, {"delayMix",0.2f} } },
        { "Siren Signal", { {"osc1Wave",1}, {"osc2Wave",1}, {"osc2Fine",5}, {"unison",1}, {"mono",1}, {"glide",0.12f},
            {"cutoff",3500}, {"reso",0.3f}, {"lfoRate",6}, {"lfoPitch",0.08f}, {"drive",0.45f},
            {"delayMix",0.3f}, {"reverbMix",0.25f} } },
        { "Warehouse Acid", { {"oscMix",0}, {"unison",1}, {"sub",0}, {"cutoff",350}, {"reso",0.82f},
            {"filterEnv",0.65f}, {"keyTrack",0.3f}, {"fAttack",0.001f}, {"fDecay",0.22f}, {"fSustain",0},
            {"fRelease",0.1f}, {"aAttack",0.001f}, {"aDecay",0.3f}, {"aSustain",0.7f}, {"aRelease",0.08f},
            {"mono",1}, {"glide",0.05f}, {"drive",0.55f}, {"delayMix",0.18f}, {"reverbMix",0.1f}, {"drift",0.1f} } },
        { "Resistance Stab", { {"volume",-1}, {"osc2Wave",1}, {"osc2Fine",6}, {"unison",3}, {"detune",0.2f}, {"cutoff",900},
            {"reso",0.5f}, {"filterEnv",0.45f}, {"fDecay",0.18f}, {"fSustain",0}, {"aAttack",0.001f},
            {"aDecay",0.35f}, {"aSustain",0}, {"aRelease",0.3f}, {"delayMix",0.4f}, {"delayFb",0.6f},
            {"reverbMix",0.35f}, {"reverbSize",0.8f} } },
        { "Machine Hum", { {"volume",-1}, {"osc2Wave",1}, {"osc2Semi",-12}, {"oscMix",0.4f}, {"unison",1}, {"sub",0.5f},
            {"cutoff",220}, {"reso",0.35f}, {"filterEnv",0.45f}, {"fDecay",0.12f}, {"fSustain",0},
            {"aAttack",0.001f}, {"aDecay",0.2f}, {"aSustain",0.6f}, {"aRelease",0.06f}, {"drive",0.35f},
            {"reverbMix",0}, {"delayMix",0}, {"mono",1} } },
        { "Signal Lost", { {"osc1Wave",2}, {"osc2Fine",15}, {"unison",4}, {"detune",0.35f}, {"cutoff",1800},
            {"reso",0.2f}, {"aAttack",0.6f}, {"aSustain",0.9f}, {"aRelease",2.0f}, {"crush",0.55f},
            {"drift",0.8f}, {"lfoRate",0.3f}, {"lfoPitch",0.03f}, {"reverbMix",0.5f} } },
        { "Chrome Arp", { {"volume",0}, {"osc2Semi",12}, {"oscMix",0.3f}, {"unison",5}, {"detune",0.3f}, {"cutoff",500},
            {"reso",0.3f}, {"filterEnv",0.7f}, {"fAttack",0.001f}, {"fDecay",0.15f}, {"fSustain",0},
            {"aDecay",0.2f}, {"aSustain",0}, {"aRelease",0.2f}, {"delayMix",0.3f}, {"delayTime",0},
            {"reverbMix",0.25f} } },
        { "Last Human", { {"osc2Wave",1}, {"osc2Fine",8}, {"unison",2}, {"detune",0.15f}, {"drift",0.7f},
            {"cutoff",2200}, {"reso",0.2f}, {"filterEnv",0.25f}, {"lfoRate",0.5f}, {"lfoFilter",0.1f},
            {"aAttack",0.02f}, {"aSustain",0.8f}, {"aRelease",0.6f}, {"reverbMix",0.3f} } },
        { "Overclock", { {"osc2Semi",-12}, {"unison",7}, {"detune",0.7f}, {"mono",1}, {"glide",0.15f},
            {"cutoff",3000}, {"reso",0.3f}, {"drive",0.9f}, {"reverbMix",0.2f} } },
    };
    return list;
}

// ============================================================== processor
HumanErrorProcessor::HumanErrorProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
}

bool HumanErrorProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void HumanErrorProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    for (auto& v : voices) { v.prepare (sampleRate); v.kill(); }
    delayBuf.setSize (2, (int) (sampleRate * 3.0) + 1);
    delayBuf.clear();
    delayWrite = 0;
    reverb.setSampleRate (sampleRate);
    reverb.reset();
    cutoffSmoothed.reset (sampleRate, 0.02);
    cutoffSmoothed.setCurrentAndTargetValue (param ("cutoff"));
    heldNotes.clear();
    sustained.clear();
}

he::VoiceParams HumanErrorProcessor::snapshot()
{
    he::VoiceParams p;
    p.osc1Wave = (int) param ("osc1Wave");
    p.osc2Wave = (int) param ("osc2Wave");
    p.osc2Semi = param ("osc2Semi");
    p.osc2Fine = param ("osc2Fine");
    p.oscMix = param ("oscMix");
    p.fm = param ("fm");
    p.sub = param ("sub");
    p.noise = param ("noise");
    p.unison = (int) param ("unison");
    p.detune = param ("detune");
    p.drift = param ("drift");
    p.cutoff = cutoffSmoothed.getCurrentValue();
    p.reso = param ("reso");
    p.filterEnv = param ("filterEnv");
    p.keyTrack = param ("keyTrack");
    p.glideTime = param ("glide");
    p.lfoPitch = juce::jmin (1.0f, param ("lfoPitch") + modWheel * 0.15f);
    p.lfoFilter = param ("lfoFilter");
    p.bend = bendSemis;
    return p;
}

void HumanErrorProcessor::startNote (int note, float vel)
{
    const bool mono = param ("mono") > 0.5f;
    const bool glideOn = param ("glide") > 0.001f;

    if (mono)
    {
        heldNotes.erase (std::remove (heldNotes.begin(), heldNotes.end(), note), heldNotes.end());
        heldNotes.push_back (note);
        auto& v = voices[0];
        const bool legato = v.isGate();
        v.noteOn (note, vel, (legato || glideOn) && v.isActive() ? v.pitch() : (glideOn ? lastPitch : -1.0f), legato, rng);
        lastPitch = (float) note;
        return;
    }

    he::Voice* target = nullptr;
    for (auto& v : voices) if (! v.isActive()) { target = &v; break; }
    if (target == nullptr) // steal the oldest released voice, else the oldest
    {
        for (auto& v : voices)
            if (! v.isGate() && (target == nullptr || v.getAge() > target->getAge())) target = &v;
        if (target == nullptr)
            for (auto& v : voices)
                if (target == nullptr || v.getAge() > target->getAge()) target = &v;
    }
    target->noteOn (note, vel, glideOn ? lastPitch : -1.0f, false, rng);
    lastPitch = (float) note;
}

void HumanErrorProcessor::stopNote (int note)
{
    if (param ("mono") > 0.5f)
    {
        heldNotes.erase (std::remove (heldNotes.begin(), heldNotes.end(), note), heldNotes.end());
        auto& v = voices[0];
        if (v.note() != note) return;
        if (! heldNotes.empty()) // fall back to the previous held note, legato
        {
            v.noteOn (heldNotes.back(), 0.8f, v.pitch(), true, rng);
            lastPitch = (float) heldNotes.back();
        }
        else v.noteOff();
        return;
    }
    for (auto& v : voices)
        if (v.isGate() && v.note() == note) v.noteOff();
}

void HumanErrorProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isNoteOn())
    {
        sustained.erase (std::remove (sustained.begin(), sustained.end(), m.getNoteNumber()), sustained.end());
        startNote (m.getNoteNumber(), m.getFloatVelocity());
    }
    else if (m.isNoteOff())
    {
        if (sustain) sustained.push_back (m.getNoteNumber());
        else stopNote (m.getNoteNumber());
    }
    else if (m.isPitchWheel())
        bendSemis = (float) (m.getPitchWheelValue() - 8192) / 8192.0f * 2.0f;
    else if (m.isControllerOfType (1))
        modWheel = (float) m.getControllerValue() / 127.0f;
    else if (m.isSustainPedalOn())
        sustain = true;
    else if (m.isSustainPedalOff())
    {
        sustain = false;
        for (int n : sustained) stopNote (n);
        sustained.clear();
    }
    else if (m.isAllNotesOff() || m.isAllSoundOff())
    {
        for (auto& v : voices) v.kill();
        heldNotes.clear();
        sustained.clear();
    }
}

void HumanErrorProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    const int numSamples = buffer.getNumSamples();
    const int numCh = buffer.getNumChannels();
    if (numCh == 0) return;

    float* L = buffer.getWritePointer (0);
    float* R = numCh > 1 ? buffer.getWritePointer (1) : nullptr;
    juce::HeapBlock<float> monoR;
    if (R == nullptr) { monoR.calloc ((size_t) numSamples); R = monoR.get(); }

    juce::ADSR::Parameters ampP { param ("aAttack"), param ("aDecay"), param ("aSustain"), param ("aRelease") };
    juce::ADSR::Parameters fltP { param ("fAttack"), param ("fDecay"), param ("fSustain"), param ("fRelease") };
    for (auto& v : voices) v.setEnvelopes (ampP, fltP);

    // control-rate modulation (per 32-sample chunk)
    const float lfoInc = param ("lfoRate") / (float) sr;
    cutoffSmoothed.setTargetValue (param ("cutoff"));

    auto renderRange = [&] (int start, int end)
    {
        int pos = start;
        while (pos < end)
        {
            const int n = juce::jmin (32, end - pos);
            cutoffSmoothed.skip (n);
            const float lfo = std::sin (he::kTwoPi * lfoPhase);
            lfoPhase = he::wrap (lfoPhase + lfoInc * (float) n);

            // slow random walk = analog drift
            driftCounter += n;
            if (driftCounter > (int) (sr * 0.25)) { driftCounter = 0; driftTarget = rng.nextFloat() * 2.0f - 1.0f; }
            driftWalk += (driftTarget - driftWalk) * 0.01f;

            const auto vp = snapshot();
            for (auto& v : voices) v.render (L + pos, R + pos, n, vp, lfo, driftWalk, rng);
            pos += n;
        }
    };

    int cursor = 0;
    for (const auto meta : midi)
    {
        const int t = juce::jlimit (0, numSamples, meta.samplePosition);
        renderRange (cursor, t);
        handleMidi (meta.getMessage());
        cursor = t;
    }
    renderRange (cursor, numSamples);

    // ------------------------------------------------ character: drive + crush
    const float drive = param ("drive");
    const float crush = param ("crush");
    const float pre = 1.0f + drive * drive * 24.0f;
    const float post = 1.0f / (1.0f + drive * 1.6f);
    const float hold = 1.0f + crush * crush * 24.0f;
    const float levels = std::exp2 (16.0f - crush * 12.0f);

    for (int i = 0; i < numSamples; ++i)
    {
        float l = L[i] * 0.5f, r = R[i] * 0.5f;
        if (drive > 0.001f) { l = std::tanh (l * pre) * post; r = std::tanh (r * pre) * post; }
        if (crush > 0.001f)
        {
            if (++crushCounter >= hold) { crushCounter -= hold; crushHoldL = l; crushHoldR = r; }
            l = std::round (crushHoldL * levels) / levels;
            r = std::round (crushHoldR * levels) / levels;
        }
        L[i] = l; R[i] = r;
    }

    // ------------------------------------------------ ping-pong delay (tempo synced)
    double bpm = 128.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto b = pos->getBpm()) bpm = *b;
    static const float beatsTable[] { 0.25f, 0.5f, 0.75f, 1.0f, 1.5f };
    const float delaySecs = juce::jmin (2.9f, (float) (60.0 / bpm) * beatsTable[juce::jlimit (0, 4, (int) param ("delayTime"))]);
    const float dMix = param ("delayMix"), fb = param ("delayFb");
    const int dlen = delayBuf.getNumSamples();
    auto* dL = delayBuf.getWritePointer (0);
    auto* dR = delayBuf.getWritePointer (1);

    for (int i = 0; i < numSamples; ++i)
    {
        delaySmoothed += (delaySecs - delaySmoothed) * 0.0005f;
        float rp = (float) delayWrite - delaySmoothed * (float) sr;
        while (rp < 0) rp += (float) dlen;
        const int i0 = (int) rp, i1 = (i0 + 1) % dlen;
        const float fr = rp - (float) i0;
        const float yl = dL[i0] + (dL[i1] - dL[i0]) * fr;
        const float yr = dR[i0] + (dR[i1] - dR[i0]) * fr;
        dlLpL += (yl - dlLpL) * 0.35f; // darken repeats
        dlLpR += (yr - dlLpR) * 0.35f;
        const float in = (L[i] + R[i]) * 0.5f;
        dL[delayWrite] = in + dlLpR * fb;  // cross-feed = ping-pong
        dR[delayWrite] = dlLpL * fb;
        delayWrite = (delayWrite + 1) % dlen;
        L[i] += dlLpL * dMix;
        R[i] += dlLpR * dMix;
    }

    // ------------------------------------------------ reverb
    const float rMix = param ("reverbMix");
    if (rMix > 0.001f)
    {
        juce::Reverb::Parameters rp;
        rp.roomSize = 0.5f + 0.49f * param ("reverbSize");
        rp.damping = 0.45f;
        rp.wetLevel = rMix * 0.6f;
        rp.dryLevel = 1.0f - rMix * 0.5f;
        rp.width = 1.0f;
        reverb.setParameters (rp);
        reverb.processStereo (L, R, numSamples);
    }

    // ------------------------------------------------ output + soft safety limit
    const float gain = juce::Decibels::decibelsToGain (param ("volume"));
    for (int i = 0; i < numSamples; ++i)
    {
        auto safe = [] (float x)
        {
            const float a = std::abs (x);
            return a < 0.8f ? x : std::copysign (0.8f + 0.2f * std::tanh ((a - 0.8f) / 0.2f), x);
        };
        L[i] = safe (L[i] * gain);
        R[i] = safe (R[i] * gain);
    }
    if (numCh == 1)
        for (int i = 0; i < numSamples; ++i) L[i] = 0.5f * (L[i] + R[i]);
}

// ============================================================== programs / state
int HumanErrorProcessor::getNumPrograms() { return (int) presets().size(); }

const juce::String HumanErrorProcessor::getProgramName (int index)
{
    return juce::isPositiveAndBelow (index, getNumPrograms()) ? presets()[(size_t) index].name : "";
}

void HumanErrorProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, getNumPrograms())) return;
    currentProgram = index;
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            rp->setValueNotifyingHost (rp->getDefaultValue());
    for (const auto& [id, value] : presets()[(size_t) index].values)
        if (auto* rp = apvts.getParameter (id))
            rp->setValueNotifyingHost (rp->convertTo0to1 (value));
}

void HumanErrorProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void HumanErrorProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentProgram = tree.getProperty ("program", 0);
            apvts.replaceState (tree);
        }
}

juce::AudioProcessorEditor* HumanErrorProcessor::createEditor() { return new HumanErrorEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HumanErrorProcessor(); }
