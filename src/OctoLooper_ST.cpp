#include "plugin.hpp"
#include "OctoLooperLayout.hpp"
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <memory>
#include <new>

// ============================================================================
// Constantes globales du module (dimensionnées pour le 4ms MetaModule)
// ============================================================================
static constexpr int   NUM_TRACKS          = 8;       // Nombre de canaux indépendants (CV ou Audio)
static constexpr int   NUM_STEREO_TRACKS   = 4;       // Les NUM_STEREO_TRACKS premiers canaux peuvent être stéréo (2 In / 2 Out)

// Durée maximale d'enregistrement par piste (s).
// RAM totale = (NUM_TRACKS + NUM_STEREO_TRACKS) x durée x 48000 x 2 octets (un canal stéréo = 2 buffers) :
//    30 s -> ~35 Mo |  60 s -> ~69 Mo | 120 s -> ~138 Mo | 180 s -> ~207 Mo
// Le MetaModule dispose de 512 Mo de RAM au total (partagée avec le firmware, les autres
// plugins et le patch) : rester prudent et tester sur le hardware avant d'augmenter.
#if defined(METAMODULE)
static constexpr float MAX_LOOP_SECONDS    = 60.0f;   // MetaModule : valeur sûre (à monter à 120 s après test)
#else
static constexpr float MAX_LOOP_SECONDS    = 120.0f;  // VCV Rack desktop
#endif
static constexpr int   CROSSFADE_SAMPLES   = 128;     // Fondu anti-clic de bouclage / punch (~2.67 ms à 48 kHz)
static constexpr float CLEAR_FADE_SECONDS  = 0.020f;  // Fade-out du CLEAR (20 ms) -> mettre 0.0f pour le désactiver
static constexpr float EOC_PULSE_SECONDS   = 0.001f;  // Durée de l'impulsion EOC (1 ms)

// RESET SPEED : durée de la rampe vers 1.0x, knob 0..1 à courbe exponentielle
//   durée = RESET_TIME_MIN * RESET_TIME_BASE^knob  ->  0.1 s .. 60 s
static constexpr float RESET_TIME_MIN      = 0.1f;
static constexpr float RESET_TIME_MAX      = 60.0f;
static constexpr float RESET_TIME_BASE     = RESET_TIME_MAX / RESET_TIME_MIN; // 600
static constexpr float RESET_TIME_DEFAULT  = 2.0f;    // Valeur par défaut du knob (s)

// Stockage des boucles en int16 (±10 V -> ±32767) : 2x moins de RAM qu'en float.
// 12 buffers (8 pistes + 4 voies R) x 60 s x 48 kHz = ~69 Mo (contre ~138 Mo en float). Résolution ~0.3 mV : sans effet audible,
// et largement suffisant pour du CV 1V/oct (~0.4 cent).
static constexpr float STORE_SCALE     = 32767.0f / 10.0f;
static constexpr float STORE_SCALE_INV = 10.0f / 32767.0f;

static inline int16_t toStore(float v) {
    v = rack::clamp(v, -10.0f, 10.0f);
    return static_cast<int16_t>(std::lrintf(v * STORE_SCALE));
}
static inline float fromStore(int16_t s) {
    return static_cast<float>(s) * STORE_SCALE_INV;
}

// ============================================================================
// ParamQuantity personnalisé pour afficher/saisir la vitesse exacte (-2.00x à +2.00x)
// ============================================================================
struct SpeedParamQuantity : rack::ParamQuantity {
    std::string getDisplayValueString() override {
        float v = getValue();
        if (std::fabs(v) < 0.005f) {
            v = 0.0f; // Évite l'affichage "-0.00"
        }
        return rack::string::f("%.2f", v);
    }

    void setDisplayValueString(std::string s) override {
        float v = 0.0f;
        if (std::sscanf(s.c_str(), "%f", &v) == 1) {
            setValue(rack::clamp(v, minValue, maxValue));
        }
    }
};

