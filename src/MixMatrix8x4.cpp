#include "plugin.hpp"
#include <algorithm>
#include <cmath>
#include <string>

namespace {

constexpr int NUM_CH     = 8;
constexpr int NUM_STEREO = 4;   // canaux 1..4 stéréo, 5..8 mono
constexpr int NUM_SENDS  = 3;
constexpr int NUM_VU     = 8;   // segments de VU-mètre (index 0 = haut / rouge)

// Seuils du VU-mètre en volts (0 dB = 5 V, niveau nominal Rack) : 0, -3, -6, -12, -18, -24, -36, -48 dB
constexpr float VU_THRESH[NUM_VU] = {5.f, 3.54f, 2.51f, 1.26f, 0.63f, 0.316f, 0.079f, 0.02f};

inline float sq(float x) { return x * x; }

// ======================= LAYOUT (mm) — miroir de gen_panel.py =======================
namespace layout {
constexpr float PITCH        = 12.7f;
constexpr float MASTER_X0    = 8 * PITCH;        // 101.6 mm
constexpr float Y_JACK1      = 15.f;
constexpr float Y_JACK2      = 24.f;
constexpr float Y_JACK_MONO  = 19.5f;
constexpr float Y_GAIN       = 35.f;
constexpr float Y_SEND[3]    = {46.f, 55.f, 64.f};
constexpr float Y_PAN        = 76.f;
constexpr float Y_BTN        = 86.f;
constexpr float Y_FADER      = 107.f;
constexpr float Y_VU0        = 97.5f;
constexpr float Y_SEND_VU0   = 44.5f;            // VU-mètres des Sends sous les tranches send
constexpr float SEND_VU_STEP = 2.6f;
constexpr float VU_STEP      = 3.f;
constexpr float SL_W         = 6.3f;
constexpr float SL_H         = 26.f;
constexpr float SH_W         = 5.0f;
constexpr float SH_H         = 3.6f;
constexpr float FADER_DX     = -1.6f;
constexpr float VU_DX        = 3.9f;
constexpr float BTN_DX       = 3.2f;

constexpr float SEND_X0      = MASTER_X0 + 5.08f;
constexpr float SEND_PITCH   = 10.16f;

// Section Master décalée à gauche et sorties à droite
constexpr float X_MASTER     = MASTER_X0 + 9.5f;
constexpr float Y_MGAIN      = 73.f;
constexpr float X_MVU_L      = X_MASTER - 2.4f;
constexpr float X_MVU_R      = X_MASTER + 2.4f;
constexpr float MVU_Y0       = 89.5f;

constexpr float X_MOUT       = MASTER_X0 + 23.0f;
constexpr float MY_OUT1      = 92.f;
constexpr float MY_OUT2      = 102.f;

inline float cx(int i)      { return PITCH * 0.5f + PITCH * i; }
inline float send_cx(int k) { return SEND_X0 + SEND_PITCH * k; }
}  // namespace layout

}  // namespace

struct MixMatrix8x4 : Module {
	enum ParamId {
		GAIN_PARAM,
		PAN_PARAM         = GAIN_PARAM + NUM_CH,
		SEND_PARAM        = PAN_PARAM + NUM_CH,
		MUTE_PARAM        = SEND_PARAM + NUM_SENDS * NUM_CH,
		SOLO_PARAM        = MUTE_PARAM + NUM_CH,
		LEVEL_PARAM       = SOLO_PARAM + NUM_CH,
		SEND_MASTER_PARAM = LEVEL_PARAM + NUM_CH,
		MASTER_PARAM      = SEND_MASTER_PARAM + NUM_SENDS,
		PARAMS_LEN
	};
	enum InputId {
		IN_L_INPUT,
		IN_R_INPUT = IN_L_INPUT + NUM_CH,
		INPUTS_LEN = IN_R_INPUT + NUM_STEREO
	};
	enum OutputId {
		MASTER_L_OUTPUT,
		MASTER_R_OUTPUT,
		SEND_L_OUTPUT,
		SEND_R_OUTPUT = SEND_L_OUTPUT + NUM_SENDS,
		OUTPUTS_LEN   = SEND_R_OUTPUT + NUM_SENDS
	};
	enum LightId {
		MUTE_LIGHT,
		SOLO_LIGHT        = MUTE_LIGHT + NUM_CH,
		VU_LIGHT          = SOLO_LIGHT + NUM_CH,
		SEND_VU_LIGHT     = VU_LIGHT + NUM_CH * NUM_VU,
		MASTER_VU_L_LIGHT = SEND_VU_LIGHT + NUM_SENDS * NUM_VU,
		MASTER_VU_R_LIGHT = MASTER_VU_L_LIGHT + NUM_VU,
		LIGHTS_LEN        = MASTER_VU_R_LIGHT + NUM_VU
	};

