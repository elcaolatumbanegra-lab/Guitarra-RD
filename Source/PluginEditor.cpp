#include "PluginEditor.h"
#include "BinaryData.h"

namespace
{
    const juce::Colour blue (0xff16a3ff), gold (0xfff2b632), dark (0xff12161c), edge (0xff5a6270);
    constexpr int designW = 1536, designH = 1130;
    juce::String u (const char* s) { return juce::String::fromUTF8 (s); }
    juce::Font bold (float h) { return juce::Font (juce::FontOptions (h, juce::Font::bold)); }

    void box (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title = {})
    {
        auto f = r.toFloat();
        g.setGradientFill ({ juce::Colour (0xff242a33), 0, f.getY(), dark, 0, f.getBottom(), false });
        g.fillRoundedRectangle (f, 10.0f);
        g.setColour (edge);
        g.drawRoundedRectangle (f.reduced (1.0f), 10.0f, 2.0f);
        if (title.isNotEmpty())
        {
            g.setColour (juce::Colours::white);
            g.setFont (bold (18.0f));
            g.drawFittedText (title, r.withHeight (34).reduced (4, 2), juce::Justification::centred, 1);
        }
    }
    const juce::Rectangle<int> categoryArea (28, 244, 266, 420);
}

RDLook::RDLook()
{
    setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1b2028));
    setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff0b66d8));
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff0c0f13));
    setColour (juce::ComboBox::outlineColourId, edge);
    setColour (juce::PopupMenu::backgroundColourId, dark);
    setColour (juce::ListBox::backgroundColourId, juce::Colour (0xf2101318));
    setColour (juce::ListBox::outlineColourId, blue);
    setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xee0c0f13));
    setColour (juce::TextEditor::outlineColourId, edge);
    setColour (juce::TextEditor::focusedOutlineColourId, blue);
}

void RDLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                               float start, float end, juce::Slider& slider)
{
    auto area = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (3.0f);
    const float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f;
    const auto c = area.getCentre();
    const float angle = start + pos * (end - start);
    const float thickness = juce::jmax (4.0f, r * 0.13f);

    auto arc = [&] (float to, juce::Colour colour, float t)
    {
        juce::Path p;
        p.addCentredArc (c.x, c.y, r - t * 0.5f, r - t * 0.5f, 0, start, to, true);
        g.setColour (colour);
        g.strokePath (p, juce::PathStrokeType (t, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    };
    arc (end, juce::Colour (0xff05070a), thickness);
    arc (angle, blue.withAlpha (0.28f), thickness * 1.9f);   // halo
    arc (angle, slider.isEnabled() ? blue : edge, thickness);

    const float k = r - thickness * 1.8f;
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.fillEllipse (c.x - k, c.y - k + 3.0f, k * 2, k * 2);
    g.setGradientFill ({ juce::Colour (0xff8a929c), c.x - k, c.y - k, juce::Colour (0xff15181d), c.x + k, c.y + k, false });
    g.fillEllipse (c.x - k, c.y - k, k * 2, k * 2);
    g.setGradientFill ({ juce::Colour (0xff2b3038), c.x, c.y - k, juce::Colour (0xff555c66), c.x, c.y + k, false });
    g.fillEllipse (juce::Rectangle<float> (k * 1.6f, k * 1.6f).withCentre (c));
    g.setColour (juce::Colours::white);
    g.drawLine ({ c.getPointOnCircumference (k * 0.45f, angle), c.getPointOnCircumference (k * 0.85f, angle) }, 3.0f);
}

void RDLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.5f);
    auto colour = findColour (b.getToggleState() ? juce::TextButton::buttonOnColourId : juce::TextButton::buttonColourId);
    if (over) colour = colour.brighter (0.15f);
    if (down) colour = colour.darker (0.2f);
    g.setGradientFill ({ colour.brighter (0.2f), 0, r.getY(), colour.darker (0.2f), 0, r.getBottom(), false });
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (b.getToggleState() ? blue : edge);
    g.drawRoundedRectangle (r, 6.0f, 1.5f);
}