// ============================================================================
// Moteur DSP d'une piste de boucle (LooperChannel)
//
// Optimisations par rapport à la version précédente (voir aussi le compte rendu) :
//  - Tête de lecture en virgule fixe Q32.32 (int64) : plus de double, de floor(), de modulo
//    entier ni de fmod() par échantillon ; le bouclage est un simple test + soustraction.
//  - Buffers en int16 (RAM / 2).
//  - CLEAR ne remet plus le buffer à zéro (std::fill de ~6 Mo dans le thread audio = pic CPU
//    à chaque appui) : loopLength = 0 suffit, le 1er enregistrement suivant écrase l'ancien contenu.
//  - Vitesse recalculée uniquement quand le knob bouge.
//  - Impulsion EOC par simple compteur d'échantillons.
//  - Tests anti-dénormaux supprimés (inutiles : stockage int16 + flush-to-zero du CPU).
//
// Stéréo (NUM_STEREO_TRACKS premières pistes uniquement) :
//  - 2e buffer int16 (bufferR), alloué une fois pour toutes dans init() (jamais dans process()).
//  - L et R partagent la même machine d'états et la même tête de lecture (playPos) : toujours synchrones,
//    et l'index / la fraction d'interpolation ne sont calculés qu'une seule fois par échantillon.
//  - Le mode (mono / stéréo) est figé au démarrage du 1er enregistrement : stéréo si les 2 entrées sont
//    branchées à ce moment-là, mono sinon (comportement d'origine, aucun surcoût CPU).
//  - Le cœur DSP est un template<bool STEREO> : le chemin mono est compilé sans aucune instruction R.
// ============================================================================
struct LooperChannel {
    enum State {
        STATE_EMPTY,        // Buffer vide -> LED grise
        STATE_FIRST_RECORD, // Premier enregistrement en cours (définit la longueur) -> LED rouge
        STATE_PLAYING,      // Lecture normale de la boucle -> LED verte
        STATE_PUNCH_IN,     // Écrasement partiel à la position de lecture -> LED rouge
        STATE_CLEARING      // Fade-out du CLEAR en cours (lecture sans écriture) -> LED grise
    };

    State state = STATE_EMPTY;
    std::unique_ptr<int16_t[]> buffer;  // Voie L / Mono. Alloué dans init() uniquement (jamais dans process())
    std::unique_ptr<int16_t[]> bufferR; // Voie R (pistes stéréo uniquement, nullptr sinon)
    bool stereoCapable = false;         // Piste pouvant être stéréo (réglé par le module avant init())
    bool loopStereo = false;            // true si la boucle courante a été enregistrée en stéréo
    bool inputStereo = false;           // Mis à jour à chaque échantillon par le module : les 2 entrées sont branchées
    int maxSamples = 0;          // Capacité maximale (MAX_LOOP_SECONDS * sampleRate)
    int loopLength = 0;          // Longueur active de la boucle en samples (0 si vide)
    int writeIndex = 0;          // Curseur d'écriture pendant STATE_FIRST_RECORD

    // Tête de lecture en virgule fixe Q32.32 : partie entière = index, partie basse = fraction
    int64_t playPos = 0;
    int64_t playInc = 0x100000000LL; // Incrément par sample (1.0x par défaut)
    float lastRawSpeed = 1000.0f;    // Valeur brute précédente du knob (sentinelle => recalcul au 1er appel)

    int punchFadeCounter = 0;
    int clearFadeCounter = 0;
    int clearFadeLength = 1;
    int eocCounter = 0;
    int eocLength = 1;
    int lastLedState = -1;           // Dernier état affiché sur la LED (-1 = à (re)dessiner)

    bool prevRecordPressed = false;
    bool prevClearPressed = false;

    rack::dsp::SchmittTrigger trigRec;

    // Alloue la mémoire selon le sample rate (hors temps réel)
    void init(float sampleRate) {
        const int minSamples = CROSSFADE_SAMPLES * 4;
        int n = std::max(static_cast<int>(std::ceil(MAX_LOOP_SECONDS * sampleRate)), minSamples);

        // Libère l'ancien buffer d'abord (limite le pic mémoire lors d'un changement de sample rate)
        buffer.reset();
        bufferR.reset();
        maxSamples = 0;

        // Allocation sans exception ; si la RAM manque, on divise la taille par 2 jusqu'à ce que ça passe.
        // Pas de remplissage à 0 : seuls les samples déjà enregistrés [0, loopLength) sont jamais lus.
        // Piste stéréo : les 2 buffers doivent tenir ensemble, sinon on divise la taille par 2 pour les deux.
        while (n >= minSamples) {
            int16_t* p = new (std::nothrow) int16_t[n];
            int16_t* q = nullptr;
            if (p != nullptr && stereoCapable) {
                q = new (std::nothrow) int16_t[n];
                if (q == nullptr) {
                    delete[] p;
                    p = nullptr;
                }
            }
            if (p != nullptr) {
                buffer.reset(p);
                bufferR.reset(q); // nullptr pour une piste mono
                maxSamples = n;
                break;
            }
            n /= 2;
        }
        clearFadeLength = std::max(1, static_cast<int>(std::lround(CLEAR_FADE_SECONDS * sampleRate)));
        eocLength = std::max(1, static_cast<int>(std::lround(EOC_PULSE_SECONDS * sampleRate)));
        eocCounter = 0;
        lastRawSpeed = 1000.0f;
        lastLedState = -1;
        reset();
    }

    // Remet la piste à l'état vide. Pas de remise à zéro du buffer (inutile, cf. en-tête).
    void reset() {
        state = STATE_EMPTY;
        loopStereo = false;
        loopLength = 0;
        writeIndex = 0;
        playPos = 0;
        punchFadeCounter = 0;
        clearFadeCounter = 0;
        trigRec.reset();
    }

