#pragma once
namespace vox {
inline const Colour ink(0xff111417), ivory(0xfff4e9d8), copper(0xffe9a473), muted(0xffb3b5b6),
    mint(0xff9ae0c7);
struct Finish : LookAndFeel_V4 {
    Finish() {
        setColour(Slider::textBoxTextColourId, ivory);
        setColour(Slider::textBoxOutlineColourId, Colours::transparentBlack);
        setColour(ComboBox::backgroundColourId, ink);
        setColour(ComboBox::outlineColourId, Colour(0xff4b4948));
        setColour(ComboBox::textColourId, ivory);
        setColour(PopupMenu::backgroundColourId, ink);
        setColour(PopupMenu::highlightedBackgroundColourId, Colour(0xff77452d));
        setColour(TextButton::textColourOffId, ivory);
        setColour(TextButton::textColourOnId, ink);
    }
    Slider::SliderLayout getSliderLayout(Slider &k) override {
        auto layout = LookAndFeel_V4::getSliderLayout(k);
        if (k.getName() == "Focus") {
            int w = k.getWidth(), h = k.getHeight();
            layout.textBoxBounds = {w * 31 / 100, h * 48 / 100, w * 38 / 100, h * 16 / 100};
        }
        return layout;
    }
    void drawLabel(Graphics &g, Label &l) override {
        if (auto *k = dynamic_cast<Slider *>(l.getParentComponent()); k && k->getName() == "Focus") {
            if (!l.isBeingEdited()) {
                g.setColour(copper);
                g.setFont(Font(FontOptions(l.getHeight() * .84f, Font::bold)));
                g.drawText(l.getText(), l.getLocalBounds(), Justification::centred);
            }
        } else
            LookAndFeel_V4::drawLabel(g, l);
    }
    Font getTextButtonFont(TextButton &, int h) override {
        return Font(FontOptions(jlimit(11.f, 15.f, h * .47f), Font::bold));
    }
    Font getComboBoxFont(ComboBox &b) override {
        return Font(FontOptions(b.getHeight() * .48f, Font::bold));
    }
    void drawButtonBackground(Graphics &g, Button &b, const Colour &, bool over, bool down) override {
        auto rect = b.getLocalBounds().toFloat().reduced(.7f);
        auto base = b.getToggleState() ? copper : Colour(0xff262a2e);
        g.setColour(base.brighter(down ? .25f : over ? .12f : 0.f));
        g.fillRoundedRectangle(rect, 5);
        g.setColour(Colours::white.withAlpha(.13f));
        g.drawRoundedRectangle(rect, 5, 1);
    }
    void drawRotarySlider(Graphics &g, int x, int y, int w, int h, float fraction, float start, float end,
                          Slider &slider) override {
        float cx = x + w * .5f, cy = y + h * .5f, R = .49f * std::min(w, h),
              angle = lerp(start, end, fraction);
        bool hero = slider.getName() == "Focus";
        auto circle = [&](float r) { return Rectangle<float>(cx - r, cy - r, 2 * r, 2 * r); };
        auto arc = [&](float r, float from, float to, float thickness, Colour colour) {
            Path path;
            path.addCentredArc(cx, cy, r, r, 0, from, to, true);
            g.setColour(colour);
            g.strokePath(path, PathStrokeType(thickness, PathStrokeType::curved, PathStrokeType::rounded));
        };
        auto radial = [&](float a, float a0, float a1, float thick) {
            g.drawLine(cx + sin(a) * a0, cy - cos(a) * a0, cx + sin(a) * a1, cy - cos(a) * a1, thick);
        };
        int ticks = hero ? 60 : 20;
        for (int i = 0; i <= ticks; i++) {
            float a = lerp(start, end, float(i) / ticks);
            g.setColour(a <= angle ? copper : muted.withAlpha(.55f));
            radial(a, R * (i % 5 ? .94f : .90f), R, i % 5 ? 1.f : 1.8f);
        }
        g.setColour(Colours::black.withAlpha(.52f));
        g.fillEllipse(circle(.82f * R).translated(0, .052f * R));
        arc(.85f * R, start, end, .042f * R, ink);
        arc(.85f * R, start, angle, .04f * R, copper);
        auto metal = [&](float r, Colour upper, Colour lower) {
            ColourGradient grad(upper, cx - .35f * r, cy - r, lower, cx + .35f * r, cy + r, false);
            grad.addColour(.43, upper.interpolatedWith(lower, .67f));
            grad.addColour(.84, lower);
            g.setGradientFill(grad);
            g.fillEllipse(circle(r));
        };
        metal(.79f * R, Colour(0xff606163), Colour(0xff07090a));
        metal(.745f * R, hero ? Colour(0xffffd6ab) : Colour(0xff777b80),
              hero ? Colour(0xff84472c) : Colour(0xff23272b));
        if (hero) {
            for (float t = -.72f; t < .72f; t += 1 / R) {
                float length = R * std::sqrt(.54f - t * t);
                g.setColour(Colours::white.withAlpha(.055f * (1 + sin(t * 422))));
                g.drawHorizontalLine(int(cy + t * R), cx - length, cx + length);
            }
        }
        metal(.68f * R, Colour(0xff484c50), Colour(0xff191b1f));
        // Machined rim with opposing highlights and an inset face.
        for (int i = 0; i < 12; ++i) {
            float radius = (.675f - .009f * i) * R;
            arc(radius, -.95f, .72f, .65f, ivory.withAlpha(i % 2 ? .12f : .035f));
            arc(radius, 2.2f, 4.2f, .7f, ink.withAlpha(.32f));
        }
        if (!slider.isEnabled()) {
            g.setColour(ink.withAlpha(.55f));
            g.fillEllipse(circle(.8f * R));
        }
        g.setColour(hero ? ivory : copper);
        radial(angle, .46f * R, .715f * R, std::max(2.f, .033f * R));
        if (hero) {
            g.setFont(Font(FontOptions(.137f * R, Font::bold)).withExtraKerningFactor(.17f));
            g.setColour(ivory);
            g.drawText("FOCUS", circle(.49f * R).translated(0, -.14f * R), Justification::centred);
            g.setFont(Font(FontOptions(.315f * R, Font::bold)));
            g.setColour(copper);
        }
    }
};
class Panel final : public AudioProcessorEditor, private Timer {
    Processor &proc;
    Finish finish;
    Slider knobs[style];
    TextButton buttons[countKeys];
    std::unique_ptr<State::SliderAttachment> sliders[style];
    std::unique_ptr<State::ButtonAttachment> toggles[countKeys];
    ComboBox presets, page, colour;
    std::unique_ptr<State::ComboBoxAttachment> colourAttachment;
    float spectrum[bins]{};
    TextButton detail{"DETAIL"}, ab{"A  /  B"}, learn{"LEARN"}, apply{"Apply"}, undo{"Undo"};
    Values saved{};
    bool expanded = false, canUndo = false;
    float scale = 1, reading[4]{};
    Image texture{Image::RGB, 1000, 720, true};
    String info, line2;
    Rectangle<int> box(int x, int y, int w, int h) const {
        return Rectangle<float>(x * scale, y * scale, w * scale, h * scale).toNearestInt();
    }
    void show(Component &c, int x, int y, int w, int h) {
        c.setBounds(box(x, y, w, h));
        c.setVisible(true);
    }
    void dial(int i, int x, int y, int w, int h) {
        auto &k = knobs[i];
        show(k, x, y, w, h);
        k.setTextBoxStyle(Slider::TextBoxBelow, false, roundToInt(100 * scale), roundToInt(21 * scale));
    }
    void timerCallback() override {
        for (int i = 0; i < 4; i++)
            reading[i] = std::max(reading[i] * .84f, proc.meters[i].exchange(0));
        auto &a = proc.advice;
        int st = a.status.load();
        const bool canWiden = proc.stereo.load();
        knobs[width].setEnabled(canWiden);
        for (int key : {widMute, widSolo, mod})
            buttons[key].setEnabled(canWiden);
        bool serial = buttons[serialOn].getToggleState();
        for (int key : {ratio, attack, release, knee})
            knobs[key].setEnabled(!serial);
        for (int i = 0; i < bins; ++i)
            spectrum[i] = std::max(.89f * spectrum[i], unit((.5f * db(a.display[i].exchange(0.f)) + 72) / 72));
        repaint(box(120, 90, 155, 38));
        learn.setButtonText(st == 1 ? "Cancel" : "LEARN");
        apply.setEnabled(st == 2);
        undo.setEnabled(canUndo);
        presets.setSelectedId(1 + roundToInt(proc.values()[style]), dontSendNotification);
        ab.setButtonText(proc.bank ? "B   >   A" : "A   >   B");
        info = "Learn from 8 seconds of active voice";
        line2 = proc.hasSide ? "Mix reference   /   " + regions() : "Mix reference unavailable";
        if (st == 1)
            info = "Listening   " + String(a.progress.load() / 10., 1) + " / 8 s active";
        if (st == 3)
            info = "Insufficient voice   /   settings unchanged";
        if ((st == 2 || st == 4) && !(proc.hasSide && buttons[context].getToggleState())) {
            int flags = a.flags;
            info = String(st == 4 ? "Applied   " : "Suggested   ") + "Thr " +
                   String(proposal()[thresh], 1) + " dB    Body " + String(proposal()[body], 1) +
                   "    Pres " + String(proposal()[presence], 1) + "    Air " + String(proposal()[air], 1);
            line2 = "RMS " + String(a.level.load(), 1) + "   Peak " + String(a.peak.load(), 1) +
                    "   Crest " + String(a.crest.load(), 1) + " dB";
            if (a.resonanceHz.load() > 0)
                line2 += "   Peak band " + String(a.resonanceHz.load()) + " Hz";
            if (flags & 1)
                line2 += "   Noise uncertain";
            if (flags & 2)
                line2 += "   Clipping";
            if (flags & 4)
                line2 += "   High noise";
        }
        repaint(box(38, 108, 242, 304));
        repaint(box(720, 108, 242, 304));
        repaint(box(135, 641, 650, 70));
    }
    String regions() const {
        String s;
        for (int i = 0; i < 5; i++)
            if (proc.advice.masks.load() & (1 << i))
                s += String(int(Analyzer::centres[i])) + " Hz   ";
        return s.isEmpty() ? "No masking detected" : s;
    }
    Values proposal() const {
        auto v = proc.values();
        auto &a = proc.advice;
        if (a.status == 4)
            return v;
        v[thresh] = lerp(v[thresh], a.threshold.load(), (a.flags.load() & 6) ? .35f : 1.f);
        v[body] = jlimit(-6.f, 6.f, v[body] + a.tone[0] + a.tone[1]);
        v[presence] = jlimit(-6.f, 6.f, v[presence] + a.tone[2]);
        v[air] = jlimit(-6.f, 6.f, v[air] + a.tone[3]);
        return v;
    }

