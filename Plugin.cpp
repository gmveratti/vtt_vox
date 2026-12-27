#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
namespace vox {
using namespace juce;
using State = AudioProcessorValueTreeState;
static State::ParameterLayout layout() {
    State::ParameterLayout list;
    for (int i = 0; i < countKeys; i++) {
        auto s = specs[i];
        ParameterID id{s.id, 1};
        if (i == style)
            list.add(std::make_unique<AudioParameterChoice>(id, s.name, StringArray(names, 7), 0));
        else if (i == colourMode)
            list.add(std::make_unique<AudioParameterChoice>(id, s.name, StringArray{"Velvet", "Edge", "Bloom"}, 0));
        else if (i > style)
            list.add(std::make_unique<AudioParameterBool>(id, s.name, s.init > 0));
        else {
            NormalisableRange<float> range(s.lo, s.hi, s.hi >= 1000 ? 1.f : .01f);
            if (i == attack || i == release || i == delayMs)
                range.setSkewForCentre(s.init);
            list.add(std::make_unique<AudioParameterFloat>(
                id, s.name, range, s.init, AudioParameterFloatAttributes().withLabel(s.unit)));
        }
    }
    return list;
}
class Processor final : public AudioProcessor {
    Engine engine;
    std::atomic<float> *raw[countKeys]{};

  public:
    Advice advice;
    State state{*this, nullptr, "VTTVOX", layout()};
    std::atomic<float> meters[4]{};
    std::atomic<bool> stereo{true};
    std::atomic<bool> hasSide{false};
    std::atomic<float> other[countKeys]{};
    std::atomic<bool> bank{false};
    Processor()
        : AudioProcessor(BusesProperties()
                             .withInput("Vocal", AudioChannelSet::stereo(), true)
                             .withInput("Instrumental", AudioChannelSet::stereo(), false)
                             .withOutput("Output", AudioChannelSet::stereo(), true)) {
        for (int i = 0; i < countKeys; i++)
            raw[i] = state.getRawParameterValue(specs[i].id);
        for (int i = 0; i < countKeys; i++)
            other[i] = preset(1)[i];
        setLatencySamples(latency);
        advice.startWorker();
    }
    Values values() const {
        Values v;
        for (int i = 0; i < countKeys; i++)
            v[i] = raw[i]->load();
        return v;
    }
    void edit(int i, float v) {
        auto *p = state.getParameter(specs[i].id);
        p->beginChangeGesture();
        p->setValueNotifyingHost(p->convertTo0to1(v));
        p->endChangeGesture();
    }
    void load(const Values &v) {
        for (int i = 0; i < countKeys; i++)
            if (raw[i]->load() != v[i])
                edit(i, v[i]);
    }
    void swapBank() {
        auto old = values();
        Values next;
        for (int i = 0; i < countKeys; i++)
            next[i] = other[i].exchange(old[i]);
        load(next);
        bank = !bank;
    }
    const String getName() const override { return "VTT VOX"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 55; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const String getProgramName(int) override { return {}; }
    void changeProgramName(int, const String &) override {}
    bool isBusesLayoutSupported(const BusesLayout &b) const override {
        auto i = b.getMainInputChannelSet(), o = b.getMainOutputChannelSet();
        return (i == AudioChannelSet::mono() || i == AudioChannelSet::stereo()) &&
               (o == i || o == AudioChannelSet::stereo()) &&
               (b.inputBuses.size() < 2 || b.inputBuses[1].size() <= 2);
    }
    void prepareToPlay(double fs, int) override {
        stereo = getMainBusNumOutputChannels() == 2;
        engine.prepare(float(fs), getMainBusNumOutputChannels());
        advice.cancel();
        advice.masks = 0;
    }
    void releaseResources() override {}
    void reset() override {
        if (getSampleRate() > 0)
            prepareToPlay(getSampleRate(), getBlockSize());
    }
    void processBlock(AudioBuffer<float> &buffer, MidiBuffer &) override { render(buffer, false); }
    void processBlockBypassed(AudioBuffer<float> &buffer, MidiBuffer &) override { render(buffer, true); }
    void render(AudioBuffer<float> &buffer, bool bypass) {
        ScopedNoDenormals guard;
        int n = buffer.getNumSamples();
        if (n == 0)
            return;
        auto v = values();
        if (bypass) {
            v[compare] = 1;
            v[input] = v[output] = 0;
        }
        engine.bpm = 0;
        if (auto *ph = getPlayHead())
            if (auto pos = ph->getPosition())
                if (auto bpm = pos->getBpm())
                    engine.bpm = float(*bpm);
        auto out = getBusBuffer(buffer, false, 0);
        int aux = getChannelCountOfBus(true, 1);
        hasSide = aux > 0;
        auto *left = aux ? buffer.getReadPointer(getMainBusNumInputChannels()) : nullptr;
        auto *right = aux > 1 ? buffer.getReadPointer(getMainBusNumInputChannels() + 1) : nullptr;
        engine.process(out.getArrayOfWritePointers(), n, v, left, &advice, right,
                       getMainBusNumInputChannels() == 1);
        publish();
    }
    void publish() {
        float m[] = {engine.mainPeak, engine.outPeak, engine.gr, engine.essGR};
        for (int i = 0; i < 4; i++) {
            float old = meters[i].load(std::memory_order_relaxed);
            if (m[i] > old)
                meters[i].compare_exchange_strong(old, m[i], std::memory_order_relaxed);
        }
    }
    void getStateInformation(MemoryBlock &dest) override {
        auto tree = state.copyState();
        tree.setProperty("version", 1, nullptr);
        tree.setProperty("bank", bank.load(), nullptr);
        for (int i = 0; i < countKeys; i++)
            tree.setProperty("alt_" + String(specs[i].id), other[i].load(), nullptr);
        if (auto xml = tree.createXml())
            copyXmlToBinary(*xml, dest);
    }
    void setStateInformation(const void *data, int n) override {
        if (auto xml = getXmlFromBinary(data, n);
            xml && xml->hasTagName("VTTVOX") && xml->getIntAttribute("version") == 1) {
            auto tree = ValueTree::fromXml(*xml);
            bank = bool(tree.getProperty("bank", false));
            for (int i = 0; i < countKeys; i++)
                other[i] = float(tree.getProperty("alt_" + String(specs[i].id), preset(1)[i]));
            state.replaceState(tree);
        }
    }
    bool hasEditor() const override { return true; }
    AudioProcessorEditor *createEditor() override;
};
} // namespace vox
#include "Editor.h"
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new vox::Processor; }