	float vu[NUM_CH] = {};
	float sendVu[NUM_SENDS] = {};
	float vuMasterL = 0.f, vuMasterR = 0.f;
	float lastPan[NUM_CH];
	float panGainL[NUM_CH];
	float panGainR[NUM_CH];
	
	// Variables lissées pour les paramètres par canal et master
	float smoothGain[NUM_CH] = {};
	float smoothLevel[NUM_CH] = {};
	float smoothPan[NUM_CH] = {};
	float smoothSend[NUM_SENDS][NUM_CH] = {};
	float smoothMaster = 0.f;
	float smoothSendMaster[NUM_SENDS] = {};

	dsp::ClockDivider lightDivider;

	MixMatrix8x4() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);

		for (int i = 0; i < NUM_CH; i++) {
			const bool stereo = i < NUM_STEREO;
			const std::string n = "Ch " + std::to_string(i + 1) + " ";

			configParam(GAIN_PARAM + i, 0.f, 2.f, 1.f, n + "input gain", " dB", -10.f, 40.f);
			configParam(PAN_PARAM + i, -1.f, 1.f, 0.f, n + (stereo ? "balance" : "pan"));
			for (int s = 0; s < NUM_SENDS; s++)
				configParam(SEND_PARAM + s * NUM_CH + i, 0.f, 1.188f, 0.f,
				            n + "send " + std::to_string(s + 1) + " (pre-fader)", " dB", -10.f, 3.f);
			configSwitch(MUTE_PARAM + i, 0.f, 1.f, 0.f, n + "mute", {"Off", "On"});
			configSwitch(SOLO_PARAM + i, 0.f, 1.f, 0.f, n + "solo", {"Off", "On"});
			configParam(LEVEL_PARAM + i, 0.f, 1.41f, 1.f, n + "level", " dB", -10.f, 6.f);

			if (stereo) {
				configInput(IN_L_INPUT + i, n + "left");
				configInput(IN_R_INPUT + i, n + "right");
			}
			else {
				configInput(IN_L_INPUT + i, n + "mono");
			}
			configLight(MUTE_LIGHT + i, n + "mute");
			configLight(SOLO_LIGHT + i, n + "solo");
		}
		for (int s = 0; s < NUM_SENDS; s++) {
			const std::string n = "Send " + std::to_string(s + 1) + " ";
			// Boost limité à +3 dB max (valeur 1.188 -> ~1.41 en puissance)
			configParam(SEND_MASTER_PARAM + s, 0.f, 1.188f, 1.f, n + "level", " dB", -10.f, 3.f);
			configOutput(SEND_L_OUTPUT + s, n + "left");
			configOutput(SEND_R_OUTPUT + s, n + "right");
		}
		// Master limité à +3 dB max pour protéger les enceintes
		configParam(MASTER_PARAM, 0.f, 1.188f, 1.f, "Master level", " dB", -10.f, 3.f);
		configOutput(MASTER_L_OUTPUT, "Master left");
		configOutput(MASTER_R_OUTPUT, "Master right");

		lightDivider.setDivision(128);
		onReset();
	}

	void onReset() override {
		for (int i = 0; i < NUM_CH; i++) {
			vu[i] = 0.f;
			lastPan[i] = 12345.f;
			panGainL[i] = panGainR[i] = 1.f;
			smoothGain[i] = 0.f;
			smoothLevel[i] = 0.f;
			smoothPan[i] = 0.f;
			for (int s = 0; s < NUM_SENDS; s++) {
				smoothSend[s][i] = 0.f;
			}
		}
		for (int s = 0; s < NUM_SENDS; s++) {
			sendVu[s] = 0.f;
			smoothSendMaster[s] = 0.f;
		}
		vuMasterL = vuMasterR = 0.f;
		smoothMaster = 0.f;
	}

	void updatePanGains(int ch, float pan) {
		lastPan[ch] = pan;
		if (ch < NUM_STEREO) {
			panGainL[ch] = std::min(1.f, 1.f - pan);
			panGainR[ch] = std::min(1.f, 1.f + pan);
		}
		else {
			const float a = (pan + 1.f) * (M_PI / 4.f);
			panGainL[ch] = std::cos(a);
			panGainR[ch] = std::sin(a);
		}
	}

	void process(const ProcessArgs& args) override {
		// --- Optimisation : Lecture et lissage des paramètres tous les 32 échantillons ---
		static int paramCounter = 0;
		if (++paramCounter >= 32) {
			paramCounter = 0;
			for (int ch = 0; ch < NUM_CH; ch++) {
				smoothGain[ch] = sq(params[GAIN_PARAM + ch].getValue());
				smoothLevel[ch] = sq(params[LEVEL_PARAM + ch].getValue());
				smoothPan[ch] = params[PAN_PARAM + ch].getValue();
				for (int s = 0; s < NUM_SENDS; s++) {
					smoothSend[s][ch] = sq(params[SEND_PARAM + s * NUM_CH + ch].getValue());
				}
			}
			smoothMaster = sq(params[MASTER_PARAM].getValue());
			for (int s = 0; s < NUM_SENDS; s++) {
				smoothSendMaster[s] = sq(params[SEND_MASTER_PARAM + s].getValue());
			}
		}

		bool anySolo = false;
		for (int i = 0; i < NUM_CH; i++)
			if (params[SOLO_PARAM + i].getValue() > 0.5f)
				anySolo = true;

		float mixL = 0.f, mixR = 0.f;
		float sendL[NUM_SENDS] = {};
		float sendR[NUM_SENDS] = {};
		const float vuDecay = std::max(0.f, 1.f - 4.f * args.sampleTime);

		for (int ch = 0; ch < NUM_CH; ch++) {
			const bool stereo = ch < NUM_STEREO;
			
			// --- Optimisation : Ne pas traiter les canaux non branchés ---
			Input& inL = inputs[IN_L_INPUT + ch];
			bool isConnected = false;
			if (stereo) {
				Input& inR = inputs[IN_R_INPUT + ch];
				isConnected = inL.isConnected() || inR.isConnected();
			} else {
				isConnected = inL.isConnected();
			}

			if (!isConnected) {
				// Canal inactif, amortissement du VU-mètre avec protection anti-dénormaux
				vu[ch] = (vu[ch] > 1e-7f) ? vu[ch] * vuDecay : 0.f;
				continue;
			}

			const bool mute = params[MUTE_PARAM + ch].getValue() > 0.5f;
			const bool solo = params[SOLO_PARAM + ch].getValue() > 0.5f;
			const bool audible = !mute && (!anySolo || solo);

			float l = 0.f, r = 0.f;
			if (audible) {
				if (stereo) {
					Input& inR = inputs[IN_R_INPUT + ch];
					const bool cl = inL.isConnected();
					const bool cr = inR.isConnected();
					if (cl || cr) {
						l = cl ? inL.getVoltageSum() : inR.getVoltageSum();
						r = cr ? inR.getVoltageSum() : l;
					}
				}
				else {
					l = r = inL.getVoltageSum();
				}
				l *= smoothGain[ch];
				r *= smoothGain[ch];
			}

			for (int s = 0; s < NUM_SENDS; s++) {
				// --- Optimisation : Ne calculer que si la sortie Send est branchée ---
				if (outputs[SEND_L_OUTPUT + s].isConnected() || outputs[SEND_R_OUTPUT + s].isConnected()) {
					const float k = smoothSend[s][ch];
					sendL[s] += l * k;
					sendR[s] += r * k;
				}
			}

			const float pan = smoothPan[ch];
			if (pan != lastPan[ch])
				updatePanGains(ch, pan);
			
			l *= smoothLevel[ch] * panGainL[ch];
			r *= smoothLevel[ch] * panGainR[ch];

			const float pk = std::max(std::fabs(l), std::fabs(r));
			vu[ch] = (pk > vu[ch]) ? pk : ((vu[ch] > 1e-7f) ? vu[ch] * vuDecay : 0.f);

			mixL += l;
			mixR += r;
		}

		// --- Master ---
		mixL *= smoothMaster;
		mixR *= smoothMaster;

		// Limiteur de sécurité (Soft-clipper tanh) + protection contre les valeurs aberrantes
		auto safeLimiter = [](float v) {
			if (!std::isfinite(v)) return 0.f;
			// Compression douce au-delà de 8V pour éviter de saturer violemment ou d'abîmer le matériel
			return 9.f * std::tanh(v / 9.f);
		};

		outputs[MASTER_L_OUTPUT].setChannels(1);
		outputs[MASTER_R_OUTPUT].setChannels(1);
		outputs[MASTER_L_OUTPUT].setVoltage(safeLimiter(mixL));
		outputs[MASTER_R_OUTPUT].setVoltage(safeLimiter(mixR));
		
		// Protection anti-dénormaux sur les VU-mètres Master
		vuMasterL = (std::fabs(mixL) > vuMasterL) ? std::fabs(mixL) : ((vuMasterL > 1e-7f) ? vuMasterL * vuDecay : 0.f);
		vuMasterR = (std::fabs(mixR) > vuMasterR) ? std::fabs(mixR) : ((vuMasterR > 1e-7f) ? vuMasterR * vuDecay : 0.f);

		// --- Sorties Sends ---
		for (int s = 0; s < NUM_SENDS; s++) {
			if (outputs[SEND_L_OUTPUT + s].isConnected() || outputs[SEND_R_OUTPUT + s].isConnected()) {
				const float k = smoothSendMaster[s];
				const float sl = safeLimiter(sendL[s] * k);
				const float sr = safeLimiter(sendR[s] * k);
				outputs[SEND_L_OUTPUT + s].setChannels(1);
				outputs[SEND_R_OUTPUT + s].setChannels(1);
				outputs[SEND_L_OUTPUT + s].setVoltage(sl);
				outputs[SEND_R_OUTPUT + s].setVoltage(sr);

				const float spk = std::max(std::fabs(sl), std::fabs(sr));
				sendVu[s] = (spk > sendVu[s]) ? spk : ((sendVu[s] > 1e-7f) ? sendVu[s] * vuDecay : 0.f);
			} else {
				sendVu[s] = (sendVu[s] > 1e-7f) ? sendVu[s] * vuDecay : 0.f;
			}
		}

		// --- Lights ---
		if (lightDivider.process()) {
			for (int ch = 0; ch < NUM_CH; ch++) {
				lights[MUTE_LIGHT + ch].setBrightness(params[MUTE_PARAM + ch].getValue() > 0.5f ? 1.f : 0.f);
				lights[SOLO_LIGHT + ch].setBrightness(params[SOLO_PARAM + ch].getValue() > 0.5f ? 1.f : 0.f);
				for (int k = 0; k < NUM_VU; k++)
					lights[VU_LIGHT + ch * NUM_VU + k].setBrightness(vu[ch] >= VU_THRESH[k] ? 1.f : 0.f);
			}
			for (int s = 0; s < NUM_SENDS; s++) {
				for (int k = 0; k < NUM_VU; k++)
					lights[SEND_VU_LIGHT + s * NUM_VU + k].setBrightness(sendVu[s] >= VU_THRESH[k] ? 1.f : 0.f);
			}
			for (int k = 0; k < NUM_VU; k++) {
				lights[MASTER_VU_L_LIGHT + k].setBrightness(vuMasterL >= VU_THRESH[k] ? 1.f : 0.f);
				lights[MASTER_VU_R_LIGHT + k].setBrightness(vuMasterR >= VU_THRESH[k] ? 1.f : 0.f);
			}
		}
	}
};