//==============================================================================
RDPanel::RDPanel (GuitarraRDProcessor& p)
    : processor (p), piano (p.keyboard, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    background = juce::ImageCache::getFromMemory (BinaryData::fondo_jpg, BinaryData::fondo_jpgSize);

    addKnob ("volume", {}, { 46, 708, 100, 100 });
    addKnob ("pan",    {}, { 183, 708, 100, 100 });
    addKnob ("tone",   {}, { 316, 708, 100, 100 });
    addKnob ("low",      "LOW",      { 457, 712, 80, 80 });
    addKnob ("mid",      "MID",      { 544, 712, 80, 80 });
    addKnob ("high",     "HIGH",     { 631, 712, 80, 80 });
    addKnob ("presence", "PRESENCE", { 718, 712, 80, 80 });
    addKnob ("reverb", {}, { 858, 704, 94, 94 });
    addKnob ("delay",  {}, { 1032, 704, 94, 94 });
    addKnob ("chorus",  "CHORUS",  { 1196, 710, 86, 86 });
    addKnob ("flanger", "FLANGER", { 1299, 710, 86, 86 });
    addKnob ("phaser",  "PHASER",  { 1406, 710, 86, 86 });
    addKnob ("velocity", {}, { 301, 892, 80, 80 });

    // Barra inferior adicional
    int x = 34;
    for (auto [id, label] : { std::pair { "attack", "ATAQUE" }, { "release", "LIBERACI\xc3\x93N" }, { "bright", "BRILLO" },
                              { "decay", "SOSTENIDO" }, { "body", "CAJA" }, { "dynamics", "DIN\xc3\x81MICA" },
                              { "feedback", "REPETICI\xc3\x93N" }, { "arpGate", "DURACI\xc3\x93N ARP" } })
    {
        addKnob (id, u (label), { x, 1032, 66, 62 });
        x += 90;
    }
    addChoice ("arpRate", { 770, 1062, 90, 28 });
    addChoice ("arpDir",  { 866, 1062, 130, 28 });
    addChoice ("arpOct",  { 1002, 1062, 60, 28 });
    addChoice ("reverbType", { 846, 815, 118, 28 });
    addChoice ("delayDiv",   { 1022, 815, 114, 28 });

    x = 1088;
    int i = 0;
    for (auto [id, text] : { std::pair { "eqOn", "EQ" }, { "reverbOn", "Reverb" }, { "delayOn", "Delay" }, { "dynOn", "Din\xc3\xa1mica" },
                             { "chorusOn", "Chorus" }, { "flangerOn", "Flanger" }, { "phaserOn", "Phaser" } })
    {
        addToggle (id, u (text), { x + (i % 4) * 105, 1040 + (i / 4) * 34, 100, 30 });
        ++i;
    }

    for (auto* b : { &previous, &next, &name, &normal, &arp, &save, &load, &samples })
        addAndMakeVisible (b);
    previous.setBounds (1103, 253, 42, 40);
    name.setBounds (1150, 253, 302, 40);
    next.setBounds (1457, 253, 42, 40);
    save.setBounds (1095, 306, 112, 32);
    load.setBounds (1212, 306, 112, 32);
    samples.setBounds (1329, 306, 176, 32);
    normal.setBounds (36, 918, 104, 50);
    arp.setBounds (146, 918, 108, 50);

    previous.onClick = [this] { processor.stepPreset (-1); };
    next.onClick = [this] { processor.stepPreset (1); };
    name.onClick = [this] { list.setVisible (! list.isVisible()); refreshList(); };
    normal.onClick = [this] { setMode (0); };
    arp.onClick = [this] { setMode (1); };
    save.onClick = [this] { chooseSave(); };
    load.onClick = [this] { chooseLoad(); };
    samples.onClick = [this] { chooseBank(); };

    addAndMakeVisible (search);
    search.setBounds (1095, 344, 410, 32);
    search.setFont (bold (17.0f));
    search.setTextToShowWhenEmpty ("Buscar preset por nombre...", juce::Colours::grey);
    search.onTextChange = [this] { list.setVisible (true); refreshList(); };
    search.onEscapeKey = [this] { list.setVisible (false); };

    addAndMakeVisible (piano);
    piano.setBounds (420, 871, 984, 124);
    piano.setAvailableRange (36, 96);
    piano.setLowestVisibleKey (36);
    piano.setKeyWidth (984.0f / 36.0f);
    piano.setScrollButtonsVisible (false);
    piano.setOctaveForMiddleC (4);
    piano.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, blue.withAlpha (0.85f));
    piano.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, gold.withAlpha (0.35f));

    addChildComponent (list);
    list.setBounds (1095, 380, 410, 280);
    list.setRowHeight (28);
    list.setOutlineThickness (2);

    setSize (designW, designH);
    startTimerHz (30);
}

