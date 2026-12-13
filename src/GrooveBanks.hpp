// GrooveBanks.hpp - banque de patterns de GrooveDrums (spec : docs/Specs/GrooveDrums_Specs.md §6).
// Sans dépendance à Rack.
//
// Notation, un caractère par double croche (16 ou 32 pas) :
//   X = coup accentué (gate + accent)   x = coup normal
//   g = ghost / ornement (joué seulement si Variation > 0)   . = silence
// Hats : ligne 'a' = Closed hi-hat, ligne 'b' = Open hi-hat (OH l'emporte sur CH au même pas).
#pragma once

namespace groove {

constexpr int NUM_STYLES = 5;
constexpr int NUM_VARIANTS = 4;
constexpr int NUM_INSTR = 4;
enum Instr { I_KICK = 0, I_SNARE, I_CLAP, I_HATS };

struct PatternDef {
	const char* name;
	const char* a;  // ligne principale (CH pour les hats)
	const char* b;  // OH pour les hats, nullptr sinon
};

struct StyleDef {
	const char* name;
	PatternDef pat[NUM_INSTR][NUM_VARIANTS];
};

static const StyleDef STYLES[NUM_STYLES] = {
	// ---------------------------------------------------------------- 1. Deep House
	{"Deep House", {
		{   // Kick
			{"Four",        "X...X...X...X.g.", nullptr},
			{"Pickup",      "X...X..gX...X..x", nullptr},
			{"Lazy",        "X...X..xX...X.g.", nullptr},
			{"Skip",        "X...X...X.x.X...", nullptr},
		}, { // Snare (rim)
			{"Soft back",   "....x.......x..g", nullptr},
			{"Rim synco",   "...x..x.g..x..x.", nullptr},
			{"Ghosted",     "..g.x..g.g..x..g", nullptr},
			{"Rim 3-3-2",   "x..x..x...x..x..", nullptr},
		}, { // Clap
			{"Backbeat",    "....X.......X...", nullptr},
			{"Flam",        "....X.......X..g", nullptr},
			{"Late",        "....X.......X.x.", nullptr},
			{"Pushed",      "....X....g..X.x.", nullptr},
		}, { // Hats
			{"Open only",   "g...g...g...g...", "..X...X...X...X."},
			{"Eighths",     "x...x...x...x...", "..X...X...X...X."},
			{"Shuffle",     "xg.xxg.xxg.xxg.x", "..X...X...X...X."},
			{"Sparse open", "x.x.x.x.x.x.x..g", "..............X."},
		},
	}},
	// ---------------------------------------------------------------- 2. Classic House / Chicago
	{"Classic House", {
		{   // Kick
			{"Four",        "X...X...X...X...", nullptr},
			{"Pickup",      "X...X...X...X.gx", nullptr},
			{"Jack",        "X..gX...X..xX...", nullptr},
			{"Push",        "X...X...X.x.X..x", nullptr},
		}, { // Snare
			{"Backbeat",    "....X.......X...", nullptr},
			{"Tail",        "....X.......X..x", nullptr},
			{"Ghost 16",    "....X..g....X.gx", nullptr},
			{"Chicago",     "....X..x.x..X...", nullptr},
		}, { // Clap
			{"Backbeat",    "....X.......X...", nullptr},
			{"Flam",        "....X......gX...", nullptr},
			{"3-and",       "....X.....x.X...", nullptr},
			{"Tail",        "....X.......X..x", nullptr},
		}, { // Hats
			{"909 16ths",   "xx.xxx.xxx.xxx.x", "..X...X...X...X."},
			{"Closed 8ths", "x.x.x.x.x.x.x.x.", "..............g."},
			{"Offbeat acc", "xxXxxxXxxxXxxxX.", "...............g"},
			{"Open 8ths",   "x...x..gx...x..g", "..X...X...X...X."},
		},
	}},
	// ---------------------------------------------------------------- 3. Tech House
	{"Tech House", {
		{   // Kick
			{"Four",        "X...X...X...X...", nullptr},
			{"Ghosted",     "X...X..gX...X..g", nullptr},
			{"Rolling",     "X...X...X..xX...", nullptr},
			{"Bounce",      "X...X.x.X...X.x.", nullptr},
		}, { // Snare
			{"Backbeat",    "....X.......X...", nullptr},
			{"Pre-ghost",   "...gX..x...gX...", nullptr},
			{"Ghost roll",  "....X.g.g...X.gx", nullptr},
			{"Push",        "......x.....X.x.", nullptr},
		}, { // Clap
			{"Backbeat",    "....X.......X...", nullptr},
			{"Long",        "....X.......X..g", nullptr},
			{"Synco",       "....X..x....X...", nullptr},
			{"Triple",      "....X.......X.xx", nullptr},
		}, { // Hats
			{"Rolling 16",  "Xx.xXx.xXx.xXx.x", "..X...X...X...X."},
			{"Shuffle",     "x..xx..xx..xx..x", "..X...X...X...X."},
			{"Groove",      "xx.gxx.gxx.gxx.g", "..X...X...X...X."},
			{"Sizzle",      "x.x.x...x.x.x...", "......X.......X."},
		},
	}},
	// ---------------------------------------------------------------- 4. Minimal Techno
	{"Minimal Techno", {
		{   // Kick
			{"Four",        "X...X...X...X...", nullptr},
			{"Ghosted",     "X...X..gX...X..g", nullptr},
			{"Drop 14",     "X...X...X...X.x.", nullptr},
			{"Syncopated",  "X..g..x.X...X.g.", nullptr},
		}, { // Snare (rim)
			{"Rim offbeat", "......x.......x.", nullptr},
			{"Rim 3-3-2",   "..x..x..g...x...", nullptr},
			{"Tick",        "...x...x...x...x", nullptr},
			{"Backbeat",    "....x.......x...", nullptr},
		}, { // Clap
			{"Soft back",   "....x.......x...", nullptr},
			{"Beat 4",      "............X...", nullptr},
			{"Offset",      "....X......g..x.", nullptr},
			{"Sparse 32",   "............X.......X.......X...", nullptr},
		}, { // Hats
			{"Offbeat tick", "..X...X...X...X.", "...............g"},
			{"16ths soft",   "xgxgxgxgxgxgxgxg", "................"},
			{"Open off",     "x...x...x...x...", "..x...x...x...x."},
			{"Polymeter 3",  "x..x..x..x..x..x", "..........x....."},
		},
	}},
	// ---------------------------------------------------------------- 5. Techno
	{"Techno", {
		{   // Kick
			{"Four",        "X...X...X...X...", nullptr},
			{"Rumble",      "X..gX..gX..gX..g", nullptr},
			{"Drive",       "X...X...X...X.x.", nullptr},
			{"Pound",       "X...X..xX...X..x", nullptr},
		}, { // Snare
			{"Backbeat",    "....X.......X...", nullptr},
			{"Ghost",       "....X..g....X.g.", nullptr},
			{"Roll 32",     "....X.......X.......X.......X.xx", nullptr},
			{"Offbeat",     "..x...x...x...x.", nullptr},
		}, { // Clap
			{"Backbeat",    "....X.......X...", nullptr},
			{"Flam",        "....X.......X..g", nullptr},
			{"Synco",       "....X..x....X..x", nullptr},
			{"Every beat",  "....X...g...X...", nullptr},
		}, { // Hats
			{"Offbeat open", "................", "..X...X...X...X."},
			{"16th drive",   "xxXxxxXxxxXxxxXx", "................"},
			{"16th + open",  "xx.xxx.xxx.xxx.x", "..X...X...X...X."},
			{"Ride-ish",     "x.xgx.xgx.xgx.g.", "..............X."},
		},
	}},
};

}  // namespace groove