    // Zone d'accrochage autour de 0.0x (arrêt) et 1.0x (vitesse neutre), plage [-2.0x, +2.0x]
    static float applySpeedDetents(float rawSpeed, float deadzone = 0.04f) {
        float v = rack::clamp(rawSpeed, -2.0f, 2.0f);
        if (std::fabs(v) <= deadzone) {
            return 0.0f;
        }
        if (std::fabs(v - 1.0f) <= deadzone) {
            return 1.0f;
        }
        return v;
    }

    // Met à jour l'incrément de lecture uniquement si le knob a changé.
    // detents = false pendant une rampe RESET SPEED : glissement linéaire sans palier à 0x
    // ni saut final à 1x.
    inline void updateSpeed(float rawSpeed, bool detents = true) {
        if (rawSpeed != lastRawSpeed) {
            lastRawSpeed = rawSpeed;
            double speed = static_cast<double>(detents ? applySpeedDetents(rawSpeed)
                                                       : rack::clamp(rawSpeed, -2.0f, 2.0f));
            playInc = static_cast<int64_t>(std::llround(speed * 4294967296.0));
        }
    }

    // Décompose la position Q32.32 'pos' (0 <= pos < loopLength << 32) en 2 index + fraction d'interpolation
    inline void readPosition(int64_t pos, int& idx0, int& idx1, float& frac) const {
        idx0 = static_cast<int>(pos >> 32);
        idx1 = idx0 + 1;
        if (idx1 >= loopLength) {
            idx1 = 0;
        }
        frac = static_cast<float>(static_cast<uint32_t>(pos & 0xFFFFFFFFLL)) * (1.0f / 4294967296.0f);
    }

    // Interpolation linéaire entre 2 samples d'un buffer
    static inline float lerpStore(const int16_t* buf, int idx0, int idx1, float frac) {
        float s0 = static_cast<float>(buf[idx0]);
        float s1 = static_cast<float>(buf[idx1]);
        return (s0 + frac * (s1 - s0)) * STORE_SCALE_INV;
    }

    // Fondu d'entrée au début de la boucle et de sortie à la fin (anti-clic au bouclage)
    void applyLoopBoundaryCrossfade() {
        if (loopLength <= 0 || !buffer) {
            return;
        }
        int fadeLen = std::min(CROSSFADE_SAMPLES, loopLength / 4);
        if (fadeLen <= 1 || loopLength <= fadeLen * 2) {
            return;
        }
        for (int i = 0; i < fadeLen; ++i) {
            float t = static_cast<float>(i) / static_cast<float>(fadeLen);
            buffer[i] = toStore(fromStore(buffer[i]) * t);
            int endIdx = loopLength - fadeLen + i;
            buffer[endIdx] = toStore(fromStore(buffer[endIdx]) * (1.0f - t));
            if (loopStereo) {
                bufferR[i] = toStore(fromStore(bufferR[i]) * t);
                bufferR[endIdx] = toStore(fromStore(bufferR[endIdx]) * (1.0f - t));
            }
        }
    }

    // STATE_EMPTY -> STATE_FIRST_RECORD, ou STATE_FIRST_RECORD -> STATE_PLAYING
    void toggleInitialRecord() {
        if (state == STATE_EMPTY) {
            if (maxSamples <= 0 || !buffer) {
                return; // Allocation impossible : la piste reste inerte plutôt que de planter
            }
            writeIndex = 0;
            loopLength = 0;
            playPos = 0;
            loopStereo = inputStereo && (bufferR != nullptr); // Mode figé pour toute la durée de vie de cette boucle
            state = STATE_FIRST_RECORD;
        }
        else if (state == STATE_FIRST_RECORD) {
            loopLength = std::max(writeIndex, 1);
            applyLoopBoundaryCrossfade();
            playPos = 0;
            state = STATE_PLAYING;
        }
    }