RDPanel::~RDPanel() { stopTimer(); list.setModel (nullptr); }

void RDPanel::addKnob (const char* id, const juce::String& label, juce::Rectangle<int> bounds)
{
    auto k = std::make_unique<Knob>();
    k->label = label;
    k->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k->slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    k->slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    k->slider.setBounds (bounds);
    addAndMakeVisible (k->slider);
    k->attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, id, k->slider);
    auto* param = processor.apvts.getParameter (id);
    k->slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
    k->slider.setTitle (param->getName (64));
    k->slider.onValueChange = [this] { repaint(); };
    knobs.push_back (std::move (k));
}

void RDPanel::addChoice (const char* id, juce::Rectangle<int> bounds)
{
    auto c = std::make_unique<Choice>();
    c->box.addItemList (static_cast<juce::AudioParameterChoice*> (processor.apvts.getParameter (id))->choices, 1);
    c->box.setBounds (bounds);
    addAndMakeVisible (c->box);
    c->attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, id, c->box);
    choices.push_back (std::move (c));
}

void RDPanel::addToggle (const char* id, const juce::String& text, juce::Rectangle<int> bounds)
{
    auto t = std::make_unique<Toggle>();
    t->button.setButtonText (text);
    t->button.setClickingTogglesState (true);
    t->button.setBounds (bounds);
    addAndMakeVisible (t->button);
    t->attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, id, t->button);
    toggles.push_back (std::move (t));
}

void RDPanel::setMode (int mode)
{
    auto* p = processor.apvts.getParameter ("mode");
    p->beginChangeGesture();
    p->setValueNotifyingHost ((float) mode);
    p->endChangeGesture();
}