struct MixSlider : app::SvgSlider {
	MixSlider() {
		using namespace layout;
		setBackgroundSvg(window::Svg::load(asset::plugin(pluginInstance, "res/MixSliderBg.svg")));
		setHandleSvg(window::Svg::load(asset::plugin(pluginInstance, "res/MixSliderHandle.svg")));
		const float x = (SL_W - SH_W) * 0.5f;
		maxHandlePos = mm2px(Vec(x, 0.4f));
		minHandlePos = mm2px(Vec(x, SL_H - SH_H - 0.4f));
	}
};

struct MixKnob : app::SvgKnob {
	MixKnob() {
		minAngle = -0.83f * M_PI;
		maxAngle = 0.83f * M_PI;
		setSvg(window::Svg::load(asset::plugin(pluginInstance, "res/MixKnob.svg")));
	}
};

template <int N>
struct SendKnob : app::SvgKnob {
	SendKnob() {
		minAngle = -0.83f * M_PI;
		maxAngle = 0.83f * M_PI;
		setSvg(window::Svg::load(asset::plugin(pluginInstance, "res/MixTrim" + std::to_string(N) + ".svg")));
	}
};

struct MixMatrix8x4Widget : ModuleWidget {
	template <template <typename> class TLight>
	void addVuColumn(MixMatrix8x4* module, float x, float y0, float step, int firstLight) {
		for (int k = 0; k < NUM_VU; k++) {
			const Vec p = mm2px(Vec(x, y0 + step * k));
			const int id = firstLight + k;
			if (k == 0)
				addChild(createLightCentered<TLight<RedLight>>(p, module, id));
			else if (k < 3)
				addChild(createLightCentered<TLight<YellowLight>>(p, module, id));
			else
				addChild(createLightCentered<TLight<GreenLight>>(p, module, id));
		}
	}