  public:
    Panel(Processor &processor) : AudioProcessorEditor(processor), proc(processor) {
        setLookAndFeel(&finish);
        Random rng(9);
        for (int y = 0; y < 720; y++) {
            int stripe = rng.nextInt(4);
            for (int x = 0; x < 1000; x++) {
                int c =
                    24 + stripe + rng.nextInt(6) + int(13 * (1 - y / 720.f) - 7 * sq((x - 500) / 500.f));
                texture.setPixelAt(x, y, Colour::fromRGB(uint8(c), uint8(c + 3), uint8(c + 6)));
            }
        }
        for (int i = 0; i < style; i++) {
            auto &k = knobs[i];
            auto s = specs[i];
            addChildComponent(k);
            k.setName(s.name);
            k.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
            k.setRotaryParameters(1.22f * pi, 2.78f * pi, true);
            sliders[i] = std::make_unique<State::SliderAttachment>(proc.state, s.id, k);
            k.setDoubleClickReturnValue(true, s.init);
            k.setNumDecimalPlacesToDisplay(s.hi >= 1000 ? 0 : i == ratio || i == beats ? 2 : 1);
            k.textFromValueFunction = [s, i](double v) {
                return String(v, i == focus || s.hi >= 1000 ? 0
                                 : i == ratio || i == beats ? 2
                                                            : 1) +
                       (i == focus ? "" : " ") + s.unit;
            };
            k.updateText();
            k.valueFromTextFunction = [](const String &t) {
                return t.replaceCharacter(',', '.').getDoubleValue();
            };
        }
        for (int i = style + 1; i < colourMode; i++) {
            auto &b = buttons[i];
            addChildComponent(b);
            b.setButtonText(specs[i].name);
            b.setClickingTogglesState(true);
            toggles[i] = std::make_unique<State::ButtonAttachment>(proc.state, specs[i].id, b);
        }
        for (auto *b : {&detail, &ab, &learn, &apply, &undo})
            addAndMakeVisible(b);
        addAndMakeVisible(presets);
        addChildComponent(page);
        addChildComponent(colour);
        colour.addItemList({"Velvet", "Edge", "Bloom"}, 1);
        colour.setName("Harmonic profile");
        colourAttachment = std::make_unique<State::ComboBoxAttachment>(
            proc.state, specs[colourMode].id, colour);
        for (int i = 0; i < 7; i++)
            presets.addItem(names[i], i + 1);
        presets.onChange = [this] { proc.load(preset(presets.getSelectedId() - 1)); };
        page.addItemList({"Tone", "Dynamics", "De-esser & drive", "Layers", "Delay", "Plate & mix"}, 1);
        page.setSelectedId(1, dontSendNotification);
        page.onChange = [this] {
            resized();
            repaint();
        };
        detail.onClick = [this] {
            expanded = !expanded;
            detail.setButtonText(expanded ? "MAIN" : "DETAIL");
            resized();
            repaint();
        };
        ab.onClick = [this] { proc.swapBank(); };
        learn.onClick = [this] {
            auto &a = proc.advice;
            if (a.status == 1)
                a.cancel();
            else
                a.begin();
            timerCallback();
        };
        apply.onClick = [this] {
            if (proc.advice.status != 2)
                return;
            saved = proc.values();
            proc.load(proposal());
            canUndo = true;
            proc.advice.status = 4;
            timerCallback();
        };
        undo.onClick = [this] {
            for (auto i : {thresh, body, presence, air})
                proc.edit(i, saved[i]);
            canUndo = false;
            proc.advice.cancel();
            timerCallback();
        };
        setResizable(true, true);
        setResizeLimits(800, 576, 1600, 1152);
        getConstrainer()->setFixedAspectRatio(1000. / 720);
        setSize(1000, 720);
        timerCallback();
        startTimerHz(30);
    }
    ~Panel() override {
        stopTimer();
        setLookAndFeel(nullptr);
    }

