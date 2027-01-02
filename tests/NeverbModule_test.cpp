// Neverb - the module itself (scenes, patch, clock, FREEZE, CV), outside the Rack window.
// Needs libRack (RACK = Rack SDK); does not open Rack nor touch its user folder. On one line:
//   g++ -std=c++11 -O1 -march=nehalem -D_USE_MATH_DEFINES -DARCH_X64 -DARCH_WIN -I src -I RACK/include -I RACK/dep/include
//       tests/NeverbModule_test.cpp -L RACK -lRack -o neverb_module_test
// Run it with the folder of Rack.exe first in PATH (libRack.dll).
#include <engine/Engine.hpp>  // before rack.hpp, which forbids creating an engine
#include <context.hpp>
#include "../src/Neverb.cpp"

Plugin* pluginInstance = nullptr;
static int checks = 0, fails = 0;
static void check(bool ok, const char* what) {
	checks++;
	if (!ok) {
		fails++;
		printf("  FAIL %s\n", what);
	}
}
static bool near(float a, float b, float e = 1e-5f) { return std::fabs(a - b) <= e; }
typedef Neverb N;
struct Rig {
	N m;
	int64_t frame = 0;
	float peak = 0.f;
	Rig() {
		Module::SampleRateChangeEvent e;
		e.sampleRate = 48000.f;
		e.sampleTime = 1.f / 48000.f;
		m.onSampleRateChange(e);
	}
	void run(float seconds, float in = 0.f) {
		Module::ProcessArgs a;
		a.sampleRate = 48000.f;
		a.sampleTime = 1.f / 48000.f;
		peak = 0.f;
		for (int i = 0; i < (int)(seconds * 48000.f); i++) {
			a.frame = frame++;
			m.inputs[N::L_INPUT].setVoltage(in * std::sin(i * .05f));
			m.process(a);
			peak = std::max(peak, std::fabs(m.outputs[N::L_OUTPUT].getVoltage()));
		}
	}
	void plug(int input, float v) {
		m.inputs[input].channels = 1;
		m.inputs[input].setVoltage(v);
	}
	void press(int s, float seconds) {
		m.params[N::SCENE_PARAM + s].setValue(1.f);
		run(seconds);
		m.params[N::SCENE_PARAM + s].setValue(0.f);
		run(.01f);
	}
	float at(int p) { return m.params[p].getValue(); }
	bool plays(int s) {
		bool ok = m.scene == s;
		for (int i = 0; i < N::VALUES; i++)
			ok = ok && (i == N::MIX_PARAM || near(at(i), neverb::factoryScene(s, i)));
		return ok;
	}
};