	void addSendKnob(MixMatrix8x4* module, int send, float x, float y, int paramId) {
		const Vec p = mm2px(Vec(x, y));
		switch (send) {
			case 0:  addParam(createParamCentered<SendKnob<1>>(p, module, paramId)); break;
			case 1:  addParam(createParamCentered<SendKnob<2>>(p, module, paramId)); break;
			default: addParam(createParamCentered<SendKnob<3>>(p, module, paramId)); break;
		}
	}

	MixMatrix8x4Widget(MixMatrix8x4* module) {
		using namespace layout;
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/MixMatrix8x4.svg")));

		for (int i = 0; i < NUM_CH; i++) {
			const float c = cx(i);
			if (i < NUM_STEREO) {
				addInput(createInputCentered<PJ301MPort>(mm2px(Vec(c, Y_JACK1)), module, MixMatrix8x4::IN_L_INPUT + i));
				addInput(createInputCentered<PJ301MPort>(mm2px(Vec(c, Y_JACK2)), module, MixMatrix8x4::IN_R_INPUT + i));
			}
			else {
				addInput(createInputCentered<PJ301MPort>(mm2px(Vec(c, Y_JACK_MONO)), module, MixMatrix8x4::IN_L_INPUT + i));
			}

			addParam(createParamCentered<MixKnob>(mm2px(Vec(c, Y_GAIN)), module, MixMatrix8x4::GAIN_PARAM + i));
			for (int s = 0; s < NUM_SENDS; s++)
				addSendKnob(module, s, c, Y_SEND[s], MixMatrix8x4::SEND_PARAM + s * NUM_CH + i);
			addParam(createParamCentered<MixKnob>(mm2px(Vec(c, Y_PAN)), module, MixMatrix8x4::PAN_PARAM + i));

			addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<RedLight>>>(
			    mm2px(Vec(c - BTN_DX, Y_BTN)), module, MixMatrix8x4::MUTE_PARAM + i, MixMatrix8x4::MUTE_LIGHT + i));
			addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<YellowLight>>>(
			    mm2px(Vec(c + BTN_DX, Y_BTN)), module, MixMatrix8x4::SOLO_PARAM + i, MixMatrix8x4::SOLO_LIGHT + i));