    void resized() override {
        scale = getWidth() / 1000.f;
        for (auto &k : knobs)
            k.setVisible(false);
        for (auto &b : buttons)
            b.setVisible(false);
        show(presets, 322, 19, 224, 36);
        show(ab, 557, 19, 88, 36);
        show(buttons[match], 704, 19, 99, 36);
        show(buttons[compare], 810, 19, 70, 36);
        show(detail, 892, 19, 84, 36);
        dial(focus, 335, 80, 330, 333);
        dial(input, 123, 168, 146, 167);
        dial(output, 731, 168, 146, 167);
        page.setVisible(expanded);
        colour.setVisible(false);
        auto row = [&](std::initializer_list<int> ids, std::initializer_list<int> switches) {
            int n = int(ids.size()), left = expanded ? 193 : 24, step = (976 - left) / n;
            int j = 0;
            for (auto key : ids)
                dial(key, left + step * j++, expanded ? 467 : 469, step, expanded ? 117 : 141);
            j = 0;
            int s = std::max(1, int(switches.size()));
            for (auto key : switches)
                show(buttons[key], left + (782 * j++) / s, 590, 782 / s - 6, 28);
        };
        if (!expanded)
            row({body, density, presence, width, space}, {});
        else {
            show(page, 19, 486, 171, 34);
            show(buttons[context], 20, 536, 167, 34);
            switch (page.getSelectedId()) {
            case 1:
                row({cut, body, bodyHz, presence, presHz, air, airHz}, {hpOn, eqOn});
                break;
            case 2:
                row({target, thresh, ratio, attack, release, knee, makeup}, {levelOn, compOn, serialOn});
                break;
            case 3:
                row({ess, essHz, essThr, drive}, {essOn, listen, satOn});
                break;
            case 4:
                show(colour, 20, 582, 167, 34);
                row({density, harm, width}, {denMute, denSolo, harMute, harSolo, widMute, widSolo, mod});
                break;
            case 5:
                row({space, delayMs, beats, feedback, echo}, {delayOn, sync});
                break;
            case 6:
                row({space, pre, vox::decay, lowCut, plate, mix}, {verbOn});
                break;
            }
        }
        show(learn, 24, 655, 106, 37);
        show(apply, 788, 655, 88, 37);
        show(undo, 885, 655, 85, 37);
    }
    void paint(Graphics &g) override {
        g.drawImage(texture, getLocalBounds().toFloat());
        g.addTransform(AffineTransform::scale(scale));
        auto label = [&](String s, int x, int y, int w, int h, float size, Colour col = ivory) {
            g.setColour(col);
            g.setFont(Font(FontOptions(size, Font::bold)));
            g.drawText(s, x, y, w, h, Justification::centred, false);
        };
        for (int y : {74, 431, 632}) {
            g.setColour(ink);
            g.fillRect(0, y, 1000, 2);
            g.setColour(Colours::white.withAlpha(.09f));
            g.fillRect(0, y + 2, 1000, 1);
        }
        g.setColour(Colours::black.withAlpha(.25f));
        g.fillRect(0, 0, 1000, 74);
        g.fillRect(0, 634, 1000, 86);
        Path logo;
        logo.startNewSubPath(26, 21);
        logo.lineTo(37, 21);
        logo.lineTo(48, 43);
        logo.lineTo(61, 16);
        logo.lineTo(70, 16);
        logo.lineTo(51, 56);
        logo.lineTo(44, 56);
        logo.closeSubPath();
        g.setColour(copper);
        g.fillPath(logo);
        label("TT VOX", 68, 12, 102, 48, 30);
        label("INPUT SPECTRUM", 123, 78, 146, 15, 11, muted);
        for (int k = 0; k < bins; ++k) {
            int x = 130 + 9 * k;
            g.setColour(ink);
            g.fillRect(x, 96, 6, 25);
            int height = roundToInt(25 * spectrum[k]);
            g.setColour(k < 6 ? copper : mint);
            g.fillRect(x, 121 - height, 6, height);
        }
        label("0", 366, 354, 42, 20, 14, muted);
        label("100", 592, 354, 42, 20, 14, muted);
        label("INPUT", 128, 129, 136, 24, 16);
        label("OUTPUT", 736, 129, 136, 24, 16);
        for (int i = 0; i < 2; i++) {
            int x = i ? 924 : 54;
            g.setColour(ink);
            g.fillRoundedRectangle(float(x - 4), 116, 30, 256, 6);
            for (int j = 0; j < 41; j++) {
                float d = -60 + 1.5f * j;
                int y = 362 - j * 6;
                g.setColour(db(reading[i]) >= d ? (d >= 0    ? Colour(0xffff714d)
                                                   : d >= -9 ? copper
                                                             : mint)
                                                : Colour(0xff33383c));
                g.fillRect(x, y, 22, 4);
                if (j % 8 == 0)
                    label(String(int(d)), i ? 881 : 78, y - 9, 40, 20, 13, muted);
            }
            label(reading[i] > 1e-6 ? String(db(reading[i]), 1) : "-inf", x - 26, 378, 74, 21, 15);
            int sx = i ? 731 : 123;
            label(i ? "DE-ESS" : (buttons[serialOn].getToggleState() ? "FET + OPTO GR" : "CLEAN GR"), sx, 350, 146, 21, 13, muted);
            label(String(reading[2 + i], 1) + " dB", sx, 371, 146, 24, 19, copper);
        }
        if (expanded)
            label("MODULE", 28, 449, 149, 26, 14, copper);
        for (int i = body; i < style; i++)
            if (knobs[i].isVisible()) {
                auto r = knobs[i].getBounds();
                int x = roundToInt(r.getX() / scale), w = roundToInt(r.getWidth() / scale);
                label(i == width && !proc.stereo.load() ? "Width / mono" : specs[i].name, x, 443, w, 24, expanded ? 14.f : 17.f);
                if (!expanded && i != space) {
                    g.setColour(Colours::white.withAlpha(.08f));
                    g.fillRect(x + w, 470, 1, 130);
                }
            }
        label(info, 137, 646, 642, 25, 16);
        label(line2, 137, 674, 642, 24, 15, muted);
    }
};
AudioProcessorEditor *Processor::createEditor() { return new Panel(*this); }
} // namespace vox