    // Gère les boutons RECORD / CLEAR et l'entrée RECORD (trig).
    // Retourne true si CLEAR vient d'être déclenché (pour réinitialiser SPEED à 1.0f).
    bool handleControls(bool recPressed, bool clearPressed, bool hasTrigInput, float trigVoltage) {
        bool recEdge = recPressed && !prevRecordPressed;
        bool clearEdge = clearPressed && !prevClearPressed;
        prevRecordPressed = recPressed;
        prevClearPressed = clearPressed;

        // CLEAR : prioritaire.
        //  - boucle en lecture / punch : fade-out (CLEAR_FADE_SECONDS) puis retour à l'état vide
        //  - vide / 1er enregistrement : remise à zéro immédiate (rien d'audible à fader)
        if (clearEdge) {
            if ((state == STATE_PLAYING || state == STATE_PUNCH_IN) && loopLength > 0 && CLEAR_FADE_SECONDS > 0.0f) {
                state = STATE_CLEARING;
                clearFadeCounter = clearFadeLength;
                punchFadeCounter = 0;
            }
            else if (state != STATE_CLEARING) {
                reset();
            }
            return true;
        }

        // Entrée RECORD : ne fait effet que si la boucle est vide ou en 1er enregistrement
        if (hasTrigInput) {
            bool trigFired = trigRec.process(trigVoltage);
            if (trigFired && (state == STATE_EMPTY || state == STATE_FIRST_RECORD)) {
                toggleInitialRecord();
            }
        }

        if (!recEdge) {
            return false;
        }

        switch (state) {
            case STATE_EMPTY:
            case STATE_FIRST_RECORD:
                toggleInitialRecord();
                break;
            case STATE_PLAYING:
                state = STATE_PUNCH_IN;
                punchFadeCounter = CROSSFADE_SAMPLES;
                break;
            case STATE_PUNCH_IN:
                state = STATE_PLAYING;
                punchFadeCounter = CROSSFADE_SAMPLES;
                break;
            case STATE_CLEARING:
            default:
                break; // Ignoré pendant le fade-out
        }
        return false;
    }

    // Cœur du traitement d'un échantillon (Audio ou CV).
    //  STEREO = false : chemin mono, identique à l'original (inR et bufferR ne sont jamais touchés).
    //  STEREO = true  : L et R sont traités avec la même machine d'états et la même tête de lecture.
    // Retourne la sortie L ; la sortie R est écrite dans outR (= sortie L en mono) ; la tension EOC dans eocOut.
    template <bool STEREO>
    inline float processCore(float inL, float inR, float dryWet, float& outR, float& eocOut) {
        const float mix = rack::clamp(dryWet, 0.0f, 1.0f); // 0.0 = 100% Dry, 1.0 = 100% Wet
        float wetL = 0.0f;
        float wetR = 0.0f;
        bool wrapped = false;

        if (state == STATE_FIRST_RECORD) {
            if (writeIndex < maxSamples) {
                // Léger fondu d'entrée sur les premiers samples du 1er enregistrement
                float g = 1.0f;
                if (writeIndex < CROSSFADE_SAMPLES) {
                    g = static_cast<float>(writeIndex + 1) / static_cast<float>(CROSSFADE_SAMPLES);
                }
                buffer[writeIndex] = toStore(inL * g);
                if (STEREO) {
                    bufferR[writeIndex] = toStore(inR * g);
                }
                ++writeIndex;
            }
            // Arrêt automatique à la durée max : passage immédiat en lecture
            if (writeIndex >= maxSamples) {
                loopLength = maxSamples;
                applyLoopBoundaryCrossfade();
                playPos = 0;
                state = STATE_PLAYING;
            }
        }
        else if (state != STATE_EMPTY && loopLength > 0) {
            int idx, idx1;
            float frac;
            readPosition(playPos, idx, idx1, frac); // idx toujours dans [0, loopLength)
            wetL = lerpStore(buffer.get(), idx, idx1, frac);
            if (STEREO) {
                wetR = lerpStore(bufferR.get(), idx, idx1, frac);
            }

            if (state == STATE_PUNCH_IN) {
                // Punch-in : on enregistre le signal qui sort du Dry/Wet (et non plus l'entrée brute).
                //   Dry/Wet = 0%   -> on écrase la boucle avec l'entrée (comportement d'origine)
                //   Dry/Wet = 100% -> on réécrit la boucle telle quelle (aucun changement)
                //   entre les deux -> mélange entrée + contenu existant (overdub)
                // wetL / wetR ne sont pas modifiés : la sortie (calculée en fin de fonction) = ce qui est enregistré.
                float mixIn = 1.0f;
                if (punchFadeCounter > 0) {
                    mixIn = 1.0f - static_cast<float>(punchFadeCounter) / static_cast<float>(CROSSFADE_SAMPLES);
                    --punchFadeCounter;
                }
                const float recL = inL * (1.0f - mix) + wetL * mix;
                buffer[idx] = toStore(fromStore(buffer[idx]) * (1.0f - mixIn) + recL * mixIn);
                if (STEREO) {
                    const float recR = inR * (1.0f - mix) + wetR * mix;
                    bufferR[idx] = toStore(fromStore(bufferR[idx]) * (1.0f - mixIn) + recR * mixIn);
                }
            }
            else if (state == STATE_PLAYING && punchFadeCounter > 0) {
                // Sortie récente de Punch-In : fondu de raccord (même signal enregistré que ci-dessus)
                const float fadeOut = static_cast<float>(punchFadeCounter) / static_cast<float>(CROSSFADE_SAMPLES);
                const float recL = inL * (1.0f - mix) + wetL * mix;
                buffer[idx] = toStore(recL * fadeOut + fromStore(buffer[idx]) * (1.0f - fadeOut));
                if (STEREO) {
                    const float recR = inR * (1.0f - mix) + wetR * mix;
                    bufferR[idx] = toStore(recR * fadeOut + fromStore(bufferR[idx]) * (1.0f - fadeOut));
                }
                --punchFadeCounter;
            }
            else if (state == STATE_CLEARING) {
                // Fade-out linéaire du signal wet (le dry continue normalement)
                const float fade = static_cast<float>(clearFadeCounter) / static_cast<float>(clearFadeLength);
                wetL *= fade;
                if (STEREO) {
                    wetR *= fade;
                }
            }

            // Avancement de la tête de lecture (0.0x = arrêt)
            const int64_t len = static_cast<int64_t>(loopLength) << 32;
            int64_t next = playPos + playInc;
            if (playInc > 0) {
                if (next >= len) {
                    next -= len;
                    if (next >= len) {
                        next %= len; // boucles très courtes uniquement
                    }
                    wrapped = true;
                }
            }
            else if (playInc < 0) {
                if (next < 0) {
                    next += len;
                    if (next < 0) {
                        next = ((next % len) + len) % len; // boucles très courtes uniquement
                    }
                    wrapped = true;
                }
            }
            playPos = next;

            // Fin du fade-out : la piste redevient vide
            if (state == STATE_CLEARING && --clearFadeCounter <= 0) {
                reset();
            }
        }

        // Impulsion EOC (10 V) à chaque fin de boucle
        if (wrapped) {
            eocCounter = eocLength;
        }
        if (eocCounter > 0) {
            eocOut = 10.0f;
            --eocCounter;
        } else {
            eocOut = 0.0f;
        }

        // Mixage linéaire Dry / Wet et clamp de sécurité ±10 V
        const float outL = rack::clamp(inL * (1.0f - mix) + wetL * mix, -10.0f, 10.0f);
        if (STEREO) {
            outR = rack::clamp(inR * (1.0f - mix) + wetR * mix, -10.0f, 10.0f);
        } else {
            outR = outL; // mono : même signal sur les 2 sorties
        }
        return outL;
    }

