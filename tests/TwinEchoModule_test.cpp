// Twin Echo - the module itself (scenes, patch, clock, CV), outside the Rack window.
// Needs libRack (RACK = Rack SDK); does not open Rack nor touch its user folder. On one line:
//   g++ -std=c++11 -O1 -march=nehalem -D_USE_MATH_DEFINES -DARCH_X64 -DARCH_WIN -I src -I RACK/include -I RACK/dep/include
//       tests/TwinEchoModule_test.cpp -L RACK -lRack -o twinecho_module_test
// Run it with the folder of Rack.exe first in PATH (libRack.dll).
#include "../src/TwinEcho.cpp"

Plugin* pluginInstance = nullptr;
static int checks = 0, fails = 0;
static void check(bool ok, const char* what) {
	checks++;
	if (!ok) {
		fails++;
		printf("  FAIL %s\n", what);
	}
}
typedef TwinEcho T;
struct Rig {
	T m;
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
			m.inputs[T::L_INPUT].setVoltage(in * std::sin(i * .05f));
			m.process(a);
			peak = std::max(peak, std::fabs(m.outputs[T::L_OUTPUT].getVoltage()));
		}
	}
	void plug(int input, float v) {
		m.inputs[input].channels = 1;
		m.inputs[input].setVoltage(v);
	}
	void press(int s, float seconds) {
		m.params[T::SCENE_PARAM + s].setValue(1.f);
		run(seconds);
		m.params[T::SCENE_PARAM + s].setValue(0.f);
		run(.01f);
	}
	float at(int p) { return m.params[p].getValue(); }
};

