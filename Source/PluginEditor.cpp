#include "PluginProcessor.h"
#include "PluginEditor.h"

DrumSynthesizerAudioProcessorEditor::DrumSynthesizerAudioProcessorEditor(DrumSynthesizerAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setLookAndFeel(&customLookAndFeel);
    setSize(1060, 720);

    // ----------------------------------------------------------------
    // 1. Header Controls
    // ----------------------------------------------------------------
    keyComboBox.addItemList({ "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" }, 1);
    addAndMakeVisible(keyComboBox);
    keyAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        audioProcessor.apvts, "master_key", keyComboBox);

    semitoneSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    semitoneSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 45, 18);
    addAndMakeVisible(semitoneSlider);
    semitoneLabel.setText("Transpose", juce::dontSendNotification);
    semitoneLabel.setFont(juce::FontOptions(11.0f, juce::Font::plain));
    semitoneLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(semitoneLabel);
    semitoneAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, "master_pitch", semitoneSlider);

    masterVolumeSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    masterVolumeSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 48, 18);
    addAndMakeVisible(masterVolumeSlider);
    masterVolumeLabel.setText("Master Vol", juce::dontSendNotification);
    masterVolumeLabel.setFont(juce::FontOptions(11.0f, juce::Font::plain));
    masterVolumeLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(masterVolumeLabel);
    masterVolumeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, "master_volume", masterVolumeSlider);

    // ----------------------------------------------------------------
    // 2. Bank Tab Buttons
    // ----------------------------------------------------------------
    const char* tabLabels[DrumEngine::NumBanks] = { "⬥ KICKS", "⬥ SNARES", "⬥ HATS", "⬥ FX / PERCS", "⬥ DEMO TRACKS" };
    for (int b = 0; b < DrumEngine::NumBanks; ++b)
    {
        bankTabs[(size_t)b].setButtonText(tabLabels[b]);
        bankTabs[(size_t)b].setClickingTogglesState(false);
        bankTabs[(size_t)b].onClick = [this, b]() { switchBank(b); };
        addAndMakeVisible(bankTabs[(size_t)b]);
    }

    // ----------------------------------------------------------------
    // 3. 40 Drum Pads (all created, only current bank visible)
    // ----------------------------------------------------------------
    for (int i = 0; i < DrumEngine::NumSlots; ++i)
    {
        drumPads[(size_t)i] = std::make_unique<DrumPadComponent>(
            i, audioProcessor.apvts,
            [this](int slot, float vel)
            {
                audioProcessor.triggerPad(slot, vel);
                if (drumPads[(size_t)slot]) drumPads[(size_t)slot]->triggerFlash(vel);
            },
            [this](int slot)
            {
                selectPad(slot);
            }
        );
        addChildComponent(drumPads[(size_t)i].get()); // hidden by default
    }

    // ----------------------------------------------------------------
    // 4. Waveform Editor
    // ----------------------------------------------------------------
    addAndMakeVisible(waveformEditor);

    // ----------------------------------------------------------------
    // 5. Per-Pad Knobs
    // ----------------------------------------------------------------
    for (int k = 0; k < NumPadKnobs; ++k)
    {
        padKnobs[(size_t)k].setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        padKnobs[(size_t)k].setTextBoxStyle(juce::Slider::TextBoxBelow, false, 55, 18);
        addAndMakeVisible(padKnobs[(size_t)k]);
        padKnobLabels[(size_t)k].setFont(juce::FontOptions(11.0f, juce::Font::plain));
        padKnobLabels[(size_t)k].setJustificationType(juce::Justification::centred);
        addAndMakeVisible(padKnobLabels[(size_t)k]);
    }

    // ----------------------------------------------------------------
    // 6. Master FX
    // ----------------------------------------------------------------
    auto setupRotary = [](juce::Slider& s, juce::Label& l, const juce::String& txt)
    {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 48, 18);
        l.setText(txt, juce::dontSendNotification);
        l.setFont(juce::FontOptions(10.0f, juce::Font::plain));
        l.setJustificationType(juce::Justification::centred);
    };
    setupRotary(transientAttackSlider,  transientAttackLabel,  "Attack Boost");
    setupRotary(transientSustainSlider, transientSustainLabel, "Sustain");
    setupRotary(monoMakerCutoffSlider,  monoMakerCutoffLabel,  "Cutoff Hz");
    setupRotary(clipperDriveSlider,     clipperDriveLabel,     "Clip Drive");
    setupRotary(clipperCeilingSlider,   clipperCeilingLabel,   "Ceiling dB");
    addAndMakeVisible(transientAttackSlider);  addAndMakeVisible(transientAttackLabel);
    addAndMakeVisible(transientSustainSlider); addAndMakeVisible(transientSustainLabel);
    addAndMakeVisible(monoMakerCutoffSlider);  addAndMakeVisible(monoMakerCutoffLabel);
    addAndMakeVisible(clipperDriveSlider);     addAndMakeVisible(clipperDriveLabel);
    addAndMakeVisible(clipperCeilingSlider);   addAndMakeVisible(clipperCeilingLabel);

    monoMakerToggle.setButtonText("Mono <120Hz");
    addAndMakeVisible(monoMakerToggle);
    clipperToggle.setButtonText("Master Clipper");
    addAndMakeVisible(clipperToggle);

    attackAttachment       = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "transient_attack",   transientAttackSlider);
    sustainAttachment      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "transient_sustain",   transientSustainSlider);
    monoToggleAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(audioProcessor.apvts, "mono_maker_enabled",  monoMakerToggle);
    monoCutoffAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "mono_maker_cutoff",   monoMakerCutoffSlider);
    clipperToggleAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(audioProcessor.apvts, "clipper_enabled",    clipperToggle);
    clipperDriveAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "clipper_drive",      clipperDriveSlider);
    clipperCeilingAttachment= std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "clipper_ceiling",    clipperCeilingSlider);

    // ----------------------------------------------------------------
    // Initial State
    // ----------------------------------------------------------------
    switchBank(0);      // Show KICKS bank first
    selectPad(0);       // Select first pad

    startTimerHz(30);
}