    // Piste purement mono (pistes 5 à 8) : signature et comportement d'origine.
    inline float processSample(float inSig, float dryWet, float& eocOut) {
        float unusedR;
        return processCore<false>(inSig, 0.0f, dryWet, unusedR, eocOut);
    }

    // Piste pouvant être stéréo (pistes 1 à 4).
    //  inL / inR : entrées L et R (0 V si non branchée)
    //  inMono    : entrée utilisée en mode mono (L si branchée, sinon R)
    // Stéréo si la boucle a été enregistrée en stéréo ; piste vide : passage stéréo si les 2 entrées sont branchées.
    inline float processFrame(float inL, float inR, float inMono, float dryWet, float& outR, float& eocOut) {
        const bool st = (state == STATE_EMPTY) ? (inputStereo && bufferR != nullptr) : loopStereo;
        if (st) {
            return processCore<true>(inL, inR, dryWet, outR, eocOut);
        }
        return processCore<false>(inMono, 0.0f, dryWet, outR, eocOut);
    }

    // Couleur RGB de la LED du bouton RECORD selon l'état courant
    void getLedRGB(float& r, float& g, float& b) const {
        switch (state) {
            case STATE_FIRST_RECORD:
            case STATE_PUNCH_IN:
                r = 1.0f; g = 0.0f; b = 0.0f;       // Rouge : enregistrement / punch-in
                break;
            case STATE_PLAYING:
                r = 0.0f; g = 1.0f; b = 0.0f;       // Vert : lecture
                break;
            case STATE_EMPTY:
            case STATE_CLEARING:
            default:
                r = 0.14f; g = 0.14f; b = 0.16f;    // Gris sombre : vide / effacement
                break;
        }
    }
};

