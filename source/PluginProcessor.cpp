#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace {
constexpr int presetCount = 228;
const std::array<const char*, 16> roots{
    "Nyabinghi Dawn", "Kingston Dub", "Red Earth", "Congo Moon", "Dubwise Sub", "Lion's Step", "Roots Ritual", "Golden Hour",
    "Savanna Pulse", "Mystic Market", "Bass Garden", "Dread Carnival", "Sunset Skank", "Echo Nomad", "Riddim Machine", "One Drop Dream"
};
float presetValue(int index, int lane, float lo, float hi) {
    const auto x = std::sin((float(index + 1) * 12.9898f + float(lane) * 78.233f)) * 43758.5453f;
    return lo + (hi - lo) * (x - std::floor(x));
}
}

juce::AudioProcessorValueTreeState::ParameterLayout RastamanchikAudioProcessor::createParameters() {
    using P = juce::AudioParameterFloat;
    using C = juce::AudioParameterChoice;
    juce::AudioProcessorValueTreeState::ParameterLayout p;
    p.add(std::make_unique<P>("attack", "Attack", juce::NormalisableRange<float>(0.005f, 2.0f, 0.001f, 0.35f), 0.025f));
    p.add(std::make_unique<P>("decay", "Decay", juce::NormalisableRange<float>(0.01f, 3.0f, 0.001f, 0.4f), 0.32f));
    p.add(std::make_unique<P>("sustain", "Sustain", 0.0f, 1.0f, 0.72f));
    p.add(std::make_unique<P>("release", "Release", juce::NormalisableRange<float>(0.01f, 4.0f, 0.001f, 0.4f), 0.28f));
    p.add(std::make_unique<P>("cutoff", "Filter", juce::NormalisableRange<float>(80.0f, 16000.0f, 1.0f, 0.35f), 4800.0f));
    p.add(std::make_unique<P>("resonance", "Resonance", 0.1f, 1.2f, 0.28f));
    p.add(std::make_unique<P>("drive", "Drive", 0.0f, 1.0f, 0.25f));
    p.add(std::make_unique<P>("sub", "Sub", 0.0f, 1.0f, 0.48f));
    p.add(std::make_unique<P>("width", "Stereo Width", 0.0f, 1.0f, 0.45f));
    p.add(std::make_unique<P>("chorus", "Chorus", 0.0f, 1.0f, 0.35f));
    p.add(std::make_unique<P>("delay", "Dub Delay", 0.0f, 1.0f, 0.38f));
    p.add(std::make_unique<P>("reverb", "Reverb", 0.0f, 1.0f, 0.25f));
    p.add(std::make_unique<juce::AudioParameterBool>("chorusOn", "Chorus On", false));
    p.add(std::make_unique<juce::AudioParameterBool>("delayOn", "Delay On", false));
    p.add(std::make_unique<juce::AudioParameterBool>("reverbOn", "Reverb On", false));
    p.add(std::make_unique<P>("master", "Master", 0.0f, 1.0f, 0.72f));
    p.add(std::make_unique<P>("lfoRate", "LFO Rate", 0.05f, 12.0f, 0.8f));
    p.add(std::make_unique<P>("lfoDepth", "LFO Depth", 0.0f, 1.0f, 0.0f));
    p.add(std::make_unique<C>("wave", "Oscillator", juce::StringArray{"Saw", "Pulse", "Triangle", "Sine"}, 0));
    return p;
}

RastamanchikAudioProcessor::RastamanchikAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "STATE", createParameters()) {
    for (auto& sample : scopeBuffer)
        sample.store(0.0f, std::memory_order_relaxed);
}

