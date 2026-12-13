# BANK COMPOSER — User Guide

**Tool: Bank Composer** · Windows application · DX7 banks for the 6-op FM engine of **Twine**

Bank Composer builds a **DX7 bank of 32 sounds** (a `.syx` file) from sounds taken from other banks. You open existing banks on the left, listen to them, then drag the sounds you want into the bank on the right, which you then save.

The tool does not modify the sounds: it copies them, arranges them and can rename them.

Listening goes through **Twine's own FM engine**: what you hear is what Twine will play, with TIMBRE and MORPH in the middle (default settings).

> The application's interface is in French. This guide shows each label as it appears on screen, followed by its translation.

---

## 1. Quick start

1. Double-click `twine/tools/bank_composer/BankComposer.bat`.
2. Click **Dossier source...** (source folder) and choose a folder of `.syx` banks (for example `twine/tools/syx`).
3. Choose a bank in the list at the top left: its 32 sounds appear below it.
4. Click a sound: you hear it.
5. Drag the sounds you like onto the slots of the bank on the right.
6. **Enregistrer** (Save, Ctrl+S): give the `.syx` file a name.

---

## 2. The window

![Bank Composer window: source banks and sounds on the left, Copy button in the middle, current bank on the right](img/BankComposer_window.png)

- **Top bar**: choice of the source folder and listening settings.
- **Left side (source)**: the banks of the folder, then the sounds of the selected bank.
- **Right side (current bank)**: the 32 slots of the bank you are building. A `*` after the name means there are unsaved changes. Empty slots (INIT VOICE) are greyed out.
- **Status bar** (bottom): what just happened.

---

## 3. Loading the source banks

**Dossier source...** (source folder) reads every `.syx` file in the folder, **subfolders included**. The banks appear with their relative path (`Yamaha/ROM1A.syx`).

- A file that holds **several banks** appears on several lines: `GROS.syx (1/3)`, `GROS.syx (2/3)`...
- Files that are not 32-voice DX7 banks (single-voice dumps, other synths...) are **ignored**. The status bar shows how many.
- Accepted formats: DX7 "32 voices" SysEx dump (4104 bytes per bank) or raw data (4096 bytes per bank).

You can also give the folder at launch, on the command line:
`C:/msys64/mingw64/bin/python3 bank_composer.py C:/MyBanks`

### Finding a sound

The **Chercher** (search) field, above the list of sounds, searches **all the banks of the folder**. It ignores case and repeated spaces: `bass 8` finds `BASS    8`. The *Banque* (bank) column shows where each sound comes from. Clicking a bank in the list clears the search.

---

## 4. Listening

- **A click** on a sound, on the left as well as on the right, plays it immediately.
- The **↑ ↓ arrows** move to the next sound and play it: handy to browse a bank.
- **Space** plays the selected sound again.
- **Stop** cuts the current sound.

Listening settings (top bar):

| Setting | Effect | Default |
|---|---|---|
| **Note** | Pitch played, from C1 to C7 (MIDI number in brackets) | C4 (60) |
| **Vélocité** (velocity) | Key velocity, from 1 to 127: many DX7 sounds get brighter with velocity | 100 |
| **Durée (s)** (duration) | How long the note is held before it is released (the release is heard afterwards) | 1.2 s |

To judge a bass, lower the note (C2 or C3); for a pad, make the duration longer.

---

## 5. Building the bank

### Starting from a bank

- **Nouvelle** (New, Ctrl+N): blank bank, 32 INIT VOICE slots.
- **Ouvrir...** (Open, Ctrl+O): takes an existing bank to edit it. If the file holds several banks, the tool asks which one. In that case, **Enregistrer** (Save) will ask for a new name, so that the original file is not overwritten with a single bank.

### Copying sounds from left to right

| Action | Result |
|---|---|
| **Drag** a sound from the left onto a slot on the right | The sound is copied **to that slot** (it replaces what was there) |
| **Double-click** (or **Enter**) on a sound on the left | The sound goes into the **first free slot** (INIT VOICE) |
| **Copier →** (Copy) button | Like double-click. If a slot is selected on the right, the sound goes there, and the next slot is selected so you can chain copies |

- You can select **several sounds** on the left (Ctrl+click, Shift+click) then click **Copier →**: they are placed one after the other.
- Drag and drop moves the current selection: to drag several sounds at once, use **Copier →** instead.
- If the bank is full (no INIT VOICE), select the slot to replace on the right before copying.