// ============================================================================
// Module principal OctoLooper_ST (8 canaux dont4 stéréo, 1 bouton RECORD + 1 bouton CLEAR par canal)
// ============================================================================
struct OctoLooper_ST : Module {
    enum ParamId {
        ENUMS(REC_PARAM, NUM_TRACKS),
        ENUMS(CLEAR_PARAM, NUM_TRACKS),
        ENUMS(SPEED_PARAM, NUM_TRACKS),
        ENUMS(DRYWET_PARAM, NUM_TRACKS),
        RESET_TIME_PARAM,   // Ajoutés en fin de liste : les patchs existants restent compatibles
        RESET_SPEED_PARAM,
        PARAMS_LEN
    };
    enum InputId {
        ENUMS(IN_INPUT, NUM_TRACKS),             // In (L / Mono)
        ENUMS(TRIG_REC_INPUT, NUM_TRACKS),
        ENUMS(IN_R_INPUT, NUM_STEREO_TRACKS),    // In R (pistes stéréo) : ajouté à la fin pour conserver les IDs existants
        INPUTS_LEN
    };
    enum OutputId {
        ENUMS(OUT_OUTPUT, NUM_TRACKS),           // Out (L / Mono)
        ENUMS(EOC_OUTPUT, NUM_TRACKS),
        ENUMS(OUT_R_OUTPUT, NUM_STEREO_TRACKS),  // Out R (pistes stéréo) : ajouté à la fin pour conserver les IDs existants
        OUTPUTS_LEN
    };
    enum LightId {
        ENUMS(REC_LIGHT, NUM_TRACKS * 3), // 3 composantes (R, G, B) par piste
        RESET_SPEED_LIGHT,                // Allumée tant qu'une rampe RESET SPEED est en cours
        LIGHTS_LEN
    };

    // Rampe linéaire RESET SPEED d'une piste : SPEED passe de 'start' à 1.0x en 'length' samples
    // (compteur entier : durée exacte même à 60 s / 96 kHz, là où un pas float dériverait).
    // 'written' = dernière valeur écrite dans le param : si le knob ne la vaut plus, c'est
    // que l'utilisateur l'a touché (ou CLEAR) -> la rampe s'arrête sur cette piste.
    struct SpeedRamp {
        bool active = false;
        float start = 1.0f;
        int pos = 0;
        int length = 1;
        float invLength = 1.0f;
        float written = 1.0f;
    };

    LooperChannel tracks[NUM_TRACKS];
    SpeedRamp speedRamps[NUM_TRACKS];
    rack::dsp::BooleanTrigger resetSpeedTrig;
    bool lastRampLight = true;        // Force la 1re mise à jour de la LED
    float lastSampleRate = 0.0f;

    OctoLooper_ST() {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);

        for (int i = 0; i < NUM_TRACKS; ++i) {
            std::string idxStr = std::to_string(i + 1);

            configButton(REC_PARAM + i, "Track " + idxStr + " Record / Punch");
            configButton(CLEAR_PARAM + i, "Track " + idxStr + " Clear");
            configParam<SpeedParamQuantity>(SPEED_PARAM + i, -2.0f, 2.0f, 1.0f, "Track " + idxStr + " Speed", "x");
            configParam(DRYWET_PARAM + i, 0.0f, 1.0f, 0.0f, "Track " + idxStr + " Dry/Wet", "%", 0.f, 100.f);

            if (i < NUM_STEREO_TRACKS) {
                tracks[i].stereoCapable = true;
                configInput(IN_INPUT + i, "Track " + idxStr + " In L (Audio/CV) - mono if R not patched");
                configInput(IN_R_INPUT + i, "Track " + idxStr + " In R (Audio/CV)");
            } else {
                configInput(IN_INPUT + i, "Track " + idxStr + " In (Audio/CV)");
            }
            configInput(TRIG_REC_INPUT + i, "Track " + idxStr + " Record Trig");
            if (i < NUM_STEREO_TRACKS) {
                configOutput(OUT_OUTPUT + i, "Track " + idxStr + " Out L");
                configOutput(OUT_R_OUTPUT + i, "Track " + idxStr + " Out R");
            } else {
                configOutput(OUT_OUTPUT + i, "Track " + idxStr + " Out");
            }
            configOutput(EOC_OUTPUT + i, "Track " + idxStr + " End-Of-Cycle Trig");
        }

