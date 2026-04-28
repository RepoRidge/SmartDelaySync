#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
// ---- DelayRow ---------------------------------------------------------------
//==============================================================================

SmartDelaySyncAudioProcessorEditor::DelayRow::DelayRow (
    SmartDelaySyncAudioProcessorEditor& owner,
    const SmartDelaySyncAudioProcessor::DelayValue& dv)
    : ownerEditor (owner), delayVal (dv)
{
    setRepaintsOnMouseActivity (true);
}

void SmartDelaySyncAudioProcessorEditor::DelayRow::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds();

    // ---- Sfondo riga --------------------------------------------------------
    juce::Colour bgBase = juce::Colour (Theme::BG_SURFACE);

    if (copiedAlpha > 0.0f)
    {
        // Tinta verde "copiato" che sfuma via
        auto copiedCol = juce::Colour (Theme::ROW_SELECTED)
                             .interpolatedWith (juce::Colour (0xFF1A2A1E), 1.0f - copiedAlpha);
        g.setColour (copiedCol);
    }
    else if (isHovered)
    {
        g.setColour (juce::Colour (Theme::ROW_HOVER));
    }
    else
    {
        g.setColour (bgBase);
    }
    g.fillRect (bounds);

    // ---- Linea di separazione inferiore ------------------------------------
    g.setColour (juce::Colour (Theme::DIVIDER));
    g.fillRect (bounds.getX() + 16, bounds.getBottom() - 1,
                bounds.getWidth() - 32, 1);

    // ---- Indicatore colorato a sinistra ------------------------------------
    juce::Colour pillColor;
    if (delayVal.isTriplet)
        pillColor = juce::Colour (Theme::ACCENT_BLUE);
    else if (delayVal.isDotted)
        pillColor = juce::Colour (0xFFA07BD9); // viola più chiaro
    else
        pillColor = juce::Colour (Theme::ACCENT_PRIMARY);

    if (copiedAlpha > 0.0f)
        pillColor = juce::Colour (Theme::SUCCESS);

    g.setColour (pillColor.withAlpha (isHovered ? 1.0f : 0.7f));
    g.fillRoundedRectangle (bounds.getX() + 8.0f,
                             bounds.getCentreY() - 10.0f,
                             3.0f, 20.0f, 1.5f);

    // ---- Nome divisione (es. "1/4", "1/8T") --------------------------------
    juce::Font nameFont (juce::Font::getDefaultMonospacedFontName(), 13.0f,
                         juce::Font::bold);
    g.setFont (nameFont);

    bool highlighted = isHovered || copiedAlpha > 0.0f;
    g.setColour (highlighted
                     ? juce::Colour (Theme::TEXT_PRIMARY)
                     : juce::Colour (Theme::TEXT_SECONDARY));

    auto nameRect = bounds.removeFromLeft (90).reduced (16, 0);
    g.drawText (delayVal.name, nameRect, juce::Justification::centredLeft);

    // ---- Valore ms ---------------------------------------------------------
    juce::Font msFont (juce::Font::getDefaultMonospacedFontName(), 15.0f,
                       highlighted ? juce::Font::bold : juce::Font::plain);
    g.setFont (msFont);

    juce::String msStr;
    if (delayVal.ms >= 1000.0)
        msStr = juce::String (delayVal.ms / 1000.0, 3) + " s";
    else
        msStr = juce::String (static_cast<int>(std::round (delayVal.ms))) + " ms";

    juce::Colour msColor = highlighted
                               ? (copiedAlpha > 0.0f
                                      ? juce::Colour (Theme::SUCCESS)
                                      : juce::Colour (Theme::TEXT_PRIMARY))
                               : juce::Colour (Theme::TEXT_PRIMARY).withAlpha (0.85f);
    g.setColour (msColor);

    // Il valore ms occupa lo spazio centrale/destro
    auto msRect = getLocalBounds().withTrimmedLeft (90).withTrimmedRight (48);
    g.drawText (msStr, msRect, juce::Justification::centredLeft);

    // ---- Icona copia / feedback -------------------------------------------
    auto iconRect = getLocalBounds().removeFromRight (48).reduced (12, 12);

    if (copiedAlpha > 0.0f)
    {
        // Checkmark verde
        g.setColour (juce::Colour (Theme::SUCCESS).withAlpha (copiedAlpha));
        juce::Path tick;
        float cx = iconRect.getCentreX(), cy = iconRect.getCentreY();
        tick.startNewSubPath (cx - 6, cy);
        tick.lineTo (cx - 2, cy + 5);
        tick.lineTo (cx + 7, cy - 6);
        g.strokePath (tick, juce::PathStrokeType (2.0f,
                           juce::PathStrokeType::curved,
                           juce::PathStrokeType::rounded));
    }
    else if (isHovered)
    {
        // Icona clipboard
        g.setColour (juce::Colour (Theme::ACCENT_PRIMARY).withAlpha (0.7f));
        float cx = iconRect.getCentreX(), cy = iconRect.getCentreY();
        float bw = 10.0f, bh = 12.0f;
        g.drawRoundedRectangle (cx - bw / 2, cy - bh / 2 + 1,
                                bw, bh, 1.5f, 1.3f);
        g.fillRoundedRectangle (cx - 4, cy - bh / 2 - 1, 8, 4, 1.5f);
    }
}