void RDPanel::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1a0d06));
    g.drawImage (background, 0, 0, 1536, 1024, 0, 0, background.getWidth(), background.getHeight());

    // Paneles funcionales encima de los controles dibujados en la imagen
    box (g, { 22, 202, 278, 466 }, u ("CATEGORÍAS"));
    for (int i = 0; i < 17; ++i)
    {
        auto row = categoryArea.withY (categoryArea.getY() + i * 24).withHeight (23);
        g.setColour (i == category ? juce::Colour (0xff0b66d8) : juce::Colour (0xff0d1015));
        g.fillRoundedRectangle (row.toFloat(), 4.0f);
        g.setColour (i == category ? juce::Colours::white : gold);
        g.fillEllipse ((float) row.getX() + 10, (float) row.getY() + 8, 7, 7);
        g.setColour (juce::Colours::white);
        g.setFont (bold (15.0f));
        const auto text = i < 15 ? presetCategories()[i] : juce::String (i == 15 ? "Todos" : "Mis presets");
        g.drawText (text, row.withTrimmedLeft (30), juce::Justification::centredLeft);
    }
    box (g, { 1089, 218, 422, 166 }, {});
    g.setColour (juce::Colours::white);
    g.setFont (bold (18.0f));
    g.drawText ("PRESETS", 1089, 224, 422, 24, juce::Justification::centred);

    box (g, { 24, 674, 144, 173 }, "VOLUMEN");
    box (g, { 171, 674, 128, 173 }, "PANEO");
    box (g, { 302, 674, 132, 173 }, "TONO");
    box (g, { 442, 673, 370, 176 }, "ECUALIZADOR (EQ)");
    box (g, { 820, 672, 170, 177 }, "REVERB");
    box (g, { 998, 672, 163, 177 }, "DELAY");
    box (g, { 1169, 672, 347, 177 }, "EFECTOS EXTRA");
    box (g, { 22, 866, 244, 132 });
    box (g, { 274, 866, 135, 132 });
    box (g, { 1423, 866, 92, 132 });
    g.setColour (juce::Colours::white);
    g.setFont (bold (16.0f));
    g.drawText ("MODO DE TOQUE", 22, 880, 244, 22, juce::Justification::centred);
    g.drawText ("VELOCIDAD", 274, 870, 135, 20, juce::Justification::centred);

    box (g, { 22, 1024, 726, 100 });
    box (g, { 756, 1024, 318, 100 });
    box (g, { 1082, 1024, 434, 100 });
    g.setColour (gold);
    g.setFont (bold (15.0f));
    g.drawText (u ("ARPEGIADOR:  división, dirección, octavas"), 756, 1032, 318, 22, juce::Justification::centred);

    for (auto& k : knobs)
    {
        const auto b = k->slider.getBounds();
        const auto value = k->slider.getTextFromValue (k->slider.getValue());
        g.setColour (juce::Colours::white);
        if (b.getY() > 1000)   // barra inferior: el valor aparece bajo el nombre
        {
            g.setFont (bold (11.0f));
            g.drawText (k->label, b.getX() - 12, 1093, b.getWidth() + 24, 13, juce::Justification::centred);
            g.setColour (blue.brighter (0.5f));
            g.drawText (value, b.getX() - 12, 1107, b.getWidth() + 24, 13, juce::Justification::centred);
        }
        else
        {
            g.setFont (bold (b.getWidth() > 90 ? 18.0f : 15.0f));
            const bool hasLabel = k->label.isNotEmpty();
            if (hasLabel) g.drawText (k->label, b.getX() - 8, 800, b.getWidth() + 16, 20, juce::Justification::centred);
            const int y = hasLabel ? 822 : (b.getY() > 870 ? 974 : (b.getWidth() == 94 ? 797 : 814));
            g.drawText (value, b.getX() - 8, y, b.getWidth() + 16, 20, juce::Justification::centred);
        }
    }

    // Notas que se estan tocando
    juce::StringArray playing;
    for (int n = 0; n < 128 && playing.size() < 10; ++n)
        if (processor.keyboard.isNoteOnForChannels (0xffff, n))
            playing.add (juce::MidiMessage::getMidiNoteName (n, true, true, 4));
    if (! playing.isEmpty())
    {
        const juce::Rectangle<int> r (568, 632, 400, 30);
        g.setColour (dark.withAlpha (0.85f));
        g.fillRoundedRectangle (r.toFloat(), 8.0f);
        g.setColour (blue.brighter (0.6f));
        g.setFont (bold (17.0f));
        g.drawFittedText (playing.joinIntoString ("  "), r.reduced (8, 0), juce::Justification::centred, 1);
    }

    // Medidores estereo
    for (int ch = 0; ch < 2; ++ch)
    {
        const float level = ch == 0 ? levelL : levelR;
        const float lit = juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (level, -48.0f) + 48.0f) / 48.0f) * 16.0f;
        for (int s = 0; s < 16; ++s)
        {
            g.setColour ((float) s < lit ? (s > 13 ? gold : blue) : juce::Colour (0xff0a2233));
            g.fillRect (1441 + ch * 31, 984 - s * 7, 25, 5);
        }
    }
}

void RDPanel::resized() {}

void RDPanel::mouseDown (const juce::MouseEvent& e)
{
    list.setVisible (false);
    if (categoryArea.contains (e.getPosition()))
    {
        category = juce::jlimit (0, 16, (e.y - categoryArea.getY()) / 24);
        search.clear();
        list.setVisible (true);
        refreshList();
    }
    repaint();
}

void RDPanel::refreshList()
{
    rows.clear();
    const auto query = search.getText().trim();
    const auto& factory = factoryPresets();
    if (category != 16)
        for (int i = 0; i < (int) factory.size(); ++i)
            // al buscar se busca en todas las categorias
            if ((query.isNotEmpty() || category == 15 || factory[(size_t) i].category == category)
                && factory[(size_t) i].name.containsIgnoreCase (query))
                rows.push_back ({ factory[(size_t) i].name, i, {} });
    if (category == 16 || query.isNotEmpty())
        for (auto& f : GuitarraRDProcessor::userPresetFolder().findChildFiles (juce::File::findFiles, false, "*.grd"))
            if (f.getFileNameWithoutExtension().containsIgnoreCase (query))
                rows.push_back ({ f.getFileNameWithoutExtension(), -1, f });
    list.updateContent();
    list.repaint();
    list.toFront (false);
}

