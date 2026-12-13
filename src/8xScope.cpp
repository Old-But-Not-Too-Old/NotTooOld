// 8xScope : oscilloscope 8 voies, 20 HP, compatible VCV Rack 2.6 et 4ms MetaModule
//
// Principe (faible charge CPU) :
//  - process() ne fait que : recopie IN -> OUT, suivi min/max par voie, et une écriture
//    de colonne tous les `samplesPerColumn` échantillons. Aucune allocation, aucun trigger.
//  - Le GAIN et le RANGE ne sont appliqués qu'au dessin : l'audio n'est jamais modifié.
//  - Le dessin est une seule polyligne par voie, voies non câblées ignorées.
//  - Fond, numéros et ligne 0 V sont dans le panel (PNG), pas dessinés ici.

#include "plugin.hpp"             // adapter au nom réel : doit déclarer pluginInstance et faire
                                 // `using namespace rack;`
#include "8xScope_layout.hpp"    // coordonnées en mm générées par make_8xscope.py

// Nombre de colonnes mémorisées/dessinées par voie (~1 colonne par pixel sur le MetaModule).
// Réduire (ex. 64) pour alléger le CPU, augmenter (96, 120) pour des courbes plus fines.
static constexpr int SCOPE_COLS = 80;

// Largeur d'écran = TIME_MIN_MS * TIME_RATIO^t   (t = position du knob TIME, 0..1)
static constexpr float TIME_MIN_MS = 5.f;
static constexpr float TIME_RATIO = 1000.f;   // 5 ms .. 5 s

// Lissage des courbes : plus grand = lignes plus lisses mais signaux rapides moins détaillés ;
// plus petit = enveloppe min/max plus souvent tracée (risque de "marches d'escalier").
static constexpr float SMOOTH_RATIO = 1.5f;

// ----------------------------------------------------------------------------- module
struct Scope8 : Module {
	enum ParamId { RANGE_PARAM, GAIN_PARAM, TIME_PARAM, PARAMS_LEN };
	enum InputId { ENUMS(IN_INPUTS, 8), INPUTS_LEN };
	enum OutputId { ENUMS(OUT_OUTPUTS, 8), OUTPUTS_LEN };
	enum LightId { LIGHTS_LEN };

	// Enveloppe min/max par colonne (anneau). writeCol = colonne la plus ancienne.
	float minBuf[8][SCOPE_COLS] = {};
	float maxBuf[8][SCOPE_COLS] = {};
	float runMin[8] = {};
	float runMax[8] = {};
	int writeCol = 0;

	float phase = 0.f;
	float samplesPerColumn = 100.f;
	float lastTime = -1.f;
	float lastSampleRate = 0.f;

	Scope8() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);

		configSwitch(RANGE_PARAM, 0.f, 1.f, 1.f, "Range", {"-5V to +5V", "-10V to +10V"});
		configParam(GAIN_PARAM, 1.f, 5.f, 1.f, "Display gain", "x");
		// Largeur d'écran en ms : TIME_MIN_MS * TIME_RATIO^t (échelle log), défaut ~70 ms
		configParam(TIME_PARAM, 0.f, 1.f, 0.38f, "Time (screen width)", " ms", TIME_RATIO, TIME_MIN_MS);

		for (int i = 0; i < 8; i++) {
			configInput(IN_INPUTS + i, string::f("Channel %d", i + 1));
			configOutput(OUT_OUTPUTS + i, string::f("Channel %d (thru)", i + 1));
		}
	}

	void onReset() override {
		for (int c = 0; c < 8; c++) {
			for (int i = 0; i < SCOPE_COLS; i++) {
				minBuf[c][i] = 0.f;
				maxBuf[c][i] = 0.f;
			}
			runMin[c] = 0.f;
			runMax[c] = 0.f;
		}
		writeCol = 0;
		phase = 0.f;
	}

	void process(const ProcessArgs& args) override {
		// Recalcul de la vitesse uniquement si TIME ou la fréquence d'échantillonnage change
		const float t = params[TIME_PARAM].getValue();
		if (t != lastTime || args.sampleRate != lastSampleRate) {
			lastTime = t;
			lastSampleRate = args.sampleRate;
			const float window = 0.001f * TIME_MIN_MS * std::pow(TIME_RATIO, t);  // secondes
			samplesPerColumn = std::max(1.f, window * args.sampleRate / (float)SCOPE_COLS);
		}

		float v[8];
		for (int i = 0; i < 8; i++) {
			v[i] = inputs[IN_INPUTS + i].getVoltage();  // voie 0 seulement (mono)

			// Sortie = copie exacte de l'entrée (le GAIN n'agit pas ici)
			if (outputs[OUT_OUTPUTS + i].isConnected())
				outputs[OUT_OUTPUTS + i].setVoltage(v[i]);

			if (v[i] < runMin[i]) runMin[i] = v[i];
			if (v[i] > runMax[i]) runMax[i] = v[i];
		}

		phase += 1.f;
		if (phase >= samplesPerColumn) {
			phase -= samplesPerColumn;
			for (int i = 0; i < 8; i++) {
				minBuf[i][writeCol] = runMin[i];
				maxBuf[i][writeCol] = runMax[i];
				runMin[i] = runMax[i] = v[i];
			}
			if (++writeCol >= SCOPE_COLS)
				writeCol = 0;
		}
	}
};

// ----------------------------------------------------------------------------- affichage
// Dessine uniquement les 8 courbes. Primitives NanoVG minimales :
// nvgBeginPath / nvgMoveTo / nvgLineTo / nvgStrokeColor / nvgStrokeWidth / nvgStroke.
struct ScopeDisplay : TransparentWidget {
	Scope8* module = nullptr;