        configParam(RESET_TIME_PARAM, 0.0f, 1.0f,
                    std::log(RESET_TIME_DEFAULT / RESET_TIME_MIN) / std::log(RESET_TIME_BASE),
                    "Reset Speed Time", " s", RESET_TIME_BASE, RESET_TIME_MIN);
        configButton(RESET_SPEED_PARAM, "Reset Speed (all tracks -> x1)");
        configLight(RESET_SPEED_LIGHT, "Speed reset in progress");
        // Les buffers sont alloués dans onSampleRateChange() (appelé au chargement / changement de sample rate)
    }

    void allocateBuffers(float sampleRate) {
        lastSampleRate = sampleRate;
        for (int i = 0; i < NUM_TRACKS; ++i) {
            tracks[i].init(sampleRate);
        }
    }

    void onSampleRateChange(const SampleRateChangeEvent& e) override {
        float sr = e.sampleRate > 0.0f ? e.sampleRate : 48000.0f;
        if (sr != lastSampleRate) {
            allocateBuffers(sr);
        }
    }

    void process(const ProcessArgs& args) override {
        // Filet de sécurité : si onSampleRateChange n'a pas (encore) été appelé
        if (args.sampleRate != lastSampleRate && args.sampleRate > 0.0f) {
            allocateBuffers(args.sampleRate);
        }

        // RESET SPEED : (re)lance une rampe vers 1.0x sur chaque piste, depuis sa vitesse actuelle,
        // avec la durée lue au moment de l'appui.
        if (resetSpeedTrig.process(params[RESET_SPEED_PARAM].getValue() > 0.5f)) {
            const float seconds = RESET_TIME_MIN * std::pow(RESET_TIME_BASE,
                rack::clamp(params[RESET_TIME_PARAM].getValue(), 0.0f, 1.0f));
            const int length = std::max(1, static_cast<int>(std::lround(seconds * args.sampleRate)));
            for (int i = 0; i < NUM_TRACKS; ++i) {
                SpeedRamp& r = speedRamps[i];
                const float v = params[SPEED_PARAM + i].getValue();
                r.active = (v != 1.0f);
                r.start = v;
                r.pos = 0;
                r.length = length;
                r.invLength = 1.0f / static_cast<float>(length);
                r.written = v;
            }
        }

        bool anyRamp = false;

        for (int i = 0; i < NUM_TRACKS; ++i) {
            LooperChannel& ch = tracks[i];

            // Pistes 1 à 4 : stéréo si les 2 entrées sont branchées, mono (comportement d'origine) sinon
            const bool stereoTrack = (i < NUM_STEREO_TRACKS);
            const bool connL = inputs[IN_INPUT + i].isConnected();
            const bool connR = stereoTrack && inputs[IN_R_INPUT + i].isConnected();
            ch.inputStereo = connL && connR;

            bool recPressed = params[REC_PARAM + i].getValue() > 0.5f;
            bool clearPressed = params[CLEAR_PARAM + i].getValue() > 0.5f;

            bool hasTrigInput = inputs[TRIG_REC_INPUT + i].isConnected();
            float trigVoltage = hasTrigInput ? inputs[TRIG_REC_INPUT + i].getVoltage() : 0.0f;

            if (ch.handleControls(recPressed, clearPressed, hasTrigInput, trigVoltage)) {
                // CLEAR : remet SPEED à 1.0x
                params[SPEED_PARAM + i].setValue(1.0f);
            }

            // Rampe RESET SPEED (après CLEAR : un CLEAR remet SPEED à 1.0x et interrompt la rampe)
            SpeedRamp& ramp = speedRamps[i];
            if (ramp.active) {
                if (params[SPEED_PARAM + i].getValue() != ramp.written) {
                    ramp.active = false; // Knob modifié à la main : priorité à l'utilisateur
                }
                else {
                    float v = 1.0f;
                    if (++ramp.pos < ramp.length) {
                        v = ramp.start + (1.0f - ramp.start) * (static_cast<float>(ramp.pos) * ramp.invLength);
                    } else {
                        ramp.active = false; // Arrivée exacte à 1.0x
                    }
                    params[SPEED_PARAM + i].setValue(v);
                    ramp.written = v;
                }
            }
            anyRamp = anyRamp || ramp.active;

            float inSig = connL ? inputs[IN_INPUT + i].getVoltage() : 0.0f;
            ch.updateSpeed(params[SPEED_PARAM + i].getValue(), !ramp.active);

            const float dryWet = params[DRYWET_PARAM + i].getValue();
            float eocOut;
            float outSig;
            float outSigR = 0.0f;
            if (stereoTrack) {
                const float inSigR = connR ? inputs[IN_R_INPUT + i].getVoltage() : 0.0f;
                const float inMono = connL ? inSig : inSigR; // mono : l'entrée branchée (L en priorité)
                outSig = ch.processFrame(inSig, inSigR, inMono, dryWet, outSigR, eocOut);
            } else {
                outSig = ch.processSample(inSig, dryWet, eocOut);
            }

            if (outputs[OUT_OUTPUT + i].isConnected()) {
                outputs[OUT_OUTPUT + i].setVoltage(outSig);
            }
            if (stereoTrack && outputs[OUT_R_OUTPUT + i].isConnected()) {
                outputs[OUT_R_OUTPUT + i].setVoltage(outSigR); // en mono : copie de la sortie L
            }
            if (outputs[EOC_OUTPUT + i].isConnected()) {
                outputs[EOC_OUTPUT + i].setVoltage(eocOut);
            }

            // LED RGB : mise à jour uniquement quand l'état change
            if (static_cast<int>(ch.state) != ch.lastLedState) {
                ch.lastLedState = static_cast<int>(ch.state);
                float r, g, b;
                ch.getLedRGB(r, g, b);
                lights[REC_LIGHT + i * 3 + 0].setBrightness(r);
                lights[REC_LIGHT + i * 3 + 1].setBrightness(g);
                lights[REC_LIGHT + i * 3 + 2].setBrightness(b);
            }
        }

        if (anyRamp != lastRampLight) {
            lastRampLight = anyRamp;
            lights[RESET_SPEED_LIGHT].setBrightness(anyRamp ? 1.0f : 0.0f);
        }
    }
};

