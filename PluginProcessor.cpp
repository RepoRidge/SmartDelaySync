#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
SmartDelaySyncAudioProcessor::SmartDelaySyncAudioProcessor()
    : AudioProcessor (BusesProperties()
                      .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
}

SmartDelaySyncAudioProcessor::~SmartDelaySyncAudioProcessor() {}

//==============================================================================
void SmartDelaySyncAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;

    // Alloca il buffer per la key detection (4 secondi stereo -> usiamo mono)
    keyBufferSize = static_cast<int>(sampleRate * KEY_BUFFER_SECONDS);
    keyAnalysisBuffer.setSize (1, keyBufferSize);
    keyAnalysisBuffer.clear();
    keyBufferWritePos = 0;
}

void SmartDelaySyncAudioProcessor::releaseResources() {}

//==============================================================================
void SmartDelaySyncAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                                  juce::MidiBuffer& /*midiMessages*/)
{
    juce::ScopedNoDenormals noDenormals;

    // ---- 1. Legge BPM e stato play dal host --------------------------------
    if (auto* playHead = getPlayHead())
    {
        juce::AudioPlayHead::CurrentPositionInfo posInfo;
        if (playHead->getCurrentPosition (posInfo))
        {
            // Aggiorna BPM solo se è un valore valido (> 20 BPM)
            if (posInfo.bpm > 20.0)
                currentBPM.store (posInfo.bpm);

            hostIsPlaying.store (posInfo.isPlaying);
        }
    }

    // ---- 2. Accumula audio mono per la key detection ----------------------
    if (buffer.getNumSamples() > 0 && keyBufferSize > 0)
    {
        // Mixa i canali disponibili in mono
        auto* keyWritePtr = keyAnalysisBuffer.getWritePointer (0);
        const int numChannels = juce::jmin (buffer.getNumChannels(), 2);
        const int numSamples  = buffer.getNumSamples();

        for (int s = 0; s < numSamples; ++s)
        {
            float monoSample = 0.0f;
            for (int ch = 0; ch < numChannels; ++ch)
                monoSample += buffer.getReadPointer (ch)[s];
            monoSample /= static_cast<float>(numChannels);

            keyWritePtr[keyBufferWritePos] = monoSample;
            keyBufferWritePos = (keyBufferWritePos + 1) % keyBufferSize;
        }
    }

    // ---- 3. Esegui key detection se richiesta -----------------------------
    if (keyRequested.exchange (false))
    {
        detectingKey.store (true);
        performKeyDetection();
        detectingKey.store (false);
    }

    // ---- 4. Pass-through audio (il plugin è un utility, non processa) -----
    // L'audio passa invariato — non applicare gain o effetti.
    // (I canali di output vengono copiati automaticamente dall'input
    //  grazie alla configurazione Buses sopra.)
}

//==============================================================================
void SmartDelaySyncAudioProcessor::requestKeyDetection()
{
    keyRequested.store (true);
}

//==============================================================================
// Calcola tutti i delay sincronizzati al BPM
std::vector<SmartDelaySyncAudioProcessor::DelayValue>
SmartDelaySyncAudioProcessor::calculateDelayValues (double bpm) const
{
    if (bpm < 1.0) bpm = 120.0; // Fallback sicuro

    const double beatMs = 60000.0 / bpm; // 1 beat in ms

    // Definisce le suddivisioni ritmiche: { nome_base, moltiplicatore }
    struct Division { const char* name; float mult; };

    static const Division divisions[] = {
        { "1/1",  4.0f  },
        { "1/2",  2.0f  },
        { "1/4",  1.0f  },
        { "1/8",  0.5f  },
        { "1/16", 0.25f },
        { "1/32", 0.125f}
    };

    std::vector<DelayValue> result;
    result.reserve (24);

    for (auto& div : divisions)
    {
        // Normale
        {
            DelayValue dv;
            dv.name       = div.name;
            dv.multiplier = div.mult;
            dv.isDotted   = false;
            dv.isTriplet  = false;
            dv.ms         = beatMs * div.mult;
            result.push_back (dv);
        }

        // Dotted (valore * 1.5)
        {
            DelayValue dv;
            dv.name       = juce::String(div.name) + "D";
            dv.multiplier = div.mult * 1.5f;
            dv.isDotted   = true;
            dv.isTriplet  = false;
            dv.ms         = beatMs * div.mult * 1.5;
            result.push_back (dv);
        }

        // Triplet (valore * 2/3)
        {
            DelayValue dv;
            dv.name       = juce::String(div.name) + "T";
            dv.multiplier = div.mult * (2.0f / 3.0f);
            dv.isDotted   = false;
            dv.isTriplet  = true;
            dv.ms         = beatMs * div.mult * (2.0 / 3.0);
            result.push_back (dv);
        }
    }

    return result;
}