DrumSynthesizerAudioProcessorEditor::~DrumSynthesizerAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

// ================================================================
// Bank Switching
// ================================================================
void DrumSynthesizerAudioProcessorEditor::switchBank(int newBank)
{
    currentBank = newBank;

    // Show/hide pads for the current bank
    for (int i = 0; i < DrumEngine::NumSlots; ++i)
    {
        int bank = DrumEngine::getSlotBank(i);
        bool visible = (bank == currentBank);
        if (drumPads[(size_t)i])
            drumPads[(size_t)i]->setVisible(visible);
    }

    // Highlight active tab
    for (int b = 0; b < DrumEngine::NumBanks; ++b)
    {
        bool active = (b == currentBank);
        juce::Colour col = getBankColour(b);
        bankTabs[(size_t)b].setColour(juce::TextButton::buttonColourId,
            active ? col.withAlpha(0.85f) : juce::Colour(0xff1a202c));
        bankTabs[(size_t)b].setColour(juce::TextButton::textColourOffId,
            active ? juce::Colours::black : col.withAlpha(0.7f));
    }

    // Select first pad of new bank
    int firstSlot = currentBank * DrumEngine::SlotsPerBank;
    selectPad(firstSlot);

    resized();
}

void DrumSynthesizerAudioProcessorEditor::selectPad(int slotIndex)
{
    audioProcessor.setSelectedPadIndex(slotIndex);
    for (int i = 0; i < DrumEngine::NumSlots; ++i)
        if (drumPads[(size_t)i]) drumPads[(size_t)i]->setSelected(i == slotIndex);
    updateSelectedPadKnobs(slotIndex);
}

// ================================================================
// Timer
// ================================================================
void DrumSynthesizerAudioProcessorEditor::timerCallback()
{
    int selectedSlot = audioProcessor.getSelectedPadIndex();
    waveformEditor.updateWaveform(audioProcessor.getPadWaveformBuffer(selectedSlot),
                                  DrumEngine::getSlotName(selectedSlot));
    repaint();
}

