// Pads of the knob controller, inside trk::Control: p = pad 0..7 (-1: another note), on / off = pressed /
// released. Included by midiIn() and, for the mouse (VCV Rack), by knobPad() in SeqTrackerMouse.inc:
// text shared rather than a function, so that the MetaModule code of midiIn() stays the same.
if (p == kFillPad) { fillHeld = on; if (on) message("FILL"); }
else if (off) {}
else if (p >= 0 && p < kPages) { if (view >= V_GEN || view == V_PATT) setView(V_LINE); page = p; resetFrac(); }
else if (p == kSongPad) {
    rec = false;
    if (view != V_SONG) setView(V_SONG);
    else setSong(!seq->songOn);
} else if (p == kPresetPad && right[B_CLEAR]) {
    useRight();
    if (presetAsk == kAskNew) startNew();
    else { presetAsk = kAskNew; message("CLEAR ALL BUT PRESETS? AGAIN = YES"); }
} else if (p == kPresetPad) { rec = false; setView(V_PRES); }
else if (p >= 0) message("NOTHING ON THIS PAD");