### Arranging, clearing, renaming

| Action | Result |
|---|---|
| **Drag** a sound within the bank on the right | **Moves** it: the other sounds shift |
| **↑ Monter** / **↓ Descendre** (move up / down) | Moves the selected sound(s) by one slot |
| **Vider** (clear) or **Del** | Resets the slot to INIT VOICE |
| **Renommer** (rename), **F2** or **double-click** on the right | Changes the sound's name (10 ASCII characters at most) |

The *Provenance* (origin) column reminds you where each sound comes from (`DX01.syx #5`). It is not saved in the file.

> **Tip**: rename sounds that share the same name or have an unreadable name (`UUUUUUUUUU`). Twine displays these names.

---

## 6. Saving

- **Enregistrer** (Save, Ctrl+S): writes the open file; for a new bank, asks for a name.
- **Enregistrer sous...** (Save as): writes under another name.

The resulting file is a **standard DX7 dump** (4104 bytes). Twine, Dexed or a real DX7 can read it.

Slots left empty are saved as they are (INIT VOICE): on Twine, they give a simple sine sound.

When you close the window, or with **Nouvelle** / **Ouvrir...**, the tool offers to save the current changes.

---

## 7. Putting the bank into Twine

The banks are **compiled into the module**: you have to regenerate, then rebuild.

1. Copy the `.syx` into `twine/tools/syx/`.
2. Twine holds **12 banks at most**, sorted by name. To add one, remove another, or prefix the name with a number to **reserve a slot**: `05_MYBANK.syx` takes slot 5.
3. Regenerate:
   ```
   C:/msys64/mingw64/bin/python3 twine/tools/regenerate.py
   ```
   The script reports ignored files and checksum errors.
4. Rebuild the plugin for VCV Rack and for the MetaModule (commands in `CLAUDE.md`).

The file name (without the prefix and without `.syx`) becomes the bank name shown by Twine.

---

## 8. Keyboard shortcuts

| Key | Action |
|---|---|
| Click / ↑ ↓ | Listen |
| Space | Listen again |
| Double-click / Enter (left) | Copy into the first free slot |
| Del (right) | Clear the slot |
| F2 / double-click (right) | Rename |
| Ctrl+N | New bank |
| Ctrl+O | Open a bank |
| Ctrl+S | Save |

---

## 9. Troubleshooting

| Symptom | Cause and solution |
|---|---|
| Double-clicking `BankComposer.bat` does nothing | The MSYS2 Python cannot be found. Check that `C:\msys64\mingw64\bin\pythonw.exe` exists. To see the error, run `C:/msys64/mingw64/bin/python3 bank_composer.py` in a terminal |
| Status bar: "écoute indisponible : dx7render.dll introuvable" (listening unavailable: dx7render.dll not found) | Rebuild the listening library: `bash twine/tools/bank_composer/build_dx7render.sh` |
| A `.syx` file does not appear | It is not a 32-voice DX7 bank (single-voice dump, other synth, damaged file) |
| A sound is very quiet or silent | Some sounds need a higher velocity, another note or a longer duration (slow attack). Some "utility" sounds of the original cartridges really are empty |
| The sound differs from Twine | Listening matches TIMBRE = MORPH = 0.5 and the neutral MACRO setting. If you play Twine with other settings, the sound changes |
| Twine's FM DSP has been modified | Run `build_dx7render.sh` again so that listening stays faithful |

---

## 10. The tool's files

In `twine/tools/bank_composer/`:

| File | Role |
|---|---|
| `BankComposer.bat` | Launcher (double-click) |
| `bank_composer.py` | The application (Python 3 + Tkinter, MSYS2 Python) |
| `dx7render.cpp` | Audio rendering of a sound with Twine's FM engine |
| `dx7render.dll` | That renderer, compiled, used for listening |
| `build_dx7render.sh` | Rebuilds `dx7render.dll` (g++ MinGW64) |

The application also uses `twine/tools/compose_bank.py` to read the banks. This script also works on its own, on the command line:

```
python3 compose_bank.py list  <folder|file.syx> [--find TEXT]       # list the sounds
python3 compose_bank.py build <recipe.txt> -o <output.syx> [--src FOLDER]
```

The recipe holds one line per sound, for example `DX01.syx 5` or `DX02.syx "E.PIANO 1" = MYPIANO`. The details are at the top of the script.
