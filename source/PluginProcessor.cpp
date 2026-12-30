#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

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
    p.add(std::make_unique<juce::AudioParameterChoice>("voiceMode", "Voice Mode", juce::StringArray{"Mono", "Poly"}, 0));
    p.add(std::make_unique<juce::AudioParameterInt>("unisonVoices", "Unison Voices", 1, 16, 1));
    p.add(std::make_unique<P>("detuneRange", "Detune Range", 0.0f, 100.0f, 12.0f));
    p.add(std::make_unique<P>("detuneBlend", "Detune Blend", 0.0f, 1.0f, 0.5f));
    p.add(std::make_unique<P>("unisonWidth", "Unison Width", 0.0f, 1.0f, 0.5f));
    p.add(std::make_unique<P>("bendUp", "Pitch Bend Up", 0.0f, 24.0f, 2.0f));
    p.add(std::make_unique<P>("bendDown", "Pitch Bend Down", 0.0f, 24.0f, 2.0f));
    p.add(std::make_unique<C>("detuneCurve", "Detune Curve", juce::StringArray{"Linear", "Exponential", "Super"}, 0));
    p.add(std::make_unique<P>("masterTune", "Master Tune Hz", juce::NormalisableRange<float>(430.0f, 450.0f, 0.01f), 440.0f));
    return p;
}



RastamanchikAudioProcessor::RastamanchikAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "STATE", createParameters())
{
    for (auto& sample : scopeBuffer) sample.store(0.0f, std::memory_order_relaxed);
}

const std::array<const char*, 28>& RastamanchikAudioProcessor::parameterIds() noexcept
{
    static const std::array<const char*, 28> ids{{
        "attack", "decay", "sustain", "release", "cutoff", "resonance", "drive", "sub", "width",
        "chorus", "delay", "reverb", "chorusOn", "delayOn", "reverbOn", "master", "lfoRate", "lfoDepth", "wave", "voiceMode", "unisonVoices", "detuneRange", "detuneBlend", "unisonWidth", "bendUp", "bendDown", "detuneCurve", "masterTune"
    }};
    return ids;
}

float RastamanchikAudioProcessor::finiteOr(float value, float fallback) noexcept
{
    return std::isfinite(value) ? value : fallback;
}

float RastamanchikAudioProcessor::parameterValue(const char* id, float fallback) const noexcept
{
    if (const auto* value = parameters.getRawParameterValue(id))
        return finiteOr(value->load(std::memory_order_relaxed), fallback);
    return fallback;
}

void RastamanchikAudioProcessor::setParameterValue(const char* id, float value) noexcept
{
    if (auto* p = parameters.getParameter(id)) {
        const auto& range = p->getNormalisableRange();
        value = juce::jlimit(range.start, range.end, finiteOr(value, range.start));
        p->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, p->convertTo0to1(value)));
    }
}

void RastamanchikAudioProcessor::resetToSafeDefaults() noexcept
{
    for (const auto* id : parameterIds())
        if (auto* p = parameters.getParameter(id)) p->setValueNotifyingHost(p->getDefaultValue());
    currentPreset.store(0, std::memory_order_relaxed);
}

int RastamanchikAudioProcessor::getNumPrograms() { return totalPresets; }
int RastamanchikAudioProcessor::getCurrentProgram()
{
    return juce::jlimit(0, totalPresets - 1, currentPreset.load(std::memory_order_relaxed));
}

