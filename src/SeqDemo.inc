// Song shown by SeqFM, SeqTwine and SeqSampler when they have no module: module browser of Rack and
// screenshots of the VCV Library. Included by SeqMousePanel.inc (VCV Rack only).
// A module of its own, outside the engine, is brought into a state worth showing with the gestures of
// the mouse: eight tracks playing, a step held on the selected one, the page of the sound.
namespace {

#ifdef SEQ_SAMPLING
// mono sample made here: kind 0 = drum loop, else a decaying tone
sq::Sample* demoSample(int kind, const char* name) {
    const float rate = 48000.f;
    sq::Sample* s = new sq::Sample;
    s->frames = kind ? 24000 : 96000;
    s->rate = rate;
    s->name = name;
    s->data.resize((size_t)s->frames);
    sq::Rng g;
    g.seed(77u + kind);
    static const float hit[16] = {1.f, 0.f, 0.3f, 0.f, 0.8f, 0.f, 0.25f, 0.5f, 0.3f, 0.7f, 0.9f, 0.f, 0.85f, 0.2f, 0.35f, 0.55f};
    for (int i = 0; i < s->frames; i++) {
        float x;
        if (kind) {
            const float t = i / rate;
            x = 0.85f * std::exp(-t * (4.f + 2.f * kind)) * std::sin(6.2831853f * 70.f * kind * t);
        } else {
            const int k = i / 6000;
            const float t = (i % 6000) / rate;
            x = hit[k] * std::exp(-t * (k % 4 ? 38.f : 20.f)) * (k % 8 == 0 ? std::sin(6.2831853f * 60.f * t) : 2.f * g.uniform() - 1.f);
        }
        s->data[(size_t)i] = (int16_t)(x * 32000.f);
    }
    s->computePeaks();
    return s;
}
#endif

SEQ_MODULE* newDemo() {
    typedef sq::Control C;
    SEQ_MODULE* m = new SEQ_MODULE;
    demoThreads(m);
    sq::Seq& q = m->seq;
    C& c = m->ctrl;
    q.rng.seed(7);
    q.set(sq::P_SCALE, 0, 2);                                       // minor
    static const struct { const char* steps; } groove[sq::kTracks] = {
        {"x..x..x.x..x..x.x..x..x.x.x.x..x"}, {"x...x...x...x..."}, {"....x.......x..x"}, {"..x...x...x...xx"},
        {"x......x..x....."}, {"x..............."}, {"..x..x....x..x.."}, {"........x......."}};
    static const int notes[8] = {0, 3, 4, 7, 2, 0, 6, 4};           // degrees
#if defined(SEQ_SAMPLING)
    static const char* names[sq::kTracks] = {"BREAK 120", "KICK", "SNARE", "HAT", "BASS", "PAD", "PLUCK", "VOX"};
    for (int t = 0; t < sq::kTracks; t++) {
        m->pool.slot[t].store(demoSample(t, names[t]));
        q.set(sq::P_SMPL, t, t + 1);
    }
#else
    sq::loadFactoryPool(m->pool);
    for (int t = 0; t < sq::kTracks; t++) c.loadSound(kDemoSounds[t], t, false);
#endif
    for (int t = 0; t < sq::kTracks; t++) {
        const int n = (int)std::strlen(groove[t].steps);
        q.set(sq::P_LAST, t, n - 1);
        for (int s = 0, hits = 0; s < n; s++) {
            if (groove[t].steps[s] != 'x') continue;
            q.stepOn(t, s);
            if (!t || t > 3) q.set(sq::P_NOTE, t, sq::clampValue(sq::P_NOTE, notes[(hits++ + t) % 8] - sq::def(sq::P_NOTE).offset), s);
        }
    }
    static const int locked[3] = {6, 14, 24};                       // parameter locks: amber steps
    for (int k = 0; k < 3; k++) q.set(sq::P_CUT, 0, 40 + 25 * k, locked[k]);
    demoMouse(c, C::MW_PAGE, C::MA_DOWN, kDemoPage);
    demoMouse(c, C::MW_PAGE, C::MA_UP, kDemoPage);
    demoMouse(c, C::MW_PAD, C::MA_HOLD, 14);
    demoPlay(m, 1.42f);                                             // a note of the selected track is sounding
    return m;
}

}  // namespace
