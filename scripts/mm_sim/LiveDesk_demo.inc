    // Demonstration set for the screens of the user guide, added to LiveDesk.cpp by
    // scripts/mm_sim/LiveDesk_screens.py for the time of a simulator build; never in a release.
    // 21.3 s are played at once through the real engine (internal clock, 120 BPM, bar = 2 s), then
    // everything stands still for the capture. Key "demo" of the patch: which screen.
    int demoScene = 0;
    bool demoDone = false;
    void demoTurn(int k, int from, int to) { ctrl.knobIn(k, from); ctrl.knobIn(k, to); }
    void runDemo() {
        demoDone = true;
        struct Press { float t; int loop; };
        static const Press presses[] = {
            {1.5f, 0}, {1.5f, 1}, {1.5f, 2}, {1.5f, 3}, {1.5f, 5},          // recorded from the bar at 2 s
            {3.5f, 3}, {5.5f, 1}, {9.5f, 0}, {9.5f, 2}, {17.5f, 5},         // 1, 2, 4, 4 and 8 bars
            {12.f, 2}, {13.5f, 4}, {21.2f, 7}};                             // overdub, recording, waiting for the bar
        static const float amp[ldk::kCh] = {1.2f, 0.8f, 1.6f, 0.9f, 1.f, 1.2f, 0.f, 0.5f};
        const int scene = demoScene, wantMode = ctrl.mode, wantPage = ctrl.page;
        ctrl.loopQuant = ldk::Q_BAR;
        ctrl.received = 1;
        for (int i = 0; i < 7; i++) ctrl.moved[24 + i] = true;
        const int frames = (int)(21.3f * desk.fs);
        size_t next = 0;
        for (int n = 0; n < frames; n++) {
            if (n % kCtrlDiv == 0) {
                const float t = n / desk.fs;
                while (next < sizeof(presses) / sizeof(presses[0]) && t >= presses[next].t) {
                    const int i = presses[next++].loop;
                    ctrl.bottomPress(i);
                    ctrl.bottomClear[i] = false;
                }
                if (n == kCtrlDiv * 25000) ctrl.setLoop(3, ldk::LS_STOP);
                if (scene == 5 && n == kCtrlDiv * 29000) { ctrl.setLatch(true); ctrl.topIn(3, true); ctrl.topIn(3, false); ctrl.topIn(5, true); ctrl.topIn(5, false); }
                if (scene == 5 && n == kCtrlDiv * 31000) { ctrl.latch = false; ctrl.topIn(0, true); ctrl.topIn(6, true); }
                if (scene == 5 && n == kCtrlDiv * 31500) ctrl.topIn(6, false);              // the delay still rings
                ctrl.tick(kCtrlDiv / desk.fs);
                for (int i = 0; i < ldk::kCh; i++) patched[i] = i != 6;
                desk.control(ctrl, patched);
            }
            float in[ldk::kCh][2], out[8];
            for (int i = 0; i < ldk::kCh; i++) {
                const float t = n / desk.fs, v = amp[i] * (0.75f + 0.25f * std::sin(0.9f * t + i)) * std::sin(6.2831853f * (55.f + 27.5f * i) * t);
                in[i][0] = in[i][1] = v;
            }
            desk.process(in, 0.f, 0.f, out);
        }
        ctrl.mode = wantMode;
        ctrl.page = wantPage;
        if (scene == 5) ctrl.latch = true;
        ctrl.blink = 0.f;
        switch (scene) {                                     // the last control moved
            case 1: demoTurn(10, 60, 61); break;             // AUX2 of channel 3
            case 2: demoTurn(4, 40, 41); demoTurn(8, 100, 101); break;            // FDBK of channel 1
            case 3: demoTurn(16, 60, 58); break;             // LOW of channel 1
            case 4: demoTurn(17, 60, 61); break;             // SEAM of channel 2
            case 5: demoTurn(0, 60, 61); break;              // ROLL length
            case 6: demoTurn(1, 60, 61); break;
            case 7: demoTurn(2, 60, 61); break;              // CUT of channel 3
            case 8: ctrl.arrowIn(ldk::xl::AR_UP, true); ctrl.arrowTime = 1.f; break;
            case 9: ctrl.arrowIn(ldk::xl::AR_DOWN, true); ctrl.arrowTime = 1.f; break;
            case 10: {
                static const uint8_t m[8][3] = {{0xB8, 77, 90}, {0xB8, 77, 92}, {0x98, 73, 127}, {0x88, 73, 0}, {0xB8, 13, 64}, {0xB8, 13, 66}, {0x98, 41, 127}, {0x88, 41, 0}};
                for (int i = 0; i < 8; i++) ctrl.midiIn(m[i], 3);
                ctrl.received = 412;
                ctrl.lastTemplate = 8;
                monitor = true;
                break;
            }
            case 11: ctrl.arrowIn(ldk::xl::AR_LEFT, true); ctrl.shiftTime = 1.f; break;
            case 12: demoTurn(7, 60, 61); break;             // low cut of MAIN
            default: break;
        }
    }
