// ZoneVCO : sons d'usine, dans les banques 1 à 4 d'un module neuf (basses, cloches, voyelles, sons sales).
// Presque tous réagissent à TRIG (enveloppe interne) ; une partie a une forme B, à jouer avec MORPH.
#pragma once
#include "ZoneVCOControl.hpp"

namespace zvco {

inline void factoryBank(Bank& bank) {
	bank = Bank();
	int n = 0;
	Sound* s = nullptr;
	// largeur : 0.59 = zone normale ; +0.137 = deux fois plus large
	auto add = [&](const char* name) { Preset& p = bank.p[n++]; p.used = true; std::snprintf(p.name, sizeof(p.name), "%s", name); s = &p.s; };
	auto z = [&](int ab, int i, int src, float width, float level, int rep = 0, int treat = TREAT_OFF, float amt = 0.f) {
		Zone& q = s->z[ab][i - 1];
		q.src = src; q.width = width; q.level = level; q.repeat = rep; q.treat = treat; q.amt = amt;
	};
	auto same = [&]() { for (int i = 0; i < kZones; ++i) s->z[1][i] = s->z[0][i]; };
	auto all = [&](int src) { for (int i = 0; i < kZones; ++i) s->z[0][i].src = src; };
	auto mod = [&](int i, float m, int dest = DEST_AMT, float in = 0.f) { s->mod[i - 1] = m; s->dest[i - 1] = dest; s->intr[i - 1] = in; };
	auto fm = [&](float ratio, float lin, float env) { s->ratio = std::log2(ratio); s->fmLin = lin; s->envFm = env; };
	const float W = kWidthDefault;

	// ---- 1 : basses
	add("Rubber"); s->smooth = .3f; z(0, 4, SRC_SINE, W, 1.f, 0, TREAT_FOLD, .08f); same(); z(1, 2, SRC_TRI, .7f, 1.f, 1); mod(4, .6f); s->decay = .35f;
	add("Quarter"); all(SRC_SAW); s->smooth = .12f; z(0, 3, SRC_SAW, .5f, .8f, 1); same(); z(1, 1, SRC_PULSE, .7f, .9f); mod(3, .45f, DEST_WIDTH); s->decay = .25f;
	add("Sub Fold"); s->smooth = .2f; s->fold = .06f; s->envFold = .35f; s->decay = .5f; same(); z(1, 3, SRC_SINE, .75f, 1.f, 1);
	add("Hollow"); s->smooth = .4f; z(0, 1, SRC_PULSE, .6f, .9f); z(0, 2, SRC_TRI, .45f, .4f); z(0, 3, SRC_PULSE, .6f, .9f); z(0, 4, SRC_TRI, .45f, .4f); same(); z(1, 1, SRC_PULSE, .3f, .9f); mod(1, .4f, DEST_WIDTH); s->decay = .8f;
	add("Growl"); s->smooth = .25f; fm(1.f, .5f, .25f); z(0, 3, SRC_SINE, .65f, 1.f, 0, TREAT_FOLD, .35f); same(); z(1, 3, SRC_SAW, .65f, 1.f, 2, TREAT_FOLD, .5f); mod(3, .3f, DEST_AMT, .3f); s->decay = .4f;
	add("Pluck"); s->smooth = .3f; z(0, 1, SRC_SINE, .45f, 1.f, 1); same(); fm(2.f, .05f, .4f); s->decay = .18f;
	add("Brass"); all(SRC_SAW); s->smooth = .35f; s->fold = .03f; s->envFold = .22f; s->attack = .04f; s->decay = .9f; same(); z(1, 2, SRC_SAW, .4f, 1.f, 1);
	add("Wide Tri"); all(SRC_TRI); s->smooth = .15f; z(0, 1, SRC_TRI, .85f, 1.f); same(); z(1, 3, SRC_TRI, .85f, 1.f); z(1, 1, SRC_TRI, .4f, 1.f); mod(1, -.3f, DEST_WIDTH); s->decay = .6f;

	// ---- 2 : cloches et métal
	add("Bell"); fm(3.5f, .15f, .4f); s->decay = 2.5f; same(); z(1, 2, SRC_SINE, W, .7f, 2);
	add("Glass"); fm(7.f, .08f, .18f); s->smooth = .5f; z(0, 2, SRC_SINE, .5f, .6f, 2); same(); z(1, 4, SRC_SINE, .5f, .6f, 4); s->decay = 1.8f;
	add("Tin"); fm(4.f / 3.f, .5f, .5f); s->smooth = .3f; z(0, 4, SRC_SINE, .5f, .8f, 3); same(); s->decay = .6f;
	add("Gong"); fm(5.f / 3.f, .8f, .45f); s->smooth = .4f; s->attack = .01f; s->decay = 5.f; same(); z(1, 1, SRC_SINE, .7f, 1.f, 0, TREAT_FOLD, .3f);
	add("Ring Bar"); fm(2.5f, 0.f, .1f); s->am = .9f; s->smooth = .4f; z(0, 1, SRC_SINE, .7f, 1.f); same(); z(1, 3, SRC_TRI, .5f, 1.f, 1); s->decay = 1.f;
	add("Chime"); fm(5.f, .2f, .3f); s->am = .25f; s->smooth = .5f; same(); z(1, 3, SRC_SINE, .4f, .8f, 3); s->decay = 3.f;
	add("Wood"); fm(1.5f, .02f, .6f); s->smooth = .4f; z(0, 2, SRC_TRI, .5f, 1.f); same(); s->decay = .09f;
	add("Crystal"); fm(9.f, .04f, .12f); s->smooth = .6f; z(0, 1, SRC_SINE, .45f, .7f, 1); z(0, 3, SRC_SINE, .45f, .7f, 3); same(); z(1, 3, SRC_SINE, .45f, .7f, 6); s->decay = 2.2f;

	// ---- 3 : voyelles (zones étroites répétées = formants)
	add("Ah"); s->smooth = .5f; z(0, 1, SRC_SINE, .6f, 1.f, 3); z(0, 2, SRC_SINE, .65f, .45f, 1); z(0, 3, SRC_SINE, .7f, .35f); z(0, 4, SRC_SINE, .7f, .3f); same(); z(1, 1, SRC_SINE, .5f, 1.f, 6); mod(1, .15f, DEST_WIDTH); s->decay = .8f;
	add("Oh"); s->smooth = .6f; z(0, 1, SRC_SINE, .65f, 1.f, 1); z(0, 3, SRC_SINE, .75f, .5f); z(0, 4, SRC_SINE, .7f, .3f); same(); z(1, 1, SRC_SINE, .6f, 1.f, 3);
	add("Ee"); s->smooth = .5f; z(0, 1, SRC_SINE, .55f, .8f, 7); z(0, 2, SRC_SINE, .65f, .6f); same(); z(1, 1, SRC_SINE, .7f, 1.f, 1); mod(1, .2f, DEST_LEVEL); s->decay = .6f;
	add("Ah to Ee"); s->smooth = .5f; z(0, 1, SRC_SINE, .62f, 1.f, 3); z(0, 2, SRC_SINE, .65f, .4f, 1); z(0, 4, SRC_SINE, .7f, .3f); same(); z(1, 1, SRC_SINE, .52f, .8f, 7); z(1, 2, SRC_SINE, .65f, .5f);
	add("Talk"); s->smooth = .5f; z(0, 1, SRC_SINE, .4f, 1.f, 4); z(0, 3, SRC_SINE, .7f, .5f); same(); z(1, 1, SRC_SINE, .4f, 1.f, 7); mod(1, .35f, DEST_WIDTH); s->attack = .05f; s->decay = .5f;
	add("Nasal"); s->smooth = .4f; z(0, 1, SRC_PULSE, .4f, 1.f); z(0, 2, SRC_SINE, .55f, .7f, 5); same(); z(1, 2, SRC_SINE, .55f, .7f, 2);
	add("Throat"); s->smooth = .45f; z(0, 1, SRC_SINE, .6f, 1.f, 2, TREAT_FOLD, .12f); z(0, 3, SRC_SINE, .7f, .5f); same(); z(1, 3, SRC_SINE, .6f, .8f, 2); mod(1, .3f, DEST_AMT, .12f); fm(.5f, 0.f, 0.f); s->decay = .7f;
	add("Mirror Pad"); s->smooth = .6f; z(0, 2, SRC_SINE, .65f, 1.f, 1, TREAT_MIRROR, .2f); z(0, 4, SRC_TRI, .6f, .9f, 0, TREAT_MIRROR, .1f); same(); z(1, 2, SRC_SINE, .65f, 1.f, 3, TREAT_MIRROR, .7f); mod(2, .6f); s->attack = .8f; s->decay = 4.f;

	// ---- 4 : sales
	add("Crushed"); s->smooth = .1f; z(0, 1, SRC_SINE, W, 1.f, 0, TREAT_CRUSH, .75f); z(0, 3, SRC_SINE, W, 1.f, 0, TREAT_CRUSH, .9f); same(); z(1, 3, SRC_SAW, W, 1.f, 2, TREAT_CRUSH, .9f); mod(1, -.5f); s->decay = .5f;
	add("Noise Tap"); s->smooth = .2f; z(0, 4, SRC_NOISE, .5f, .3f, 0); same(); z(1, 2, SRC_NOISE, .6f, .9f); mod(4, .7f, DEST_LEVEL); s->decay = .12f;
	add("Torn"); all(SRC_SAW); s->smooth = 0.02f; z(0, 2, SRC_PULSE, .5f, -.8f); z(0, 4, SRC_TRI, .6f, 1.f, 2); same(); z(1, 1, SRC_NOISE, .6f, .8f); mod(4, .4f, DEST_WIDTH); s->decay = .7f;
	add("TZ Rage"); fm(1.5f, 1.8f, .5f); s->smooth = .2f; z(0, 1, SRC_TRI, .65f, 1.f, 0, TREAT_FOLD, .25f); same(); z(1, 4, SRC_SAW, .6f, 1.f, 1); s->decay = .8f;
	add("All Folds"); for (int i = 1; i <= 4; ++i) { z(0, i, SRC_SINE, W, 1.f, 0, TREAT_FOLD, .15f * (float) i); mod(i, .25f); } s->smooth = .2f; same(); z(1, 1, SRC_SAW, .7f, 1.f, 1, TREAT_FOLD, .6f); s->fold = .1f; s->decay = .9f;
	add("Zone FM"); s->smooth = .25f; fm(2.f, 0.f, 0.f); z(0, 2, SRC_SINE, .65f, 1.f, 0, TREAT_FOLD, .3f); z(0, 4, SRC_SINE, .65f, 1.f, 0, TREAT_FOLD, .3f); same(); z(1, 2, SRC_SINE, .65f, 1.f, 3, TREAT_FOLD, .3f); mod(2, .2f, DEST_AMT, .5f); mod(4, .2f, DEST_AMT, -.5f); s->decay = .6f;
	add("Ring Mud"); all(SRC_SAW); fm(.5f, .6f, .2f); s->am = 1.f; s->smooth = .2f; same(); z(1, 3, SRC_PULSE, .7f, .9f, 1); s->decay = .6f;
	add("Broken"); s->smooth = .05f; z(0, 1, SRC_PULSE, .4f, 1.f); z(0, 2, SRC_SINE, .6f, -.9f, 5, TREAT_CRUSH, .6f); z(0, 3, SRC_TRI, .5f, .8f, 0, TREAT_MIRROR, 1.f); z(0, 4, SRC_NOISE, .5f, .6f); same(); z(1, 2, SRC_SINE, .6f, .9f, 1); mod(2, -.4f, DEST_WIDTH); s->decay = .4f;
	for (int i = 0; i < n; ++i) sanitize(bank.p[i].s);
}

} // namespace zvco