// ============================================================================
// Interface graphique alignée sur OctoLooper_ST.svg (162.56 mm x 128.5 mm, 32 HP)
// Positions : src/OctoLooperLayout.hpp, généré avec le panneau par tools/OctoLooper/make_panel.py.
// Composants standard compatibles MetaModule SDK ; pas de vis.
// ============================================================================
struct OctoLooper_ST_Widget : ModuleWidget {
    OctoLooper_ST_Widget(OctoLooper_ST* module) {
        setModule(module);
        setPanel(createPanel(asset::plugin(pluginInstance, "res/OctoLooper_ST.svg")));

        namespace L = octolooper_layout;
        static constexpr float COL_START_MM   = L::COL_START;
        static constexpr float COL_STEP_MM    = L::COL_STEP;
        static constexpr float STEREO_JACK_DX_MM = L::STEREO_JACK_DX; // Pistes stéréo : décalage des jacks L/R
        static constexpr float Y_REC_MM       = L::Y_REC;
        static constexpr float Y_CLEAR_MM     = L::Y_CLEAR;
        static constexpr float Y_SPEED_MM     = L::Y_SPEED;
        static constexpr float Y_DRYWET_MM    = L::Y_DRYWET;
        static constexpr float Y_IN_MM        = L::Y_IN;
        static constexpr float Y_TRIG_REC_MM  = L::Y_TRIG_REC;
        static constexpr float Y_OUT_MM       = L::Y_OUT;
        static constexpr float Y_EOC_MM       = L::Y_EOC;

        // Bandeau du haut : RESET SPEED (durée + bouton lumineux allumé pendant la rampe)
        addParam(createParamCentered<RoundBlackKnob>(
            mm2px(Vec(L::RESET_TIME.x, L::RESET_TIME.y)), module, OctoLooper_ST::RESET_TIME_PARAM));
        addParam(createLightParamCentered<VCVLightBezel<WhiteLight>>(
            mm2px(Vec(L::RESET_SPEED.x, L::RESET_SPEED.y)), module,
            OctoLooper_ST::RESET_SPEED_PARAM, OctoLooper_ST::RESET_SPEED_LIGHT));

        for (int i = 0; i < NUM_TRACKS; ++i) {
            float xMm = COL_START_MM + i * COL_STEP_MM;

            // Bouton lumineux RECORD (Gris = vide, Vert = lecture, Rouge = record/punch)
            addParam(createLightParamCentered<VCVLightBezel<RedGreenBlueLight>>(
                mm2px(Vec(xMm, Y_REC_MM)), module, OctoLooper_ST::REC_PARAM + i, OctoLooper_ST::REC_LIGHT + i * 3));

            addParam(createParamCentered<TL1105>(mm2px(Vec(xMm, Y_CLEAR_MM)), module, OctoLooper_ST::CLEAR_PARAM + i));
            addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(xMm, Y_SPEED_MM)), module, OctoLooper_ST::SPEED_PARAM + i));
            addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(xMm, Y_DRYWET_MM)), module, OctoLooper_ST::DRYWET_PARAM + i));

            if (i < NUM_STEREO_TRACKS) {
                addInput(createInputCentered<PJ301MPort>(mm2px(Vec(xMm - STEREO_JACK_DX_MM, Y_IN_MM)), module, OctoLooper_ST::IN_INPUT + i));
                addInput(createInputCentered<PJ301MPort>(mm2px(Vec(xMm + STEREO_JACK_DX_MM, Y_IN_MM)), module, OctoLooper_ST::IN_R_INPUT + i));
            } else {
                addInput(createInputCentered<PJ301MPort>(mm2px(Vec(xMm, Y_IN_MM)), module, OctoLooper_ST::IN_INPUT + i));
            }
            addInput(createInputCentered<PJ301MPort>(mm2px(Vec(xMm, Y_TRIG_REC_MM)), module, OctoLooper_ST::TRIG_REC_INPUT + i));
            if (i < NUM_STEREO_TRACKS) {
                addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(xMm - STEREO_JACK_DX_MM, Y_OUT_MM)), module, OctoLooper_ST::OUT_OUTPUT + i));
                addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(xMm + STEREO_JACK_DX_MM, Y_OUT_MM)), module, OctoLooper_ST::OUT_R_OUTPUT + i));
            } else {
                addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(xMm, Y_OUT_MM)), module, OctoLooper_ST::OUT_OUTPUT + i));
            }
            addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(xMm, Y_EOC_MM)), module, OctoLooper_ST::EOC_OUTPUT + i));
        }
    }
};

Model* modelOctoLooper_ST = createModel<OctoLooper_ST, OctoLooper_ST_Widget>("OctoLooper_ST");