bool RastamanchikAudioProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::mono()
        || l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void RastamanchikAudioProcessor::prepareToPlay(double sr, int maximumBlockSize)
{
    for (auto& channel : heldNotes) channel.fill(0);
    heldKeyCount.store(0, std::memory_order_relaxed);
    sampleRate = std::isfinite(sr) && sr >= 8000.0 && sr <= 384000.0 ? sr : 44100.0;
    const auto channels = static_cast<juce::uint32>(juce::jlimit(1, 2, getTotalNumOutputChannels()));
    const juce::dsp::ProcessSpec spec{sampleRate, static_cast<juce::uint32>(juce::jmax(1, maximumBlockSize)), channels};
    filterL.prepare({sampleRate, spec.maximumBlockSize, 1});
    filterR.prepare({sampleRate, spec.maximumBlockSize, 1});
    filterL.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    filterR.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    chorus.prepare(spec);
    chorus.setCentreDelay(14.0f); chorus.setRate(0.23f); chorus.setDepth(0.18f);
    chorus.setFeedback(0.0f); chorus.setMix(1.0f);
    delay.setMaximumDelayInSamples(static_cast<int>(sampleRate * 2.0));
    delay.prepare(spec);
    delay.setDelay(static_cast<float>(sampleRate * 0.375));
    reverb.prepare(spec);
    adsr.setSampleRate(sampleRate); adsr.reset();
    for (auto& voice : voices) { voice.envelope.setSampleRate(sampleRate); voice.envelope.reset(); voice.note = -1; voice.held = false; }
    voiceAge = 0; wasPoly = false;
    oscPhaseA = oscPhaseB = phase = lfoPhase = 0.0f;
    activeNote = -1; gate = false;
    outputLevel.store(0.0f, std::memory_order_relaxed);
}

void RastamanchikAudioProcessor::setCurrentProgram(int i)
{
    const int preset = juce::jlimit(0, totalPresets - 1, i);
    currentPreset.store(preset, std::memory_order_relaxed);
    auto set = [this](const char* id, float value) { setParameterValue(id, value); };
    set("attack", presetValue(preset, 0, 0.008f, 0.38f)); set("decay", presetValue(preset, 1, 0.08f, 1.8f));
    set("sustain", presetValue(preset, 2, 0.35f, 0.95f)); set("release", presetValue(preset, 3, 0.08f, 1.8f));
    set("cutoff", presetValue(preset, 4, 420.0f, 11500.0f)); set("resonance", presetValue(preset, 5, 0.12f, 0.72f));
    set("drive", presetValue(preset, 6, 0.12f, 0.72f)); set("sub", presetValue(preset, 7, 0.25f, 0.92f));
    set("width", presetValue(preset, 8, 0.12f, 0.78f));
    set("chorus", 0.0f); set("delay", 0.0f); set("reverb", 0.0f);
}

const juce::String RastamanchikAudioProcessor::getProgramName(int i)
{
    if (roots.empty()) return {};
    const int index = juce::jlimit(0, totalPresets - 1, i);
    return juce::String(roots[static_cast<size_t>(index / 16) % roots.size()])
        + " " + juce::String(index + 1).paddedLeft('0', 3);
}

void RastamanchikAudioProcessor::copyScopeData(float* destination, int count) const noexcept
{
    if (destination == nullptr || count <= 0) return;
    const auto position = scopeWritePosition.load(std::memory_order_acquire);
    const int available = juce::jmin(count, scopeBufferSize);
    const auto first = position - static_cast<uint32_t>(available);
    for (int i = 0; i < count - available; ++i) destination[i] = 0.0f;
    for (int i = 0; i < available; ++i)
        destination[count - available + i] = scopeBuffer[(first + static_cast<uint32_t>(i)) % scopeBufferSize].load(std::memory_order_relaxed);
}

void RastamanchikAudioProcessor::applyStateSafely(const juce::ValueTree& state) noexcept
{
    try {
        if (!state.isValid() || !state.hasType(parameters.state.getType())) return;
        // Read into a temporary array first. Missing or invalid entries use defaults.
        std::array<float, 28> values{};
        const auto& ids = parameterIds();
        for (size_t i = 0; i < ids.size(); ++i) {
            auto* p = parameters.getParameter(ids[i]);
            if (p == nullptr) continue;
            values[i] = p->getDefaultValue();
            for (int child = 0; child < state.getNumChildren(); ++child) {
                const auto entry = state.getChild(child);
                if (entry.getProperty("id").toString() != ids[i] || !entry.hasProperty("value")) continue;
                const auto raw = entry.getProperty("value");
                const auto str = raw.toString().trim();
                if (str.isEmpty()) break;
                const auto parsed = str.getDoubleValue();
                if (!std::isfinite(parsed)) break;
                const auto& range = p->getNormalisableRange();
                const float value = juce::jlimit(range.start, range.end, static_cast<float>(parsed));
                values[i] = juce::jlimit(0.0f, 1.0f, p->convertTo0to1(value));
                break;
            }
        }
        const int index = juce::jlimit(0, totalPresets - 1, static_cast<int>(state.getProperty("presetIndex", 0)));
        for (size_t i = 0; i < ids.size(); ++i)
            if (auto* p = parameters.getParameter(ids[i])) p->setValueNotifyingHost(values[i]);
        currentPreset.store(index, std::memory_order_relaxed);
    } catch (...) {
        // A host must never receive an exception across the plug-in boundary.
    }
}

