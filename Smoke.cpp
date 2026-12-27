#include <juce_audio_utils/juce_audio_utils.h>
#include <iostream>
using namespace juce;
int main() {
    ScopedJuceInitialiser_GUI init;
    std::unique_ptr<AudioProcessor> a(createPluginFilter()), b(createPluginFilter());
    auto *p = a->getParameters()[0];
    p->setValueNotifyingHost(.87f);
    MemoryBlock state;
    a->getStateInformation(state);
    if (b->getParameters()[0]->getValue() == p->getValue())
        return 1;
    b->setStateInformation(state.getData(), int(state.getSize()));
    if (std::abs(b->getParameters()[0]->getValue() - .87f) > .001f)
        return 2;
    p->setValueNotifyingHost(.5f);
    a->setRateAndBufferSizeDetails(48000, 257);
    a->prepareToPlay(48000, 257);
    AudioBuffer<float> audio(2, 257);
    MidiBuffer midi;
    audio.clear();
    a->processBlock(audio, midi);
    if (a->getLatencySamples() != 16)
        return 3;
    for (int channels : {1, 2})
        for (int outputs : {1, 2})
            for (int aux : {0, 1, 2}) {
                if (channels > outputs)
                    continue;
                auto layout = b->getBusesLayout();
                layout.inputBuses.set(0, AudioChannelSet::canonicalChannelSet(channels));
                layout.inputBuses.set(1, AudioChannelSet::canonicalChannelSet(aux));
                layout.outputBuses.set(0, AudioChannelSet::canonicalChannelSet(outputs));
                if (!b->setBusesLayout(layout))
                    return 5;
                b->setRateAndBufferSizeDetails(48000, 257);
                b->prepareToPlay(48000, 257);
                AudioBuffer<float> data(std::max(channels + aux, outputs), 257);
                data.clear();
                for (int ch = 0; ch < aux; ch++)
                    data.setSample(ch + channels, 0, .5f);
                b->processBlock(data, midi);
                for (int ch = 0; ch < outputs; ch++)
                    if (data.getMagnitude(ch, 0, 257) > 0)
                        return 6;
                data.clear();
                data.setSample(0, 0, .1f);
                b->processBlock(data, midi);
                if (channels == 1 && outputs == 2 && data.getSample(1, 16) != data.getSample(0, 16))
                    return 7;
                b->releaseResources();
            }
    std::unique_ptr<AudioProcessorEditor> ui(a->createEditor());
    auto save = [&](String name) {
        auto im = ui->createComponentSnapshot(ui->getLocalBounds());
        auto f = File::getCurrentWorkingDirectory().getChildFile(name + ".png");
        FileOutputStream stream(f);
        stream.setPosition(0);
        stream.truncate();
        if (!PNGImageFormat().writeImageToStream(im, stream))
            std::exit(4);
    };
    save("default");
    ui->setSize(800, 576);
    save("minimum");
    for (auto *c : ui->getChildren())
        if (auto *btt = dynamic_cast<Button *>(c); btt && btt->getButtonText() == "DETAIL" && btt->onClick)
            btt->onClick();
    save("detail");
    for (auto *c : ui->getChildren())
        if (auto *page = dynamic_cast<ComboBox *>(c); page && page->getNumItems() == 6) {
            for (int i = 2; i <= 6; i++) {
                page->setSelectedId(i, sendNotificationSync);
                save("detail" + String(i));
            }
        }
    std::cout << "state, isolation, latency and snapshots OK\n";
}
