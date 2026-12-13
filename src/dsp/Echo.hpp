#pragma once
#include <cmath>
#include <vector>

namespace twin {

// Echo / resonateur : retard = periode de OSC2 (lissee), boucle a e = 1.
struct Echo {
	std::vector<float> buf;
	int size, w;
	float dsm, coef, dcx, dcy, dcR;

	Echo() : size(0), w(0), dsm(100.f), coef(0.001f), dcx(0.f), dcy(0.f), dcR(0.999f) {}

	// A appeler au constructeur ou dans onSampleRateChange (jamais dans process).
	void setup(float fs) {
		size = (int)(2.f * fs) + 8;
		buf.assign((size_t)size, 0.f);
		w = 0;
		coef = 1.f - std::exp(-1.f / (0.03f * fs));
		dcR = 1.f - 2.f * 3.14159265f * 10.f / fs;
		dsm = 0.01f * fs;
		dcx = dcy = 0.f;
	}

	float process(float x, float e, float delaySamples) {
		float maxD = (float)(size - 4);
		if (delaySamples < 2.f)
			delaySamples = 2.f;
		if (delaySamples > maxD)
			delaySamples = maxD;
		dsm += coef * (delaySamples - dsm);
		float r = (float)w - dsm;
		if (r < 0.f)
			r += (float)size;
		int i0 = (int)r;
		float fr = r - (float)i0;
		int i1 = i0 + 1;
		if (i0 >= size)
			i0 -= size;
		if (i1 >= size)
			i1 -= size;
		float d = buf[(size_t)i0] + (buf[(size_t)i1] - buf[(size_t)i0]) * fr;
		// bloqueur de DC dans la boucle
		float dd = d - dcx + dcR * dcy;
		dcx = d;
		dcy = dd;
		d = dd;
		if (e > 0.9f)
			d = 5.f * std::tanh(d * 0.2f);
		float y = (1.f - e) * x + e * d;
		buf[(size_t)w] = y;
		if (++w >= size)
			w = 0;
		return y;
	}
};

} // namespace twin