			addParam(createParamCentered<MixSlider>(mm2px(Vec(c + FADER_DX, Y_FADER)), module, MixMatrix8x4::LEVEL_PARAM + i));
			addVuColumn<TinyLight>(module, c + VU_DX, Y_VU0, VU_STEP, MixMatrix8x4::VU_LIGHT + i * NUM_VU);
		}

		// Colonnes Sends avec leurs sorties, trimpots et nouveaux VU-mètres dessous
		for (int s = 0; s < NUM_SENDS; s++) {
			const float x = send_cx(s);
			addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(x, Y_JACK1)), module, MixMatrix8x4::SEND_L_OUTPUT + s));
			addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(x, Y_JACK2)), module, MixMatrix8x4::SEND_R_OUTPUT + s));
			addSendKnob(module, s, x, Y_GAIN, MixMatrix8x4::SEND_MASTER_PARAM + s);
			addVuColumn<TinyLight>(module, x, Y_SEND_VU0, SEND_VU_STEP, MixMatrix8x4::SEND_VU_LIGHT + s * NUM_VU);
		}

		// Section Master repositionnée (Gain à gauche, Sorties à droite, Label entre les deux)
		addParam(createParamCentered<MixKnob>(mm2px(Vec(X_MASTER, Y_MGAIN)), module, MixMatrix8x4::MASTER_PARAM));
		addVuColumn<TinyLight>(module, X_MVU_L, MVU_Y0, VU_STEP, MixMatrix8x4::MASTER_VU_L_LIGHT);
		addVuColumn<TinyLight>(module, X_MVU_R, MVU_Y0, VU_STEP, MixMatrix8x4::MASTER_VU_R_LIGHT);

		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(X_MOUT, MY_OUT1)), module, MixMatrix8x4::MASTER_L_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(X_MOUT, MY_OUT2)), module, MixMatrix8x4::MASTER_R_OUTPUT));
	}
};

Model* modelMixMatrix8x4 = createModel<MixMatrix8x4, MixMatrix8x4Widget>("MixMatrix8x4");