	static float clamp1(float x) {
		return x > 1.f ? 1.f : (x < -1.f ? -1.f : x);
	}

	void draw(const DrawArgs& args) override {
		if (!module)
			return;
		NVGcontext* vg = args.vg;

		// RANGE et GAIN : appliqués ici seulement. Valeur hors plage -> écrêtée au bord du cadre.
		const float rangeV = (module->params[Scope8::RANGE_PARAM].getValue() > 0.5f) ? 10.f : 5.f;
		const float k = module->params[Scope8::GAIN_PARAM].getValue() / rangeV;

		const float fw = mm2px(FRAME_W);
		const float fh = mm2px(FRAME_H);
		const float halfH = fh * 0.5f - mm2px(0.3f);  // marge pour que la crête reste dans le cadre
		const float dx = fw / (float)(SCOPE_COLS - 1);
		const float flat = mm2px(0.3f);                // colonne quasi plate : un seul point

		const int oldest = module->writeCol;           // défilement : ancien à gauche, récent à droite

		nvgStrokeWidth(vg, mm2px(0.5f));               // ~1 px sur l'écran du MetaModule

		for (int ch = 0; ch < 8; ch++) {
			if (!module->inputs[Scope8::IN_INPUTS + ch].isConnected())
				continue;  // voie non câblée : rien à dessiner

			const float x0 = mm2px(FRAME_X[ch] - FRAME_X[0]);
			const float yMid = mm2px(FRAME_Y[ch] - FRAME_Y[0]) + fh * 0.5f;
			const float* lo = module->minBuf[ch];
			const float* hi = module->maxBuf[ch];

			nvgBeginPath(vg);
			bool started = false;
			float lastY = yMid;
			float prevMid = 0.f;

			auto point = [&](float x, float y) {
				if (!started) {
					nvgMoveTo(vg, x, y);
					started = true;
				}
				else {
					nvgLineTo(vg, x, y);
				}
				lastY = y;
			};

			int idx = oldest;
			for (int i = 0; i < SCOPE_COLS; i++) {
				const float x = x0 + dx * (float)i;
				const float yTop = yMid - clamp1(hi[idx] * k) * halfH;  // y petit = haut
				const float yBot = yMid - clamp1(lo[idx] * k) * halfH;
				if (++idx == SCOPE_COLS)
					idx = 0;

				const float mid = 0.5f * (yTop + yBot);
				const float span = yBot - yTop;

				// Signal lisse : la variation dans la colonne ne dépasse pas la pente
				// entre colonnes -> un seul point, la ligne reste continue.
				if (span < flat || (i > 0 && span <= SMOOTH_RATIO * std::fabs(mid - prevMid) + flat)) {
					point(x, mid);
				}
				else if (std::fabs(lastY - yTop) < std::fabs(lastY - yBot)) {
					point(x, yTop);  // enveloppe : on commence par l'extrémité la plus proche
					point(x, yBot);
				}
				else {
					point(x, yBot);
					point(x, yTop);
				}
				prevMid = mid;
			}

			nvgStrokeColor(vg, nvgRGB(CH_RGB[ch][0], CH_RGB[ch][1], CH_RGB[ch][2]));
			nvgStroke(vg);
		}
	}
};

// ----------------------------------------------------------------------------- composants
struct ScopeJack : app::SvgPort {
	ScopeJack() {
		setSvg(Svg::load(asset::plugin(pluginInstance, "res/components/ScopeJack.svg")));
		shadow->visible = false;
	}
};

struct ScopeKnob : app::SvgKnob {
	ScopeKnob() {
		minAngle = -0.75f * (float)M_PI;
		maxAngle = 0.75f * (float)M_PI;
		setSvg(Svg::load(asset::plugin(pluginInstance, "res/components/ScopeKnob.svg")));
		shadow->visible = false;
	}
};

struct ScopeSwitch : app::SvgSwitch {
	ScopeSwitch() {
		momentary = false;
		addFrame(Svg::load(asset::plugin(pluginInstance, "res/components/ScopeSwitch_0.svg")));  // -5V..+5V
		addFrame(Svg::load(asset::plugin(pluginInstance, "res/components/ScopeSwitch_1.svg")));  // -10V..+10V
		shadow->visible = false;
	}
};

// ----------------------------------------------------------------------------- widget du module
struct Scope8Widget : ModuleWidget {
	Scope8Widget(Scope8* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/8xScope.svg")));

		// Zone d'affichage : englobe les 2 colonnes de 4 cadres
		auto* display = new ScopeDisplay;
		display->module = module;
		display->box.pos = mm2px(Vec(FRAME_X[0], FRAME_Y[0]));
		display->box.size = mm2px(Vec(FRAME_X[4] + FRAME_W - FRAME_X[0], FRAME_Y[3] + FRAME_H - FRAME_Y[0]));
		addChild(display);

		addParam(createParamCentered<ScopeSwitch>(mm2px(Vec(RANGE_X, CTRL_Y)), module, Scope8::RANGE_PARAM));
		addParam(createParamCentered<ScopeKnob>(mm2px(Vec(GAIN_X, CTRL_Y)), module, Scope8::GAIN_PARAM));
		addParam(createParamCentered<ScopeKnob>(mm2px(Vec(TIME_X, CTRL_Y)), module, Scope8::TIME_PARAM));

		for (int i = 0; i < 8; i++) {
			addInput(createInputCentered<ScopeJack>(mm2px(Vec(JACK_X[i], JACK_IN_Y)), module, Scope8::IN_INPUTS + i));
			addOutput(createOutputCentered<ScopeJack>(mm2px(Vec(JACK_X[i], JACK_OUT_Y)), module, Scope8::OUT_OUTPUTS + i));
		}
	}
};

Model* modelScope8 = createModel<Scope8, Scope8Widget>("8xScope");