//==============================================================================
// Key Detection — basata su Krumhansl-Schmuckler semplificato con FFT
void SmartDelaySyncAudioProcessor::performKeyDetection()
{
    // Copia il buffer di analisi in un array lineare (de-circolarizza)
    const int N = keyBufferSize;
    juce::AudioBuffer<float> linearBuf (1, N);
    auto* src   = keyAnalysisBuffer.getReadPointer (0);
    auto* dst   = linearBuf.getWritePointer (0);

    // Copia dalla posizione corrente (più vecchio) in avanti
    const int startPos = keyBufferWritePos;
    for (int i = 0; i < N; ++i)
        dst[i] = src[(startPos + i) % N];

    // Applica una finestra di Hann per ridurre le perdite spettrali
    for (int i = 0; i < N; ++i)
    {
        float w = 0.5f * (1.0f - std::cos (2.0f * juce::MathConstants<float>::pi * i / (N - 1)));
        dst[i] *= w;
    }

    // --- FFT per calcolare lo spettro di potenza ---
    // Usiamo la dimensione FFT più grande <= N che sia potenza di 2
    int fftOrder = 0;
    int fftSize  = 1;
    while (fftSize * 2 <= N) { fftSize *= 2; ++fftOrder; }

    juce::dsp::FFT fft (fftOrder);

    // Buffer FFT (complesso = 2 * fftSize)
    std::vector<float> fftData (fftSize * 2, 0.0f);
    const int copyLen = juce::jmin (fftSize, N);
    for (int i = 0; i < copyLen; ++i)
        fftData[i] = dst[i];

    fft.performFrequencyOnlyForwardTransform (fftData.data());

    // --- Mappa l'energia dello spettro su 12 classi di pitch (chroma) ---
    // Frequenza del bin i: freq = i * sampleRate / fftSize
    double chromaEnergy[12] = {};

    // Considera solo le frequenze musicalmente rilevanti (C2=65Hz .. C7=2093Hz)
    const double freqMin  = 65.0;
    const double freqMax  = 2100.0;
    const int    binMin   = static_cast<int>(freqMin * fftSize / currentSampleRate);
    const int    binMax   = static_cast<int>(freqMax * fftSize / currentSampleRate);

    for (int bin = binMin; bin <= juce::jmin (binMax, fftSize / 2); ++bin)
    {
        double freq = static_cast<double>(bin) * currentSampleRate / fftSize;
        double energy = static_cast<double>(fftData[bin]);

        // Converti la frequenza in classe di pitch (0=C, 1=C#, ...)
        // formula: pitch_class = round(12 * log2(freq / C0)) mod 12
        // C0 = 16.3516 Hz
        double pitchFloat = 12.0 * std::log2 (freq / 16.3516);
        int    pitchClass = static_cast<int>(std::round (pitchFloat)) % 12;
        if (pitchClass < 0) pitchClass += 12;

        chromaEnergy[pitchClass] += energy;
    }

    // --- Profilo di Krumhansl-Schmuckler per tonalità maggiore e minore ---
    // Questi valori sono stati sperimentalmente validati in letteratura musicologica
    static const double majorProfile[12] = {
        6.35, 2.23, 3.48, 2.33, 4.38, 4.09,
        2.52, 5.19, 2.39, 3.66, 2.29, 2.88
    };
    static const double minorProfile[12] = {
        6.33, 2.68, 3.52, 5.38, 2.60, 3.53,
        2.54, 4.75, 3.98, 2.69, 3.34, 3.17
    };

    // Calcola la correlazione tra il chroma e ogni possibile tonalità (24 in totale)
    double bestCorr  = -1.0e9;
    int    bestKey   = 0;
    bool   bestMajor = true;

    for (int root = 0; root < 12; ++root)
    {
        // Maggiore
        double corrMaj = 0.0;
        for (int pc = 0; pc < 12; ++pc)
            corrMaj += chromaEnergy[pc] * majorProfile[(pc - root + 12) % 12];

        // Minore
        double corrMin = 0.0;
        for (int pc = 0; pc < 12; ++pc)
            corrMin += chromaEnergy[pc] * minorProfile[(pc - root + 12) % 12];

        if (corrMaj > bestCorr) { bestCorr = corrMaj; bestKey = root; bestMajor = true;  }
        if (corrMin > bestCorr) { bestCorr = corrMin; bestKey = root; bestMajor = false; }
    }

    // Compone la stringa risultato
    juce::String result = NOTE_NAMES[bestKey];
    result += bestMajor ? " Maj" : " Min";

    // Aggiorna sul message thread per sicurezza
    juce::MessageManager::callAsync ([this, result]()
    {
        detectedKey = result;
        // Notifica l'editor se esiste
        if (auto* ed = dynamic_cast<SmartDelaySyncAudioProcessorEditor*> (getActiveEditor()))
            ed->onKeyDetected (result);
    });
}

//==============================================================================
juce::AudioProcessorEditor* SmartDelaySyncAudioProcessor::createEditor()
{
    return new SmartDelaySyncAudioProcessorEditor (*this);
}

//==============================================================================
void SmartDelaySyncAudioProcessor::getStateInformation (juce::MemoryBlock& /*destData*/) {}
void SmartDelaySyncAudioProcessor::setStateInformation (const void* /*data*/, int /*sizeInBytes*/) {}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SmartDelaySyncAudioProcessor();
}