int main() {
	setvbuf(stdout, NULL, _IONBF, 0);
	const float (*F)[twinecho::SCENE_VALUES] = twinecho::FACTORY_SCENES;
	{
		Rig r;
		r.plug(T::L_INPUT, 0.f);
		r.run(.05f);
		check(r.m.scene == 0 && r.at(T::CROSS_PARAM) == 0.f, "starts on scene 1");
		r.m.params[T::MIX_PARAM].setValue(.8f);
		r.m.params[T::DRIVE_PARAM].setValue(.77f);
		r.press(1, .1f);
		check(r.m.scene == 1 && r.at(T::CROSS_PARAM) == 1.f && r.at(T::DRIVE_PARAM) == 0.f, "press: scene 2");
		check(r.at(T::MIX_PARAM) == .8f, "MIX is common");
		check(r.m.engine.p.cross == 1.f, "the sound follows");
		r.press(0, .1f);
		check(r.at(T::DRIVE_PARAM) == .77f, "a knob move is kept in its scene");
		r.press(4, .8f);
		check(r.m.scene == 0 && r.m.scenes[4][T::DRIVE_PARAM] == .77f, "long press copies, same scene playing");
		r.press(4, .1f);
		check(r.m.scene == 4 && r.at(T::DRIVE_PARAM) == .77f && r.at(T::HEAD_PARAM + 1) == 0.f, "the copy");

		// SCENE input: a new value acts, the scenes are free in between
		r.plug(T::SCENE_INPUT, 6.f);
		r.run(.01f);
		check(r.m.scene == 5 && r.at(T::HEAD_PARAM + 2) == 1.f && r.at(T::LINK_PARAM) == 0.f, "6 V: scene 6");
		r.press(2, .1f);
		check(r.m.scene == 2, "free between two orders");
		r.plug(T::SCENE_INPUT, 8.f);
		r.run(.01f);
		check(r.m.scene == 7, "8 V: scene 8");
		r.plug(T::SCENE_INPUT, 0.f);
		r.run(.01f);
		check(r.m.scene == 7, "0 V: no order");

		// Patch: saved and loaded in another module, the knobs first like Rack
		r.m.params[T::FEEDBACK_PARAM].setValue(.33f);
		json_t* j = r.m.dataToJson();  // before the module has run again: the knobs count
		r.run(.01f);
		Rig q;
		for (int i = 0; i < T::PARAMS_LEN; i++)
			q.m.params[i].setValue(r.at(i));
		q.m.dataFromJson(j);
		json_decref(j);
		q.run(.01f);
		bool same = q.m.scene == 7;
		for (int s = 0; s < 8; s++)
			for (int i = 0; i < twinecho::SCENE_VALUES; i++)
				same = same && (i == T::MIX_PARAM || std::fabs(q.m.scenes[s][i] - r.m.scenes[s][i]) < 1e-6f);
		check(same && q.at(T::FEEDBACK_PARAM) == .33f, "patch saved and loaded");
		// What Initialize does; Module::onReset() itself needs the engine of Rack
		q.m.factoryScenes();
		q.m.scene = 0;
		for (int i = 0; i < T::PARAMS_LEN; i++)
			q.m.params[i].setValue(q.m.paramQuantities[i]->getDefaultValue());
		q.run(.01f);
		check(q.m.scene == 0 && q.at(T::FEEDBACK_PARAM) == .4f && q.m.scenes[7][T::FEEDBACK_PARAM] == F[7][T::FEEDBACK_PARAM], "Initialize: factory scenes");
	}
	{
		// Patch of version 1.0
		Rig r;
		r.m.params[T::DRIVE_PARAM].setValue(.6f);
		r.m.params[T::FLUTTER_PARAM].setValue(.9f);
		json_t* j = json_pack("{s:i,s:b}", "clockResolution", 2, "cleanChange", 1);
		r.m.dataFromJson(j);
		json_decref(j);
		r.run(.01f);
		const float f = r.at(T::FLUTTER_PARAM);
		check(r.m.scene == 0 && r.m.scenes[0][T::DRIVE_PARAM] == .6f && r.m.engine.p.clean, "1.0 patch: its sound in scene 1");
		check(std::fabs(f * std::sqrt(f) * 2.4f - .9f * .6f) < 1e-3f, "1.0 patch: same flutter");
	}
	{
		// Broken data: ignored
		Rig r;
		json_t* j = json_pack("{s:i,s:[[i,i],s]}", "scene", 99, "scenes", 1, 2, "x");
		r.m.dataFromJson(j);
		json_decref(j);
		r.run(.05f);
		check(r.m.scene == 7 && r.m.scenes[1][T::CROSS_PARAM] == 1.f, "broken data");
	}
	{
		// Clock: sixteenths at 120 BPM; scenes called while it plays stay bounded
		Rig r;
		r.plug(T::L_INPUT, 0.f);
		r.m.inputs[T::CLOCK_INPUT].channels = r.m.inputs[T::SCENE_INPUT].channels = 1;
		float pk = 0.f;
		for (int i = 0; i < 128; i++) {
			if (i >= 32)
				r.m.inputs[T::SCENE_INPUT].setVoltage(1.f + i / 4 * 5 % 8);
			r.m.inputs[T::CLOCK_INPUT].setVoltage(5.f);
			r.run(.01f, 5.f);
			pk = std::max(pk, r.peak);
			r.m.inputs[T::CLOCK_INPUT].setVoltage(0.f);
			r.run(.115f, i % 3 ? 0.f : 5.f);
			pk = std::max(pk, r.peak);
			if (i == 31)
				check(std::fabs(r.m.clock.bpm - 120.f) < .5f && std::fabs(r.m.engine.p.timeL - .375f) < .002f, "clock: 1/8D at 120 BPM");
		}
		printf("  scenes called on every beat: peak %.1f V\n", pk);
		check(pk > 1.f && pk <= 12.f, "bounded");
		// Last head
		for (int h = 0; h < 3; h++)
			r.m.params[T::HEAD_PARAM + h].setValue(0.f);
		r.run(.01f);
		check(r.at(T::HEAD_PARAM) + r.at(T::HEAD_PARAM + 1) + r.at(T::HEAD_PARAM + 2) == 1.f, "one head stays on");
	}
	printf("%d checks, %d failed\n", checks, fails);
	return fails != 0;
}