bool RastamanchikAudioProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::mono() || l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}
void RastamanchikAudioProcessor::prepareToPlay(double sr, int) {
    sampleRate = sr;
    juce::dsp::ProcessSpec spec{sr, 512, (juce::uint32)getTotalNumOutputChannels()};
    filterL.prepare(spec); filterR.prepare(spec); chorus.prepare(spec); delay.prepare(spec);
    oscPhaseA = oscPhaseB = 0.0f;
    filterL.setType(juce::dsp::StateVariableTPTFilterType::lowpass); filterR.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    chorus.setCentreDelay(14.0f); chorus.setRate(0.23f); chorus.setDepth(0.18f); chorus.setFeedback(0.0f); chorus.setMix(1.0f);
    delay.setMaximumDelayInSamples((int)sr * 2); delay.setDelay((float)sr * 0.375f);
    juce::dsp::Reverb::Parameters rp; rp.roomSize = 0.55f; rp.damping = 0.5f; rp.wetLevel = 0.28f; rp.dryLevel = 1.0f; reverb.setParameters(rp);
    adsr.setSampleRate(sr);
}
void RastamanchikAudioProcessor::setCurrentProgram(int i) {
    currentPreset = juce::jlimit(0, presetCount - 1, i);
    const int preset = currentPreset;
    auto set = [this](const char* id, float v) { if (auto* p = parameters.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(v)); };
    set("attack", presetValue(preset, 0, 0.008f, 0.38f)); set("decay", presetValue(preset, 1, 0.08f, 1.8f));
    set("sustain", presetValue(preset, 2, 0.35f, 0.95f)); set("release", presetValue(preset, 3, 0.08f, 1.8f));
    set("cutoff", presetValue(preset, 4, 420.0f, 11500.0f)); set("resonance", presetValue(preset, 5, 0.12f, 0.72f));
    set("drive", presetValue(preset, 6, 0.12f, 0.72f)); set("sub", presetValue(preset, 7, 0.25f, 0.92f)); set("width", presetValue(preset, 8, 0.12f, 0.78f));
    set("chorus", 0.0f); set("delay", 0.0f); set("reverb", 0.0f);
}