void SmartDelaySyncAudioProcessorEditor::DelayRow::mouseEnter (const juce::MouseEvent&)
{
    isHovered = true;
    repaint();
}

void SmartDelaySyncAudioProcessorEditor::DelayRow::mouseExit (const juce::MouseEvent&)
{
    isHovered = false;
    repaint();
}

void SmartDelaySyncAudioProcessorEditor::DelayRow::mouseDown (const juce::MouseEvent&)
{
    ownerEditor.copyToClipboard (delayVal, this);
    triggerCopyFeedback();
}

void SmartDelaySyncAudioProcessorEditor::DelayRow::updateValue (
    const SmartDelaySyncAudioProcessor::DelayValue& dv)
{
    delayVal = dv;
    repaint();
}

void SmartDelaySyncAudioProcessorEditor::DelayRow::triggerCopyFeedback()
{
    copiedAlpha = 1.0f;
    repaint();
}

void SmartDelaySyncAudioProcessorEditor::DelayRow::tickCopyFade (float deltaAlpha)
{
    if (copiedAlpha > 0.0f)
    {
        copiedAlpha = juce::jmax (0.0f, copiedAlpha - deltaAlpha);
        repaint();
    }
}

//==============================================================================
// ---- Editor -----------------------------------------------------------------
//==============================================================================

SmartDelaySyncAudioProcessorEditor::SmartDelaySyncAudioProcessorEditor (
    SmartDelaySyncAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setSize (PLUGIN_WIDTH, PLUGIN_HEIGHT);

    // ---- Detect Key Button -------------------------------------------------
    detectKeyButton.setButtonText ("DETECT KEY");
    detectKeyButton.setColour (juce::TextButton::buttonColourId,
                                juce::Colour (Theme::BG_ELEVATED));
    detectKeyButton.setColour (juce::TextButton::buttonOnColourId,
                                juce::Colour (Theme::ACCENT_PRIMARY));
    detectKeyButton.setColour (juce::TextButton::textColourOffId,
                                juce::Colour (Theme::ACCENT_PRIMARY));
    detectKeyButton.setColour (juce::TextButton::textColourOnId,
                                juce::Colour (Theme::TEXT_PRIMARY));
    detectKeyButton.onClick = [this]()
    {
        if (!isDetecting)
        {
            isDetecting = true;
            detectedKey = "...";
            audioProcessor.requestKeyDetection();
            repaint();
        }
    };
    addAndMakeVisible (detectKeyButton);

    // ---- Viewport per le righe delay ---------------------------------------
    delayViewport.setScrollBarsShown (true, false);
    delayViewport.setViewedComponent (&delayContainer, false);
    delayViewport.getVerticalScrollBar().setColour (
        juce::ScrollBar::thumbColourId,
        juce::Colour (Theme::ACCENT_PRIMARY).withAlpha (0.4f));
    addAndMakeVisible (delayViewport);

    // Costruisce le righe iniziali
    rebuildDelayRows();

    // Aggiorna ogni ~40ms (25 fps) - leggero abbastanza per un utility plugin
    startTimerHz (25);
}

SmartDelaySyncAudioProcessorEditor::~SmartDelaySyncAudioProcessorEditor()
{
    stopTimer();
}

//==============================================================================
void SmartDelaySyncAudioProcessorEditor::timerCallback()
{
    const double bpm = audioProcessor.getCurrentBPM();

    // Aggiorna le righe se il BPM è cambiato significativamente
    if (std::abs (bpm - lastBPM) > 0.01)
    {
        lastBPM = bpm;
        auto values = audioProcessor.calculateDelayValues (bpm);

        for (size_t i = 0; i < delayRows.size() && i < values.size(); ++i)
            delayRows[i]->updateValue (values[i]);

        repaint(); // aggiorna la card BPM
    }

    // Aggiorna stato detecting
    bool nowDetecting = audioProcessor.isDetectingKey();
    if (isDetecting && !nowDetecting)
        isDetecting = false;

    // Tick fade animazioni "copiato" su tutte le righe
    constexpr float FADE_STEP = 0.04f; // ~1.6 secondi a 25fps
    for (auto& row : delayRows)
        row->tickCopyFade (FADE_STEP);

    // Fade del feedback globale
    if (copiedFeedbackAlpha > 0.0f)
    {
        copiedFeedbackAlpha = juce::jmax (0.0f, copiedFeedbackAlpha - 0.04f);
        repaint();
    }
}

//==============================================================================
void SmartDelaySyncAudioProcessorEditor::paint (juce::Graphics& g)
{
    // ---- Sfondo principale -------------------------------------------------
    g.fillAll (juce::Colour (Theme::BG_DARK));

    // ---- Header ------------------------------------------------------------
    auto bounds = getLocalBounds();
    auto headerBounds = bounds.removeFromTop (HEADER_HEIGHT);
    paintHeader (g, headerBounds);

    // ---- Titolo lista -------------------------------------------------------
    auto listTitleBounds = bounds.removeFromTop (32);
    g.setColour (juce::Colour (Theme::DIVIDER));
    g.fillRect (listTitleBounds.getX(), listTitleBounds.getBottom() - 1,
                listTitleBounds.getWidth(), 1);

    g.setFont (juce::Font (juce::Font::getDefaultSansSerifFontName(), 10.0f,
                           juce::Font::plain));
    g.setColour (juce::Colour (Theme::TEXT_MUTED));

    auto leftTitle = listTitleBounds.removeFromLeft (90).reduced (16, 0);
    g.drawText ("DIVISION", leftTitle, juce::Justification::centredLeft);

    auto midTitle = listTitleBounds.withTrimmedRight (48);
    g.drawText ("DELAY TIME  (click to copy)", midTitle, juce::Justification::centredLeft);

    // ---- Feedback globale "Copiato!" ----------------------------------------
    if (copiedFeedbackAlpha > 0.0f)
    {
        g.setColour (juce::Colour (Theme::SUCCESS).withAlpha (copiedFeedbackAlpha));
        g.setFont (juce::Font (juce::Font::getDefaultSansSerifFontName(), 11.0f,
                               juce::Font::bold));
        g.drawText ("✓ " + copiedFeedbackText + " copiato negli appunti",
                    getLocalBounds().removeFromBottom (28).reduced (16, 0),
                    juce::Justification::centredRight);
    }
}

//==============================================================================
void SmartDelaySyncAudioProcessorEditor::paintHeader (juce::Graphics& g,
                                                        juce::Rectangle<int> bounds)
{
    // Sfondo header leggermente più chiaro
    g.setColour (juce::Colour (Theme::BG_ELEVATED));
    g.fillRect (bounds);

    // Linea accent sotto
    g.setColour (juce::Colour (Theme::ACCENT_PRIMARY).withAlpha (0.6f));
    g.fillRect (bounds.getX(), bounds.getBottom() - 2, bounds.getWidth(), 2);

    // ---- Logo / Titolo -------------------------------------------------------
    auto topBar = bounds.removeFromTop (36);

    // Dot accent
    g.setColour (juce::Colour (Theme::ACCENT_PRIMARY));
    g.fillEllipse (topBar.getX() + 14.0f, topBar.getCentreY() - 4.0f, 8.0f, 8.0f);

    g.setFont (juce::Font (juce::Font::getDefaultSansSerifFontName(), 13.0f,
                           juce::Font::bold));
    g.setColour (juce::Colour (Theme::TEXT_PRIMARY));
    g.drawText ("SMART DELAY SYNC",
                topBar.withTrimmedLeft (32).reduced (0, 0),
                juce::Justification::centredLeft);

    // Versione
    g.setFont (juce::Font (juce::Font::getDefaultSansSerifFontName(), 10.0f, 0));
    g.setColour (juce::Colour (Theme::TEXT_MUTED));
    g.drawText ("v1.0", topBar.withTrimmedRight (12), juce::Justification::centredRight);

    // ---- Cards BPM & KEY ----------------------------------------------------
    auto cardsArea = bounds.reduced (12, 8);
    auto bpmArea   = cardsArea.removeFromLeft (cardsArea.getWidth() / 2 - 6);
    cardsArea.removeFromLeft (12); // gap
    auto keyArea   = cardsArea;

    paintBpmCard (g, bpmArea, audioProcessor.getCurrentBPM());
    paintKeyCard (g, keyArea, detectedKey);
}

//==============================================================================
void SmartDelaySyncAudioProcessorEditor::paintBpmCard (juce::Graphics& g,
                                                         juce::Rectangle<int> bounds,
                                                         double bpm)
{
    // Card background
    g.setColour (juce::Colour (Theme::BG_SURFACE));
    g.fillRoundedRectangle (bounds.toFloat(), 8.0f);

    // Bordo accent sottile
    g.setColour (juce::Colour (Theme::ACCENT_PRIMARY).withAlpha (0.25f));
    g.drawRoundedRectangle (bounds.toFloat().reduced (0.5f), 8.0f, 1.0f);

    // Label
    g.setFont (juce::Font (juce::Font::getDefaultSansSerifFontName(), 9.5f,
                           juce::Font::bold));
    g.setColour (juce::Colour (Theme::ACCENT_PRIMARY));
    auto labelRect = bounds.removeFromTop (22).reduced (10, 0);
    g.drawText ("BPM", labelRect, juce::Justification::bottomLeft);

    // Valore BPM grande
    g.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 32.0f,
                           juce::Font::bold));
    g.setColour (juce::Colour (Theme::TEXT_PRIMARY));

    juce::String bpmStr = juce::String (static_cast<int>(std::round (bpm)));
    g.drawText (bpmStr, bounds.reduced (8, 4), juce::Justification::centredLeft);

    // Indicatore "LIVE"
    bool playing = audioProcessor.isHostPlaying();
    float dotX   = bounds.getRight() - 22.0f;
    float dotY   = bounds.getY() + 6.0f;

    g.setColour (playing
                     ? juce::Colour (Theme::SUCCESS)
                     : juce::Colour (Theme::TEXT_MUTED));
    g.fillEllipse (dotX, dotY, 7.0f, 7.0f);

    g.setFont (juce::Font (juce::Font::getDefaultSansSerifFontName(), 8.0f, 0));
    g.drawText (playing ? "PLAY" : "STOP",
                static_cast<int>(dotX) - 24, static_cast<int>(dotY) - 2, 22, 12,
                juce::Justification::centredRight);
}

//==============================================================================
void SmartDelaySyncAudioProcessorEditor::paintKeyCard (juce::Graphics& g,
                                                         juce::Rectangle<int> bounds,
                                                         const juce::String& key)
{
    // Card background
    g.setColour (juce::Colour (Theme::BG_SURFACE));
    g.fillRoundedRectangle (bounds.toFloat(), 8.0f);

    g.setColour (juce::Colour (Theme::ACCENT_BLUE).withAlpha (0.25f));
    g.drawRoundedRectangle (bounds.toFloat().reduced (0.5f), 8.0f, 1.0f);

    // Label
    g.setFont (juce::Font (juce::Font::getDefaultSansSerifFontName(), 9.5f,
                           juce::Font::bold));
    g.setColour (juce::Colour (Theme::ACCENT_BLUE));
    auto labelRect = bounds.removeFromTop (22).reduced (10, 0);
    g.drawText ("KEY", labelRect, juce::Justification::bottomLeft);

    // Valore key (o "..." se sta analizzando)
    g.setFont (juce::Font (juce::Font::getDefaultSansSerifFontName(), 20.0f,
                           juce::Font::bold));
    g.setColour (isDetecting
                     ? juce::Colour (Theme::TEXT_MUTED)
                     : juce::Colour (Theme::TEXT_PRIMARY));
    g.drawText (key, bounds.reduced (8, 4).removeFromTop (36),
                juce::Justification::centredLeft);
}

//==============================================================================
void SmartDelaySyncAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds();
    bounds.removeFromTop (HEADER_HEIGHT); // header
    bounds.removeFromTop (32);            // titolo lista

    // Lascia spazio per il feedback in basso
    bounds.removeFromBottom (28);

    // Posiziona il viewport
    delayViewport.setBounds (bounds);

    // Ridimensiona il container interno
    int totalRows = static_cast<int>(delayRows.size());
    delayContainer.setSize (bounds.getWidth(), totalRows * ROW_HEIGHT);

    // Posiziona ogni riga
    for (int i = 0; i < totalRows; ++i)
        delayRows[i]->setBounds (0, i * ROW_HEIGHT,
                                  bounds.getWidth(), ROW_HEIGHT);

    // Bottone detect key — viene posizionato dentro la card KEY
    // (lo facciamo semplice: sotto la card key nell'header)
    int headerBottom = HEADER_HEIGHT;
    detectKeyButton.setBounds (PLUGIN_WIDTH / 2 + 6,
                                headerBottom - 28,
                                PLUGIN_WIDTH / 2 - 18, 20);
}

//==============================================================================
void SmartDelaySyncAudioProcessorEditor::rebuildDelayRows()
{
    // Rimuove le righe precedenti
    for (auto& row : delayRows)
        delayContainer.removeChildComponent (row.get());
    delayRows.clear();

    // Calcola i valori
    auto values = audioProcessor.calculateDelayValues (audioProcessor.getCurrentBPM());

    for (auto& dv : values)
    {
        auto row = std::make_unique<DelayRow> (*this, dv);
        delayContainer.addAndMakeVisible (row.get());
        delayRows.push_back (std::move (row));
    }

    // Triggera il layout
    resized();
}

//==============================================================================
void SmartDelaySyncAudioProcessorEditor::copyToClipboard (
    const SmartDelaySyncAudioProcessor::DelayValue& dv,
    DelayRow* /*sourceRow*/)
{
    juce::String msStr;
    if (dv.ms >= 1000.0)
        msStr = juce::String (dv.ms / 1000.0, 3);
    else
        msStr = juce::String (static_cast<int>(std::round (dv.ms)));

    juce::SystemClipboard::copyTextToClipboard (msStr);

    // Feedback globale
    copiedFeedbackText  = dv.name + " = " + msStr
                          + (dv.ms >= 1000.0 ? " s" : " ms");
    copiedFeedbackAlpha = 1.0f;
    repaint();
}

//==============================================================================
void SmartDelaySyncAudioProcessorEditor::onKeyDetected (const juce::String& key)
{
    detectedKey  = key;
    isDetecting  = false;
    repaint();
}