// ================================================================
// Dynamic Knob Configuration — All 40 Slots
// ================================================================
void DrumSynthesizerAudioProcessorEditor::updateSelectedPadKnobs(int slotIndex)
{
    struct KnobConfig { juce::String paramID; juce::String labelText; };
    std::vector<KnobConfig> configs;

    switch (slotIndex)
    {
    // Bank A — KICKS
    case DrumEngine::Slot_DeepHouseKick:
        configs = {{"dk_sweep","P. Sweep"},{"dk_sweep_ms","Swp(ms)"},{"dk_click","Click Lvl"},{"dk_phase","Phase"},{"dk_decay","Decay(ms)"}};
        break;
    case DrumEngine::Slot_FestivalKick:
        configs = {{"fk_sweep","P. Sweep"},{"fk_sweep_ms","Swp(ms)"},{"fk_click","Click Lvl"},{"fk_phase","Phase"},{"fk_decay","Decay(ms)"}};
        break;
    case DrumEngine::Slot_ElectroKick:
        configs = {{"ek_sweep","P. Sweep"},{"ek_sweep_ms","Swp(ms)"},{"ek_click","Click Lvl"},{"ek_phase","Phase"},{"ek_decay","Decay(ms)"}};
        break;
    case DrumEngine::Slot_SubBoom:
        configs = {{"sub_pitch_hz","Pitch(Hz)"},{"sub_sweep","P. Sweep"},{"sub_drive","Drive"},{"sub_decay","Decay(ms)"}};
        break;
    case DrumEngine::Slot_PopKick:
        configs = {{"pk_sweep","P. Sweep"},{"pk_sweep_ms","Swp(ms)"},{"pk_click","Click Lvl"},{"pk_decay","Decay(ms)"}};
        break;
    case DrumEngine::Slot_LayeredKick:
        configs = {{"lk_sweep","P. Sweep"},{"lk_click","Click Lvl"},{"lk_decay","Kick Dec"},{"lk_sub_decay","Sub Dec"}};
        break;
    case DrumEngine::Slot_808Drop:
        configs = {{"d808_start","Start Hz"},{"d808_end","End Hz"},{"d808_pitch_dec","Pit.Dec"},{"d808_decay","Amp Dec"},{"d808_drive","Drive"}};
        break;
    case DrumEngine::Slot_ThumpKick:
        configs = {{"tk_sweep","P. Sweep"},{"tk_click","Click Lvl"},{"tk_decay","Decay(ms)"}};
        break;

    // Bank B — SNARES / CLAPS
    case DrumEngine::Slot_PopSnare:
        configs = {{"ps_pitch","Body Pitch"},{"ps_noise_cut","Noise Cut"},{"ps_noise_dec","Noise Dec"},{"ps_tone_dec","Body Dec"},{"ps_drive","Drive"}};
        break;
    case DrumEngine::Slot_FestivalSnare:
        configs = {{"fs_pitch","Body Pitch"},{"fs_noise_cut","Noise Cut"},{"fs_noise_dec","Noise Dec"},{"fs_tone_dec","Body Dec"},{"fs_drive","Drive"}};
        break;
    case DrumEngine::Slot_Rimshot:
        configs = {{"rim_pitch","Pitch Hz"},{"rim_decay","Decay(ms)"},{"rim_noise","Noise Mix"}};
        break;
    case DrumEngine::Slot_ElectroSnap:
        configs = {{"snap_cut","HPF Cutoff"},{"snap_decay","Decay(ms)"},{"snap_sharp","Sharpness"}};
        break;
    case DrumEngine::Slot_MultiClap:
        configs = {{"mc_spread","Spread(ms)"},{"mc_cutoff","Cutoff Hz"},{"mc_decay","Decay(ms)"},{"mc_drive","Drive"}};
        break;
    case DrumEngine::Slot_HandClap:
        configs = {{"hc_spread","Spread(ms)"},{"hc_cutoff","Cutoff Hz"},{"hc_decay","Decay(ms)"},{"hc_drive","Drive"}};
        break;
    case DrumEngine::Slot_HouseClap:
        configs = {{"hsc_spread","Spread(ms)"},{"hsc_cutoff","Cutoff Hz"},{"hsc_decay","Decay(ms)"},{"hsc_drive","Drive"}};
        break;
    case DrumEngine::Slot_SnareRollFX:
        configs = {{"srf_pitch","Pitch Hz"},{"srf_noise_dec","Decay(ms)"},{"srf_drive","Drive"}};
        break;

    // Bank C — HATS / CYMBALS
    case DrumEngine::Slot_ClosedHatTight:
        configs = {{"cht_pitch","Pitch Tune"},{"cht_cutoff","HPF Cut"},{"cht_decay","Decay(ms)"}};
        break;
    case DrumEngine::Slot_ClosedHatLoose:
        configs = {{"chl_pitch","Pitch Tune"},{"chl_cutoff","HPF Cut"},{"chl_decay","Decay(ms)"}};
        break;
    case DrumEngine::Slot_OpenHat:
        configs = {{"oh_pitch","Pitch Tune"},{"oh_cutoff","HPF Cut"},{"oh_decay","Decay(ms)"}};
        break;
    case DrumEngine::Slot_PedalHat:
        configs = {{"ped_pitch","Pitch Tune"},{"ped_cutoff","HPF Cut"},{"ped_decay","Decay(ms)"}};
        break;
    case DrumEngine::Slot_CrashCymbal:
        configs = {{"crash_pitch","Pitch"},{"crash_cut","HPF Cut"},{"crash_decay","Decay(ms)"}};
        break;
    case DrumEngine::Slot_RideCymbal:
        configs = {{"ride_pitch","Pitch"},{"ride_cut","HPF Cut"},{"ride_decay","Decay(ms)"}};
        break;
    case DrumEngine::Slot_CongaHi:
        configs = {{"cgh_pitch","Pitch Hz"},{"cgh_sweep","Sweep"},{"cgh_decay","Decay(ms)"},{"cgh_slap","Slap"}};
        break;
    case DrumEngine::Slot_CongaLo:
        configs = {{"cgl_pitch","Pitch Hz"},{"cgl_sweep","Sweep"},{"cgl_decay","Decay(ms)"},{"cgl_slap","Slap"}};
        break;

    // Bank D — FX / PERCS
    case DrumEngine::Slot_Cowbell:
        configs = {{"cow_pitch","Pitch Hz"},{"cow_detune","Detune Hz"},{"cow_decay","Decay(ms)"}};
        break;
    case DrumEngine::Slot_Shaker:
        configs = {{"shk_cut","HPF Cut"},{"shk_decay","Decay(ms)"},{"shk_bright","Brightness"}};
        break;
    case DrumEngine::Slot_Tambourine:
        configs = {{"tam_cut","HPF Cut"},{"tam_decay","Noise Dec"},{"tam_ring","Ring Hz"},{"tam_ring_dec","Ring Dec"}};
        break;
    case DrumEngine::Slot_TomHi:
        configs = {{"thi_pitch","Pitch Hz"},{"thi_sweep","Sweep"},{"thi_decay","Decay(ms)"},{"thi_color","Tone Color"}};
        break;
    case DrumEngine::Slot_TomLo:
        configs = {{"tlo_pitch","Pitch Hz"},{"tlo_sweep","Sweep"},{"tlo_decay","Decay(ms)"},{"tlo_color","Tone Color"}};
        break;
    case DrumEngine::Slot_SweepUp:
        configs = {{"swu_start","Start Hz"},{"swu_end","End Hz"},{"swu_dur","Duration"},{"swu_bw","Bandwidth"}};
        break;
    case DrumEngine::Slot_SweepDown:
        configs = {{"swd_start","Start Hz"},{"swd_end","End Hz"},{"swd_dur","Duration"},{"swd_bw","Bandwidth"}};
        break;
    case DrumEngine::Slot_RiserRoll:
        configs = {{"riser_sweep","Sweep Up"},{"riser_dur","Duration"}};
        break;

    // Bank E — DEMO TRACKS
    case DrumEngine::Slot_BlowKick:
        configs = {{"bk_sweep","P. Sweep"},{"bk_sweep_ms","Swp(ms)"},{"bk_click","Click Lvl"},{"bk_decay","Decay(ms)"}};
        break;
    case DrumEngine::Slot_BlowSnare:
        configs = {{"bsn_pitch","Body Pitch"},{"bsn_noise_dec","Noise Dec"},{"bsn_drive","Drive"}};
        break;
    case DrumEngine::Slot_BlowClap:
        configs = {{"bcp_spread","Spread(ms)"},{"bcp_decay","Decay(ms)"},{"bcp_drive","Drive"}};
        break;
    case DrumEngine::Slot_BlowHat:
        configs = {{"bht_pitch","Pitch Tune"},{"bht_cutoff","HPF Cut"},{"bht_decay","Decay(ms)"}};
        break;
    case DrumEngine::Slot_ZeddKick:
        configs = {{"zk_sweep","P. Sweep"},{"zk_sweep_ms","Swp(ms)"},{"zk_click","Click Lvl"},{"zk_decay","Decay(ms)"}};
        break;
    case DrumEngine::Slot_ZeddSnare:
        configs = {{"zsn_pitch","Body Pitch"},{"zsn_noise_dec","Noise Dec"},{"zsn_drive","Drive"}};
        break;
    case DrumEngine::Slot_ZeddImpact:
        configs = {{"zimp_start","Start Hz"},{"zimp_end","End Hz"},{"zimp_decay","Decay(ms)"},{"zimp_drive","Drive"}};
        break;
    case DrumEngine::Slot_ZeddRiser:
        configs = {{"zris_dur","Duration(ms)"},{"zris_bw","Bandwidth"}};
        break;

    default: break;
    }

    for (int k = 0; k < NumPadKnobs; ++k)
    {
        padKnobAttachments[(size_t)k].reset();
        if (k < (int)configs.size())
        {
            padKnobs[(size_t)k].setVisible(true);
            padKnobLabels[(size_t)k].setVisible(true);
            padKnobLabels[(size_t)k].setText(configs[(size_t)k].labelText, juce::dontSendNotification);
            padKnobAttachments[(size_t)k] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
                audioProcessor.apvts, configs[(size_t)k].paramID, padKnobs[(size_t)k]);
        }
        else
        {
            padKnobs[(size_t)k].setVisible(false);
            padKnobLabels[(size_t)k].setVisible(false);
        }
    }
}