void RastamanchikAudioProcessor::getStateInformation(juce::MemoryBlock& destination)
{
    try {
        auto state = parameters.copyState();
        state.setProperty("presetIndex", getCurrentProgram(), nullptr);
        state.setProperty("hudPoseX", getPoseX(), nullptr);
        state.setProperty("hudPoseY", getPoseY(), nullptr);
        if (auto xml = state.createXml()) {
            juce::MemoryBlock result;
            copyXmlToBinary(*xml, result);
            destination = std::move(result);
        }
    } catch (...) {
        destination.reset();
    }
}

void RastamanchikAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (data == nullptr || sizeInBytes <= 0 || sizeInBytes > 16 * 1024 * 1024) return;
    try {
        const auto xmlState = getXmlFromBinary(data, sizeInBytes);
        if (xmlState == nullptr || !xmlState->hasTagName(parameters.state.getType())) return;
        const auto state = juce::ValueTree::fromXml(*xmlState);
        if (state.isValid()) {
            applyStateSafely(state);
            const float x=static_cast<float>(state.getProperty("hudPoseX",0.0));
            const float y=static_cast<float>(state.getProperty("hudPoseY",0.0));
            setPose(std::isfinite(x) ? x : 0.0f, std::isfinite(y) ? y : 0.0f);
        }
    } catch (...) {
        // Keep the existing safe values if the state is malformed.
    }
}

void RastamanchikAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int samples = buffer.getNumSamples();
    const int channels = buffer.getNumChannels();
    if (samples <= 0 || channels <= 0 || !std::isfinite(sampleRate) || sampleRate < 8000.0) {
        buffer.clear(); return;
    }
    keyboardState.processNextMidiBuffer(midi, 0, samples, true);
    auto val = [this](const char* id, float lo, float hi, float fallback) {
        return juce::jlimit(lo, hi, parameterValue(id, fallback));
    };
    const bool poly = val("voiceMode", 0, 1, 0) > 0.5f;
    if (poly != wasPoly) {
        adsr.reset(); activeNote = -1; gate = false;
        for (auto& v : voices) { v.envelope.reset(); v.note = -1; v.held = false; }
        wasPoly = poly;
    }
    const juce::ADSR::Parameters env{val("attack", 0.005f, 2, 0.025f), val("decay", 0.01f, 3, 0.32f),
                                     val("sustain", 0, 1, 0.72f), val("release", 0.01f, 4, 0.28f)};
    adsr.setParameters(env);
    for (auto& v : voices) v.envelope.setParameters(env);
    for (const auto meta : midi) {
        const auto m = meta.getMessage();
        // Track physical MIDI keys separately from the audio envelope and FX tails.
        // Counts handle repeated notes and independent MIDI channels.
        int held = heldKeyCount.load(std::memory_order_relaxed);
        const int before = held;
        const int channel = juce::jlimit(0, 15, m.getChannel() - 1);
        if (m.isAllNotesOff() || m.isAllSoundOff()) {
            auto& notes = heldNotes[static_cast<size_t>(channel)];
            for (auto& count : notes) { held -= count; count = 0; }
        } else if (m.isNoteOn()) {
            auto& count = heldNotes[static_cast<size_t>(channel)][static_cast<size_t>(juce::jlimit(0, 127, m.getNoteNumber()))];
            if (count < 65535) { ++count; ++held; }
        } else if (m.isNoteOff()) {
            auto& count = heldNotes[static_cast<size_t>(channel)][static_cast<size_t>(juce::jlimit(0, 127, m.getNoteNumber()))];
            if (count > 0) { --count; --held; }
        }
        heldKeyCount.store(held, std::memory_order_relaxed);
        if (before > 0 && held == 0) releaseSerial.fetch_add(1, std::memory_order_relaxed);
        const int note = juce::jlimit(0, 127, m.getNoteNumber());
        if (m.isPitchWheel()) pitchWheel=(static_cast<float>(m.getPitchWheelValue())-8192.0f)/8192.0f;
        if (m.isAllNotesOff() || m.isAllSoundOff()) {
            gate = false; adsr.reset();
            for (auto& v : voices) { v.envelope.reset(); v.held = false; v.note = -1; }
        } else if (poly) {
            if (m.isNoteOn()) {
                auto it = std::find_if(voices.begin(), voices.end(), [](const Voice& v) { return !v.envelope.isActive(); });
                if (it == voices.end()) it = std::min_element(voices.begin(), voices.end(), [](const Voice& a, const Voice& b) { return a.age < b.age; });
                it->envelope.reset(); it->note = note; it->held = true; it->age = ++voiceAge;
                it->a = it->b = it->sub = 0; it->envelope.noteOn();
            } else if (m.isNoteOff()) {
                for (auto& v : voices) if (v.note == note && v.held) { v.held = false; v.envelope.noteOff(); }
            }
        } else if (m.isNoteOn()) { activeNote = note; gate = true; adsr.noteOn(); }
        else if (m.isNoteOff() && note == activeNote) { gate = false; adsr.noteOff(); }
    }
    const int wave = juce::jlimit(0, 3, static_cast<int>(val("wave", 0, 3, 0)));
    const float rate = val("lfoRate", 0.05f, 12, 0.8f), depth = val("lfoDepth", 0, 1, 0);
    const float cutoff = val("cutoff", 80, 16000, 4800), q = val("resonance", 0.1f, 1.2f, 0.28f);
    const float drive = 1 + val("drive", 0, 1, 0.25f) * 8, subLevel = val("sub", 0, 1, 0.48f);
    const float width = val("width", 0, 1, 0.45f);
    filterL.setResonance(q); filterR.setResonance(q);
    auto osc = [wave](float ph) {
        const float s = std::sin(ph);
        switch (wave) {
            case 0: return ph / juce::MathConstants<float>::pi - 1;
            case 1: return s >= 0 ? 1.0f : -1.0f;
            case 2: return (2.0f / juce::MathConstants<float>::pi) * std::asin(juce::jlimit(-1.0f, 1.0f, s));
            default: return s;
        }
    };
    buffer.clear();
    const float nyquistLimit = static_cast<float>(sampleRate * 0.45);
    const float norm = 1.0f / juce::jmax(0.001f, std::tanh(drive));
    const float twoPi = juce::MathConstants<float>::twoPi;
    auto increment = [this](int note) { return juce::MathConstants<float>::twoPi * static_cast<float>(juce::MidiMessage::getMidiNoteInHertz(juce::jlimit(0,127,note))) / static_cast<float>(sampleRate); };
    const int unison=juce::jlimit(1,16,static_cast<int>(val("unisonVoices",1,16,1)));
    const float detune=val("detuneRange",0,100,12)*0.01f;
    const float blend=val("detuneBlend",0,1,0.5f), spread=val("unisonWidth",0,1,0.5f);
    const int curve=static_cast<int>(val("detuneCurve",0,2,0));
    const float bend=pitchWheel >= 0 ? pitchWheel*val("bendUp",0,24,2) : pitchWheel*val("bendDown",0,24,2);
    const float bendRatio=std::pow(2.0f,bend/12.0f) * (val("masterTune",430,450,440)/440.0f);
    const float monoInc = increment(activeNote < 0 ? 33 : activeNote)*bendRatio;
    std::array<float, 8> increments{};
    if (poly) for (size_t v = 0; v < voices.size(); ++v) increments[v] = increment(juce::jmax(0,voices[v].note));
    for (int i = 0; i < samples; ++i) {
        const float mod = std::sin(lfoPhase);
        lfoPhase = std::fmod(lfoPhase + twoPi * rate / static_cast<float>(sampleRate), twoPi);
        const float fc = juce::jlimit(20.0f, nyquistLimit, cutoff * (1 + mod * depth * 0.8f));
        filterL.setCutoffFrequency(fc); filterR.setCutoffFrequency(fc);
        float left = 0, right = 0;
        auto render = [&](size_t voiceIndex, float inc, float e) {
            auto& bank=unisonPhases[voiceIndex];
            for (int u=0;u<unison;++u) {
                const float pan=unison==1 ? 0.0f : 2.0f*static_cast<float>(u)/static_cast<float>(unison-1)-1.0f;
                float shaped=pan;
                if (curve==1) shaped=std::copysign(pan*pan,pan);
                if (curve==2) shaped=std::copysign(std::pow(std::abs(pan),0.5f),pan);
                const float step=inc*std::pow(2.0f,shaped*detune/12.0f);
                auto& p=bank[static_cast<size_t>(u)];
                const float x=osc(p.a), y=osc(p.b), z=std::sin(p.sub)*subLevel*0.52f;
                p.a=std::fmod(p.a+step,twoPi); p.b=std::fmod(p.b+step*1.003f,twoPi); p.sub=std::fmod(p.sub+step*0.5f,twoPi);
                const float weight=(unison==1 ? 1.0f : (u==0 ? 1.0f-blend*0.5f : blend+0.1f))/static_cast<float>(unison==1 ? 1 : 1+unison/2);
                const float l=(x*0.54f+y*0.23f+z)*e*weight, r=(x*0.23f+y*0.54f+z)*e*weight;
                left+=l*(1.0f-pan*spread*0.5f); right+=r*(1.0f+pan*spread*0.5f);
            }
        };
        if (poly) {
            for (size_t v=0;v<voices.size();++v) if (voices[v].envelope.isActive())
                render(v,increments[v],voices[v].envelope.getNextSample());
        } else render(8,monoInc,adsr.getNextSample());
        const float l = filterL.processSample(0,std::tanh(left * drive) * norm);
        const float r = filterR.processSample(0,std::tanh(right * drive) * norm);
        const float mid = (l+r)*0.5f, side = (l-r)*0.5f*width;
        buffer.setSample(0,i,mid+side);
        if (channels > 1) buffer.setSample(1,i,mid-side);
    }
    juce::dsp::AudioBlock<float> block(buffer);
    juce::dsp::ProcessContextReplacing<float> ctx(block);
    const float ch = val("chorusOn", 0, 1, 0) > 0.5f ? val("chorus", 0, 1, 0) : 0;
    const float dl = val("delayOn", 0, 1, 0) > 0.5f ? val("delay", 0, 1, 0) : 0;
    const float rv = val("reverbOn", 0, 1, 0) > 0.5f ? val("reverb", 0, 1, 0) : 0;
    if (ch > 0.001f) { chorus.setMix(ch); chorus.process(ctx); }
    // Advance the delay even when bypassed, using only the prepared channels.
    const int delayChannels = juce::jmin(channels, 2);
    for (int c = 0; c < delayChannels; ++c)
        for (int i = 0; i < samples; ++i) {
            const float dry = buffer.getSample(c, i);
            const float wet = delay.popSample(c);
            delay.pushSample(c, dry + wet * 0.42f);
            buffer.setSample(c, i, dry + wet * dl * 0.5f);
        }
    if (rv > 0.001f) {
        juce::dsp::Reverb::Parameters rp;
        rp.roomSize = 0.55f; rp.damping = 0.5f; rp.wetLevel = rv * 0.35f; rp.dryLevel = 1;
        reverb.setParameters(rp); reverb.process(ctx);
    }
    buffer.applyGain(val("master", 0, 1, 0.72f));
    float peak = 0;
    auto position = scopeWritePosition.load(std::memory_order_relaxed);
    for (int i = 0; i < samples; ++i) {
        float mono = 0;
        for (int c = 0; c < channels; ++c) {
            float x = buffer.getSample(c, i);
            if (!std::isfinite(x)) { x = 0; buffer.setSample(c, i, x); }
            peak = juce::jmax(peak, std::abs(x)); mono += x;
        }
        scopeBuffer[position % scopeBufferSize].store(mono / static_cast<float>(channels), std::memory_order_relaxed);
        ++position;
    }
    scopeWritePosition.store(position, std::memory_order_release);
    outputLevel.store(peak, std::memory_order_relaxed);
}

juce::AudioProcessorEditor* RastamanchikAudioProcessor::createEditor() { return new RastamanchikAudioProcessorEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RastamanchikAudioProcessor(); }
