#pragma once

#include <JuceHeader.h>
#include <array>
#include <vector>

//==============================================================================
/**
 * SmartDelaySync - Audio Processor
 *
 * Plugin di utilità che legge il BPM dal DAW host, calcola i tempi
 * di delay sincronizzati e offre un'analisi base della tonalità.
 */
class SmartDelaySyncAudioProcessor : public juce::AudioProcessor
{
public:
    //==========================================================================
    SmartDelaySyncAudioProcessor();
    ~SmartDelaySyncAudioProcessor() override;

    //==========================================================================
    // Struttura per un singolo valore di delay calcolato
    struct DelayValue
    {
        juce::String name;      // Es. "1/4", "1/8T", "1/2D"
        double       ms;        // Valore in millisecondi
        float        multiplier;// Moltiplicatore rispetto a 1 beat (60000/BPM)
        bool         isDotted;
        bool         isTriplet;
    };

    //==========================================================================
    // AudioProcessor interface
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool   acceptsMidi()  const override { return false; }
    bool   producesMidi() const override { return false; }
    bool   isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int  getNumPrograms()    override { return 1; }
    int  getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==========================================================================
    // BPM & Sync
    double getCurrentBPM()  const { return currentBPM.load(); }
    bool   isHostPlaying()  const { return hostIsPlaying.load(); }

    // Calcola tutti i valori di delay per il BPM corrente
    std::vector<DelayValue> calculateDelayValues (double bpm) const;

    //==========================================================================
    // Key Detection
    // Avvia l'analisi sulla finestra audio accumulata
    void requestKeyDetection();
    juce::String getDetectedKey() const { return detectedKey; }
    bool isDetectingKey() const { return detectingKey.load(); }

private:
    //==========================================================================
    // BPM tracking
    std::atomic<double> currentBPM   { 120.0 };
    std::atomic<bool>   hostIsPlaying{ false };

    //==========================================================================
    // Key detection
    std::atomic<bool> detectingKey  { false };
    std::atomic<bool> keyRequested  { false };

    juce::String detectedKey        { "—" };
    double       currentSampleRate  { 44100.0 };

    // Buffer circolare per accumulare audio per la key detection
    static constexpr int KEY_BUFFER_SECONDS = 4;
    juce::AudioBuffer<float> keyAnalysisBuffer;
    int keyBufferWritePos { 0 };
    int keyBufferSize     { 0 };

    // Esegue la key detection sul buffer accumulato
    void performKeyDetection();

    // Nomi delle note cromatiche (con diesis)
    static constexpr const char* NOTE_NAMES[12] = {
        "C", "C#", "D", "D#", "E", "F",
        "F#", "G", "G#", "A", "A#", "B"
    };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SmartDelaySyncAudioProcessor)
};