// ================================================================
// RESIZED
// ================================================================
void DrumSynthesizerAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(14);

    // ---- Header ----
    auto headerArea = area.removeFromTop(54);
    keyComboBox.setBounds(headerArea.removeFromLeft(90).reduced(0, 10));
    auto transArea = headerArea.removeFromLeft(70);
    semitoneSlider.setBounds(transArea.removeFromTop(40));
    semitoneLabel.setBounds(transArea);
    auto masterVolArea = headerArea.removeFromRight(70);
    masterVolumeSlider.setBounds(masterVolArea.removeFromTop(40));
    masterVolumeLabel.setBounds(masterVolArea);

    area.removeFromTop(8);

    // ---- Bank Tab Bar ----
    auto tabArea = area.removeFromTop(36);
    int tabW = tabArea.getWidth() / DrumEngine::NumBanks;
    for (int b = 0; b < DrumEngine::NumBanks; ++b)
        bankTabs[(size_t)b].setBounds(tabArea.removeFromLeft(tabW).reduced(3, 2));

    area.removeFromTop(8);

    // ---- 8 Drum Pads (4x2 grid for current bank) ----
    auto padsArea = area.removeFromTop(200);
    int padWidth  = (padsArea.getWidth()  - 3 * 10) / 4;
    int padHeight = (padsArea.getHeight() - 10)     / 2;

    int bankStart = currentBank * DrumEngine::SlotsPerBank;
    for (int i = 0; i < DrumEngine::NumSlots; ++i)
    {
        if (!drumPads[(size_t)i]) continue;
        int bankIdx = i - bankStart;
        if (DrumEngine::getSlotBank(i) != currentBank)
        {
            drumPads[(size_t)i]->setBounds(0, 0, 0, 0);
            continue;
        }
        int row = bankIdx / 4;
        int col = bankIdx % 4;
        int x = padsArea.getX() + col * (padWidth + 10);
        int y = padsArea.getY() + row * (padHeight + 10);
        drumPads[(size_t)i]->setBounds(x, y, padWidth, padHeight);
    }

    area.removeFromTop(12);

    // ---- Waveform Editor ----
    auto waveformArea = area.removeFromTop(160);
    waveformEditor.setBounds(waveformArea);

    area.removeFromTop(12);

    // ---- Bottom: Pad Knobs + Master FX ----
    auto bottomArea   = area;
    auto padParamsArea = bottomArea.removeFromLeft(450);

    int knobW = 88;
    for (int k = 0; k < NumPadKnobs; ++k)
    {
        auto kArea = padParamsArea.removeFromLeft(knobW);
        padKnobs[(size_t)k].setBounds(kArea.removeFromTop(65));
        padKnobLabels[(size_t)k].setBounds(kArea.removeFromTop(20));
    }

    bottomArea.removeFromLeft(20);
    auto fxArea = bottomArea;
    int fxKnobW = 65;

    auto attArea = fxArea.removeFromLeft(fxKnobW);
    transientAttackSlider.setBounds(attArea.removeFromTop(65));
    transientAttackLabel.setBounds(attArea.removeFromTop(20));

    auto susArea = fxArea.removeFromLeft(fxKnobW);
    transientSustainSlider.setBounds(susArea.removeFromTop(65));
    transientSustainLabel.setBounds(susArea.removeFromTop(20));

    auto monoArea = fxArea.removeFromLeft(95);
    monoMakerToggle.setBounds(monoArea.removeFromTop(25));
    monoMakerCutoffSlider.setBounds(monoArea.removeFromTop(45));
    monoMakerCutoffLabel.setBounds(monoArea.removeFromTop(20));

    auto clipArea = fxArea.removeFromLeft(120);
    clipperToggle.setBounds(clipArea.removeFromTop(25));
    auto clipKnobs = clipArea.removeFromTop(50);
    clipperDriveSlider.setBounds(clipKnobs.removeFromLeft(55));
    clipperCeilingSlider.setBounds(clipKnobs.removeFromRight(55));
    clipperDriveLabel.setBounds(fxArea.removeFromLeft(55).removeFromTop(20));
    clipperCeilingLabel.setBounds(fxArea.removeFromLeft(55).removeFromTop(20));
}