void RastamanchikAudioProcessor::copyScopeData(float* destination, int count) const noexcept {
    if (destination == nullptr || count <= 0)
        return;

    const auto writePosition = scopeWritePosition.load(std::memory_order_acquire);
    const int available = juce::jmin(count, scopeBufferSize);
    const auto first = writePosition - static_cast<uint32_t>(available);
    const int leadingZeros = count - available;
    for (int i = 0; i < leadingZeros; ++i)
        destination[i] = 0.0f;
    for (int i = 0; i < available; ++i) {
        const auto position = first + static_cast<uint32_t>(i);
        destination[leadingZeros + i] = scopeBuffer[position % static_cast<uint32_t>(scopeBufferSize)].load(std::memory_order_relaxed);
    }
}
const juce::String RastamanchikAudioProcessor::getProgramName(int i) {
    return juce::String(roots[(i / 16) % roots.size()]) + " " + juce::String(i + 1).paddedLeft('0', 3);
}
void RastamanchikAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals noDenormals;
    keyboardState.processNextMidiBuffer(midi, 0, buffer.getNumSamples(), true);
    for (const auto meta : midi) {
        const auto m = meta.getMessage();
        if (m.isNoteOn()) {
            activeNote = m.getNoteNumber(); gate = true;
            adsr.noteOn();
        } else if (m.isNoteOff() && m.getNoteNumber() == activeNote) { gate = false; adsr.noteOff(); }
        else if (m.isAllNotesOff() || m.isAllSoundOff()) { gate = false; adsr.reset(); }
    }
    auto val = [this](const char* id) { return parameters.getRawParameterValue(id)->load(); };
    const int wave = (int)val("wave");
    const float noteHz = activeNote < 0 ? 55.0f : (float)juce::MidiMessage::getMidiNoteInHertz(activeNote);
    const float incA = juce::MathConstants<float>::twoPi * noteHz / (float)sampleRate;
    const float incB = incA * 1.003f;
    const float incSub = incA * 0.5f;
    adsr.setParameters({val("attack"), val("decay"), val("sustain"), val("release")});
    auto oscillator = [wave](float ph) {
        const float s = std::sin(ph);
        switch (wave) {
            case 0: return ph / juce::MathConstants<float>::pi - 1.0f;
            case 1: return s >= 0.0f ? 1.0f : -1.0f;
            case 2: return (2.0f / juce::MathConstants<float>::pi) * std::asin(s);
            default: return s;
        }
    };
    const float cutoff = val("cutoff"), q = val("resonance");
    const float lfoRate = val("lfoRate"), lfoDepth = val("lfoDepth");
    const float width = val("width");
    filterL.setResonance(q); filterR.setResonance(q);
    for (int i = 0; i < buffer.getNumSamples(); ++i) {
        const float mod = std::sin(lfoPhase);
        lfoPhase += juce::MathConstants<float>::twoPi * lfoRate / (float)sampleRate;
        if (lfoPhase >= juce::MathConstants<float>::twoPi) lfoPhase -= juce::MathConstants<float>::twoPi;
        const float modCutoff = juce::jlimit(80.0f, 16000.0f, cutoff * (1.0f + mod * lfoDepth * 0.8f));
        filterL.setCutoffFrequency(modCutoff); filterR.setCutoffFrequency(modCutoff);
        const float a = oscillator(oscPhaseA), b = oscillator(oscPhaseB);
        const float sub = std::sin(phase);
        oscPhaseA += incA; oscPhaseB += incB; phase += incSub;
        if (oscPhaseA >= juce::MathConstants<float>::twoPi) oscPhaseA -= juce::MathConstants<float>::twoPi;
        if (oscPhaseB >= juce::MathConstants<float>::twoPi) oscPhaseB -= juce::MathConstants<float>::twoPi;
        if (phase >= juce::MathConstants<float>::twoPi) phase -= juce::MathConstants<float>::twoPi;
        const float e = adsr.getNextSample();
        const float drive = 1.0f + val("drive") * 8.0f;
        const float xL = (a * 0.54f + b * 0.23f + sub * val("sub") * 0.52f) * e;
        const float xR = (a * 0.23f + b * 0.54f + sub * val("sub") * 0.52f) * e;
        const float fl = filterL.processSample(0, std::tanh(xL * drive) / std::tanh(drive));
        const float fr = filterR.processSample(0, std::tanh(xR * drive) / std::tanh(drive));
        const float mid = 0.5f * (fl + fr), side = 0.5f * (fl - fr) * width;
        if (buffer.getNumChannels() > 0) buffer.setSample(0, i, mid + side);
        if (buffer.getNumChannels() > 1) buffer.setSample(1, i, mid - side);
    }
    float peak = 0.0f;
    for (int c = 0; c < buffer.getNumChannels(); ++c)
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            peak = juce::jmax(peak, std::abs(buffer.getSample(c, i)));
    outputLevel.store(peak, std::memory_order_relaxed);
    juce::dsp::AudioBlock<float> block(buffer);
    juce::dsp::ProcessContextReplacing<float> ctx(block);
    const float ch = val("chorus") * (val("chorusOn") > 0.5f ? 1.0f : 0.0f);
    const float dl = val("delay") * (val("delayOn") > 0.5f ? 1.0f : 0.0f);
    const float rv = val("reverb") * (val("reverbOn") > 0.5f ? 1.0f : 0.0f);
    if (ch > 0.001f) { chorus.setMix(ch); chorus.process(ctx); }
    if (dl > 0.001f) {
        for (int c = 0; c < buffer.getNumChannels(); ++c)
            for (int i = 0; i < buffer.getNumSamples(); ++i) {
                const float dry = buffer.getSample(c, i), wet = delay.popSample(c);
                delay.pushSample(c, dry + wet * 0.42f);
                buffer.setSample(c, i, dry + wet * dl * 0.5f);
            }
    }
    if (rv > 0.001f) {
        juce::dsp::Reverb::Parameters rp;
        rp.roomSize = 0.55f; rp.damping = 0.5f; rp.wetLevel = rv * 0.35f; rp.dryLevel = 1.0f;
        reverb.setParameters(rp); reverb.process(ctx);
    }
    buffer.applyGain(val("master"));
    float peakAfter = 0.0f;
    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    auto writePosition = scopeWritePosition.load(std::memory_order_relaxed);
    for (int i = 0; i < numSamples; ++i) {
        float mono = 0.0f;
        for (int c = 0; c < numChannels; ++c) {
            const float sample = buffer.getSample(c, i);
            peakAfter = juce::jmax(peakAfter, std::abs(sample));
            mono += sample;
        }
        if (numChannels > 0)
            mono /= static_cast<float>(numChannels);
        scopeBuffer[writePosition % static_cast<uint32_t>(scopeBufferSize)].store(mono, std::memory_order_relaxed);
        ++writePosition;
    }
    scopeWritePosition.store(writePosition, std::memory_order_release);
    outputLevel.store(peakAfter, std::memory_order_relaxed);
}
void RastamanchikAudioProcessor::getStateInformation(juce::MemoryBlock& b){auto s=parameters.copyState();std::unique_ptr<juce::XmlElement>x(s.createXml());copyXmlToBinary(*x,b);}
void RastamanchikAudioProcessor::setStateInformation(const void*d,int n){std::unique_ptr<juce::XmlElement>x(getXmlFromBinary(d,n));if(x&&x->hasTagName(parameters.state.getType()))parameters.replaceState(juce::ValueTree::fromXml(*x));}
juce::AudioProcessorEditor* RastamanchikAudioProcessor::createEditor(){return new RastamanchikAudioProcessorEditor(*this);}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new RastamanchikAudioProcessor();}