void RDPanel::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool)
{
    if (! juce::isPositiveAndBelow (row, (int) rows.size())) return;
    const bool current = rows[(size_t) row].text == processor.presetName;
    if (current) g.fillAll (juce::Colour (0xff0b66d8));
    g.setColour (juce::Colours::white);
    g.setFont (bold (16.0f));
    g.drawText (rows[(size_t) row].text, 10, 0, w - 20, h, juce::Justification::centredLeft);
}

void RDPanel::listBoxItemClicked (int row, const juce::MouseEvent&)
{
    if (! juce::isPositiveAndBelow (row, (int) rows.size())) return;
    const auto& r = rows[(size_t) row];
    if (r.factory >= 0) processor.loadFactoryPreset (r.factory);
    else processor.loadUserPreset (r.file);
    list.repaint();
}

void RDPanel::chooseSave()
{
    const auto folder = GuitarraRDProcessor::userPresetFolder();
    folder.createDirectory();
    chooser = std::make_unique<juce::FileChooser> ("Guardar preset", folder.getChildFile ("Mi preset.grd"), "*.grd");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                          | juce::FileBrowserComponent::warnAboutOverwriting, [this] (const juce::FileChooser& fc)
    {
        const auto f = fc.getResult();
        if (f != juce::File() && ! processor.saveUserPreset (f.withFileExtension ("grd")))
            juce::AlertWindow::showAsync (juce::MessageBoxOptions().withTitle ("Guitarra RD")
                .withMessage ("No se pudo guardar el preset").withButton ("OK"), nullptr);
    });
}

void RDPanel::chooseLoad()
{
    chooser = std::make_unique<juce::FileChooser> ("Cargar preset", GuitarraRDProcessor::userPresetFolder(), "*.grd");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this] (const juce::FileChooser& fc)
    {
        if (fc.getResult().existsAsFile()) processor.loadUserPreset (fc.getResult());
    });
}

void RDPanel::chooseBank()
{
    if (processor.bankPath.isNotEmpty()) { processor.clearBank(); return; }
    chooser = std::make_unique<juce::FileChooser> ("Carpeta de muestras WAV (E2.wav, A2.wav ...)");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                          [this] (const juce::FileChooser& fc)
    {
        if (fc.getResult() == juce::File()) return;
        const auto error = processor.loadBank (fc.getResult());
        if (error.isNotEmpty())
            juce::AlertWindow::showAsync (juce::MessageBoxOptions().withTitle ("Guitarra RD")
                .withMessage (error).withButton ("OK"), nullptr);
    });
}

void RDPanel::timerCallback()
{
    levelL = juce::jmax (processor.meterL.exchange (0), levelL * 0.85f);
    levelR = juce::jmax (processor.meterR.exchange (0), levelR * 0.85f);
    name.setButtonText (processor.presetName);
    samples.setButtonText (processor.bankPath.isEmpty() ? "Muestras WAV" : "Quitar muestras");
    const bool arpOn = processor.apvts.getRawParameterValue ("mode")->load() > 0.5f;
    normal.setToggleState (! arpOn, juce::dontSendNotification);
    arp.setToggleState (arpOn, juce::dontSendNotification);
    repaint (0, 625, designW, designH - 625);
}

//==============================================================================
GuitarraRDEditor::GuitarraRDEditor (GuitarraRDProcessor& p) : AudioProcessorEditor (p), panel (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (panel);
    setResizable (true, true);
    setResizeLimits (768, 565, designW, designH);
    getConstrainer()->setFixedAspectRatio ((double) designW / designH);
    setSize (1075, 791);
}

GuitarraRDEditor::~GuitarraRDEditor() { setLookAndFeel (nullptr); }

void GuitarraRDEditor::resized()
{
    panel.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) designW));
}