int main() {
	setvbuf(stdout, NULL, _IONBF, 0);
	contextSet(new Context);  // the texts of the parameters read them through the engine
	APP->engine = new engine::Engine;
	{
		Rig r;
		r.plug(N::L_INPUT, 0.f);
		r.run(.05f);
		check(r.plays(0), "a new module plays scene 1");
		check(near(r.at(N::MIX_PARAM), .3f), "MIX of a new module");
		check(near(r.m.engine.p.decay, 3.f, .001f) && near(r.m.engine.p.lowCut, 90.f, .1f), "the sound of scene 1");
		r.m.params[N::MIX_PARAM].setValue(.8f);
		r.m.params[N::MOD_PARAM].setValue(.77f);
		r.m.params[N::FREEZE_PARAM].setValue(1.f);
		r.press(5, .1f);
		check(r.plays(5) && near(r.m.engine.p.decay, 7.f, .01f), "press: scene 6");
		check(r.at(N::MIX_PARAM) == .8f && r.at(N::FREEZE_PARAM) == 1.f && r.m.engine.p.freeze, "MIX and FREEZE are common");
		r.m.params[N::FREEZE_PARAM].setValue(0.f);
		r.press(0, .1f);
		check(r.at(N::MOD_PARAM) == .77f, "a knob move is kept in its scene");
		r.press(4, .8f);
		check(r.m.scene == 0 && r.m.scenes[4][N::MOD_PARAM] == .77f, "long press copies, same scene playing");

		r.plug(N::SCENE_INPUT, 7.f);
		r.run(.01f);
		check(r.plays(6), "7 V: scene 7");
		r.press(2, .1f);
		check(r.m.scene == 2, "free between two orders");
		r.plug(N::SCENE_INPUT, 0.f);
		r.run(.01f);
		check(r.m.scene == 2, "0 V: no order");

		// Patch: saved and loaded in another module, the knobs first like Rack
		r.m.params[N::SIZE_PARAM].setValue(.33f);
		json_t* j = r.m.dataToJson();  // before the module has run again: the knobs count
		r.run(.01f);
		Rig q;
		for (int i = 0; i < N::PARAMS_LEN; i++)
			q.m.params[i].setValue(r.at(i));
		q.m.dataFromJson(j);
		json_decref(j);
		q.run(.01f);
		bool same = q.m.scene == 2;
		for (int s = 0; s < 8; s++)
			for (int i = 0; i < N::VALUES; i++)
				same = same && (i == N::MIX_PARAM || near(q.m.scenes[s][i], r.m.scenes[s][i], 1e-6f));
		check(same && q.at(N::SIZE_PARAM) == .33f && q.at(N::MIX_PARAM) == .8f, "patch saved and loaded");
	}
	{
		// A patch whose knobs are all on their defaults is not a new module
		Rig a;
		a.run(.01f);
		for (int i = 0; i < N::VALUES; i++)
			a.m.params[i].setValue(a.m.paramQuantities[i]->getDefaultValue());
		a.run(.01f);
		json_t* j = a.m.dataToJson();
		Rig b;
		b.m.dataFromJson(j);
		json_decref(j);
		b.run(.01f);
		check(near(b.at(N::DECAY_PARAM), .5f) && near(b.at(N::SIZE_PARAM), .5f), "patch on the default settings");
		// A preset without scenes, loaded before the first step
		Rig c;
		c.m.params[N::SIZE_PARAM].setValue(.9f);
		c.run(.01f);
		check(c.at(N::SIZE_PARAM) == .9f && c.m.scenes[0][N::SIZE_PARAM] == .9f, "knobs already set are kept");
		// What Initialize does; Module::onReset() itself needs the engine of Rack
		c.m.scene = 3;
		c.m.startAgain();
		c.run(.01f);
		check(c.plays(0), "Initialize: factory scenes");
	}
	{
		Rig r;
		json_t* j = json_pack("{s:i,s:[[i,i],s]}", "scene", 99, "scenes", 1, 2, "x");
		r.m.dataFromJson(j);
		json_decref(j);
		r.run(.05f);
		check(r.m.scene == 7 && near(r.m.scenes[1][N::SIZE_PARAM], .10f), "broken data ignored");
	}
	{
		// FREEZE gate: held, then released
		Rig r;
		r.plug(N::L_INPUT, 0.f);
		r.run(.01f);
				r.m.params[N::MIX_PARAM].setValue(1.f);
		r.run(2.f, 5.f);
		r.plug(N::FREEZE_INPUT, 5.f);
		r.run(1.f);
		r.run(1.f);
		const float before = r.peak;
		r.run(8.f);
		r.run(1.f);
		printf("  frozen: %.2f V, 9 s later %.2f V\n", before, r.peak);
		check(before > .1f && r.peak > .7f * before && r.peak < 1.4f * before, "the gate holds the tail");
		check(r.m.lights[N::FREEZE_LIGHT + 2].getBrightness() == 1.f, "its light");
		r.plug(N::FREEZE_INPUT, 0.f);
		r.run(6.f);
		r.run(.5f);
		check(!r.m.engine.p.freeze && r.peak < .03f * before, "released: it dies");
		r.run(1.f, 5.f);
		r.m.clearAsked = true;
		r.run(.01f);
		r.run(.1f);
		check(r.peak < 1e-4f, "Clear the reverb");
	}
	{
		// CV, also out of range or broken
		Rig r;
		r.run(.01f);
		r.plug(N::DECAY_INPUT, 10.f);
		r.plug(N::SIZE_INPUT, -10.f);
		r.plug(N::LOW_CUT_INPUT, NAN);
		r.plug(N::HIGH_CUT_INPUT, -2.f);
		r.run(.01f);
		check(near(r.m.engine.p.decay, 20.f, .01f) && r.m.engine.p.size == 0.f, "CV: full range, clamped");
		check(near(r.m.engine.p.lowCut, 90.f, .1f), "broken CV: the knob");
		check(near(r.m.engine.p.highCut, 11000.f * std::pow(60.f, -.2f), 5.f), "CV: -2 V");
		r.plug(N::L_INPUT, 0.f);
		r.run(.5f, 5.f);
		check(std::isfinite(r.peak) && r.peak < 12.f, "sound with broken CV");
	}
	{
		// Clock: sixteenths at 120 BPM; scenes called while it plays stay bounded
		Rig r;
		r.plug(N::L_INPUT, 0.f);
		r.m.inputs[N::CLOCK_INPUT].channels = r.m.inputs[N::SCENE_INPUT].channels = 1;
		r.run(.01f);
		r.m.params[N::PRE_DELAY_PARAM].setValue(5.f / 8.f);
		float pk = 0.f;
		for (int i = 0; i < 128; i++) {
			if (i >= 32)
				r.m.inputs[N::SCENE_INPUT].setVoltage(1.f + i / 4 * 5 % 8);
			r.m.inputs[N::CLOCK_INPUT].setVoltage(5.f);
			r.run(.01f, 5.f);
			pk = std::max(pk, r.peak);
			r.m.inputs[N::CLOCK_INPUT].setVoltage(0.f);
			r.run(.115f, i % 3 ? 0.f : 5.f);
			pk = std::max(pk, r.peak);
			if (i == 31) {
				check(near(r.m.clock.bpm, 120.f, .5f) && near(r.m.engine.p.preDelay, .125f, .001f), "clock: 1/16 at 120 BPM");
				check(r.m.paramQuantities[N::PRE_DELAY_PARAM]->getDisplayValueString() == "1/16", "shown as a division");
			}
		}
		printf("  scenes called on every beat: peak %.1f V\n", pk);
		check(pk > 1.f && pk <= 12.f, "bounded");
	}
	{
		// Texts
		Rig r;
		r.run(.01f);
		ParamQuantity* q = r.m.paramQuantities[N::HIGH_CUT_PARAM];
		q->setValue(1.f);
		check(q->getDisplayValueString() == "open" && q->getUnit() == "", "HIGH CUT open");
		q = r.m.paramQuantities[N::DECAY_PARAM];
		q->setDisplayValueString("7");
		check(q->getDisplayValueString() == "7.00", "DECAY typed");
		q = r.m.paramQuantities[N::LATE_PARAM];
		q->setDisplayValueString("20 / 80");
		check(near(q->getValue(), .8f) && q->getDisplayValueString() == "20 / 80", "EARLY / LATE typed");
		q = r.m.paramQuantities[N::PRE_DELAY_PARAM];
		q->setDisplayValueString("45");
		check(q->getDisplayValueString() == "45 ms", "PRE-DELAY typed");
	}
	printf("%d checks, %d failed\n", checks, fails);
	return fails != 0;
}