// ================================================================
// PAINT
// ================================================================
void DrumSynthesizerAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.setColour(CustomLookandFeel::darkBackground);
    g.fillAll();

    // Header bar
    auto headerBounds = getLocalBounds().removeFromTop(68).toFloat();
    g.setColour(CustomLookandFeel::panelBackground);
    g.fillRect(headerBounds);
    g.setColour(juce::Colour(0xff222936));
    g.drawHorizontalLine(68, 0.0f, (float)getWidth());

    // Title
    g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
    g.setColour(CustomLookandFeel::accentCyan);
    g.drawText("DRUM SYNTHESIZER VST3", 20, 16, 320, 30, juce::Justification::left, true);

    // Bank indicator subtitle
    juce::Colour bankCol = getBankColour(currentBank);
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.setColour(bankCol);
    g.drawText(juce::String("BANK: ") + DrumEngine::getBankName(currentBank),
               20, 44, 300, 14, juce::Justification::left, true);

    // Meters
    float clipperGR = audioProcessor.getClipperGainReductionDb();
    float outPeak   = audioProcessor.getOutputPeakLevel();
    float meterX = (float)getWidth() - 320.0f;
    float meterY = 16.0f, meterW = 120.0f, meterH = 14.0f;

    g.setFont(juce::FontOptions(10.0f, juce::Font::plain));
    g.setColour(CustomLookandFeel::textMuted);
    g.drawText("OUT PEAK", (int)meterX - 60, (int)meterY, 55, 14, juce::Justification::right);
    g.setColour(juce::Colour(0xff1a202c));
    g.fillRect(meterX, meterY, meterW, meterH);
    float peakNorm = juce::jlimit(0.0f, 1.0f, outPeak);
    g.setColour(peakNorm > 0.95f ? CustomLookandFeel::accentOrange : CustomLookandFeel::accentCyan);
    g.fillRect(meterX, meterY, meterW * peakNorm, meterH);
    g.setColour(juce::Colour(0xff3a4659));
    g.drawRect(meterX, meterY, meterW, meterH, 1.0f);

    float grY = meterY + 20.0f;
    g.setColour(CustomLookandFeel::textMuted);
    g.drawText("CLIP GR", (int)meterX - 60, (int)grY, 55, 14, juce::Justification::right);
    g.setColour(juce::Colour(0xff1a202c));
    g.fillRect(meterX, grY, meterW, meterH);
    float grNorm = juce::jlimit(0.0f, 1.0f, clipperGR / 12.0f);
    g.setColour(CustomLookandFeel::accentGold);
    g.fillRect(meterX, grY, meterW * grNorm, meterH);
    g.setColour(juce::Colour(0xff3a4659));
    g.drawRect(meterX, grY, meterW, meterH, 1.0f);

    // Bottom panel
    auto bottomArea = getLocalBounds().removeFromBottom(150).toFloat();
    g.setColour(CustomLookandFeel::panelBackground);
    g.fillRoundedRectangle(bottomArea.reduced(14.0f, 0.0f), 6.0f);

    g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    g.setColour(bankCol);
    g.drawText("SLOT PARAMETERS", 24, (int)bottomArea.getY() + 6, 200, 16, juce::Justification::left);

    g.setColour(CustomLookandFeel::accentGold);
    g.drawText("MASTER BUS DSP CHAIN", 480, (int)bottomArea.getY() + 6, 220, 16, juce::Justification::left);

    // Bank tab label stripe
    float tabY = 68.0f + 8.0f;
    float tabH = 36.0f;
    g.setColour(bankCol.withAlpha(0.08f));
    g.fillRect(0.0f, tabY, (float)getWidth(), tabH);
}
