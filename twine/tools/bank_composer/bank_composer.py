#!/usr/bin/env python3
"""Bank Composer : constitue une banque DX7 (32 voix, .syx) avec des sons pris dans d'autres banques.

  * gauche  : banques d'un dossier source (sous-dossiers compris) et leurs sons ; un clic = ecoute ;
              le champ "Chercher" trouve un nom de son dans toutes les banques du dossier ;
  * droite  : la banque en cours (vierge ou ouverte), 32 emplacements ;
  * glisser un son de gauche vers un emplacement de droite le copie ; glisser a droite deplace ;
    double-clic a gauche = copie dans le premier emplacement libre (INIT VOICE) ;
  * Suppr = vider l'emplacement, F2 = renommer, Espace = reecouter, Ctrl+S = enregistrer.

L'ecoute utilise le moteur FM de Twine (dx7render.dll, voir build_dx7render.sh) : le son entendu
est celui que Twine jouera, aux reglages par defaut (TIMBRE = MORPH = 0.5).
Lancement : BankComposer.bat, ou  C:/msys64/mingw64/bin/python3 bank_composer.py [dossier_source]
"""
import ctypes
import os
import re
import struct
import sys
import tempfile
import tkinter as tk
from tkinter import filedialog, messagebox, simpledialog, ttk

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
import compose_bank as cb  # noqa: E402  (lecture des .syx, noms, INIT VOICE, checksum)

try:
    import winsound
except ImportError:  # hors Windows : pas d'ecoute
    winsound = None

SR = 48000
NOTE_NAMES = ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B']
NOTES = ['%s%d (%d)' % (NOTE_NAMES[n % 12], n // 12 - 1, n) for n in range(24, 97)]
INIT = cb.init_voice()


def natural_key(text):
    return [int(t) if t.isdigit() else t.lower() for t in re.split(r'(\d+)', text)]


def is_free(voice):
    return cb.voice_name(voice) == 'INIT VOICE'


def write_syx(path, voices):
    data = b''.join(voices)
    with open(path, 'wb') as f:
        f.write(bytes([0xF0, 0x43, 0x00, 0x09, 0x20, 0x00]) + data + bytes([cb.checksum(data), 0xF7]))


class Player:
    """Rendu par dx7render.dll puis lecture asynchrone (winsound) d'un WAV temporaire."""

    def __init__(self):
        self.error = None
        self.fn = None
        self.files = [os.path.join(tempfile.gettempdir(), 'bank_composer_%d_%d.wav' % (os.getpid(), i))
                      for i in range(2)]
        self.turn = 0
        self.buf = (ctypes.c_int16 * (SR * 12))()
        if winsound is None:
            self.error = "ecoute indisponible (winsound absent)"
            return
        try:
            lib = ctypes.CDLL(os.path.join(HERE, 'dx7render.dll'))
        except OSError:
            self.error = "ecoute indisponible : dx7render.dll introuvable (lancer build_dx7render.sh)"
            return
        self.fn = lib.dx7_render
        self.fn.restype = ctypes.c_int
        self.fn.argtypes = [ctypes.c_char_p, ctypes.c_float, ctypes.c_float, ctypes.c_float,
                            ctypes.c_float, ctypes.c_int, ctypes.POINTER(ctypes.c_int16), ctypes.c_int]

    def play(self, voice, note, velocity, hold):
        if not self.fn:
            return
        n = self.fn(voice, float(note), float(velocity), float(hold), float(hold + 8.0),
                    SR, self.buf, len(self.buf))
        winsound.PlaySound(None, 0)
        self.turn ^= 1  # alterne deux fichiers : jamais d'ecriture sur celui en cours de lecture
        path = self.files[self.turn]
        pcm = bytes(memoryview(self.buf).cast('B')[:2 * n])
        with open(path, 'wb') as f:
            f.write(b'RIFF' + struct.pack('<I', 36 + len(pcm)) + b'WAVEfmt '
                    + struct.pack('<IHHIIHH', 16, 1, 1, SR, 2 * SR, 2, 16)
                    + b'data' + struct.pack('<I', len(pcm)) + pcm)
        winsound.PlaySound(path, winsound.SND_FILENAME | winsound.SND_ASYNC | winsound.SND_NODEFAULT)

    def stop(self):
        if winsound:
            winsound.PlaySound(None, 0)

    def cleanup(self):
        self.stop()
        for p in self.files:
            try:
                os.remove(p)
            except OSError:
                pass


class App:
    def __init__(self, root, source_dir=None):
        self.root = root
        self.player = Player()
        self.banks = []          # [(etiquette, [32 voix])]
        self.source_rows = []    # lignes affichees a gauche : (voix, provenance)
        self.target = [(INIT, '') for _ in range(32)]  # (voix, provenance)
        self.target_path = None
        self.dirty = False
        self.drag = None
        self.quiet = False       # True pendant les changements de selection faits par le programme
        self.build_ui()
        self.refresh_target()
        self.update_title()
        if self.player.error:
            self.status(self.player.error)
        if source_dir:
            self.load_source(source_dir)

    # ------------------------------------------------------------------ interface
    def build_ui(self):
        r = self.root
        r.minsize(900, 560)
        bar = ttk.Frame(r, padding=(8, 6))
        bar.pack(fill='x')
        ttk.Button(bar, text="Dossier source...", command=self.choose_source).pack(side='left')
        self.source_label = ttk.Label(bar, text="(aucun dossier)", foreground='#666')
        self.source_label.pack(side='left', padx=8)
        ttk.Button(bar, text="Stop", width=6, command=self.player.stop).pack(side='right')
        self.hold = tk.DoubleVar(value=1.2)
        ttk.Spinbox(bar, from_=0.2, to=8.0, increment=0.2, width=5, textvariable=self.hold,
                    format='%.1f').pack(side='right', padx=(2, 10))
        ttk.Label(bar, text="Duree (s)").pack(side='right')
        self.velocity = tk.IntVar(value=100)
        ttk.Spinbox(bar, from_=1, to=127, width=4, textvariable=self.velocity).pack(side='right', padx=(2, 10))
        ttk.Label(bar, text="Velocite").pack(side='right')
        self.note = tk.StringVar(value=NOTES[60 - 24])
        ttk.Combobox(bar, values=NOTES, textvariable=self.note, width=10, state='readonly').pack(
            side='right', padx=(2, 10))
        ttk.Label(bar, text="Note").pack(side='right')

        panes = ttk.PanedWindow(r, orient='horizontal')
        panes.pack(fill='both', expand=True, padx=8)

        # --- gauche : source
        left = ttk.Frame(panes)
        panes.add(left, weight=1)
        ttk.Label(left, text="Banques source", font=('Segoe UI', 10, 'bold')).pack(anchor='w')
        fb = ttk.Frame(left)
        fb.pack(fill='both', expand=False)
        self.bank_list = tk.Listbox(fb, height=10, exportselection=False, activestyle='none')
        sb = ttk.Scrollbar(fb, command=self.bank_list.yview)
        self.bank_list.configure(yscrollcommand=sb.set)
        self.bank_list.pack(side='left', fill='both', expand=True)
        sb.pack(side='left', fill='y')
        self.bank_list.bind('<<ListboxSelect>>', lambda e: self.show_bank())

        sf = ttk.Frame(left)
        sf.pack(fill='x', pady=(8, 2))
        ttk.Label(sf, text="Sons").pack(side='left')
        self.search = tk.StringVar()
        self.search.trace_add('write', lambda *a: self.on_search())
        ttk.Entry(sf, textvariable=self.search, width=18).pack(side='right')
        ttk.Label(sf, text="Chercher").pack(side='right', padx=4)
        self.src_tree = self.make_tree(left, (('num', '#', 36), ('name', 'Nom', 120),
                                              ('origin', 'Banque', 150)))

        # --- milieu : boutons
        mid = ttk.Frame(panes, padding=6)
        panes.add(mid, weight=0)
        ttk.Frame(mid).pack(expand=True)
        ttk.Button(mid, text="Copier  \u2192", command=self.copy_selected).pack(pady=4)
        ttk.Label(mid, text="(ou glisser,\nou double-clic)", justify='center', foreground='#666').pack()
        ttk.Frame(mid).pack(expand=True)

        # --- droite : banque en cours
        right = ttk.Frame(panes)
        panes.add(right, weight=1)
        hb = ttk.Frame(right)
        hb.pack(fill='x')
        ttk.Label(hb, text="Banque en cours", font=('Segoe UI', 10, 'bold')).pack(side='left')
        self.target_label = ttk.Label(hb, text="", foreground='#666')
        self.target_label.pack(side='left', padx=8)
        tb = ttk.Frame(right)
        tb.pack(fill='x', pady=(2, 4))
        for text, cmd in (("Nouvelle", self.new_target), ("Ouvrir...", self.open_target),
                          ("Enregistrer", self.save), ("Enregistrer sous...", self.save_as)):
            ttk.Button(tb, text=text, command=cmd).pack(side='left', padx=(0, 4))
        self.dst_tree = self.make_tree(right, (('num', '#', 36), ('name', 'Nom', 120),
                                               ('origin', 'Provenance', 170)))
        self.dst_tree.tag_configure('free', foreground='#999')
        self.dst_tree.tag_configure('drop', background='#cfe3ff')
        eb = ttk.Frame(right)
        eb.pack(fill='x', pady=4)
        for text, cmd in (("\u2191 Monter", lambda: self.shift(-1)), ("\u2193 Descendre", lambda: self.shift(1)),
                          ("Vider", self.clear_selected), ("Renommer", self.rename)):
            ttk.Button(eb, text=text, command=cmd).pack(side='left', padx=(0, 4))

        self.status_var = tk.StringVar()
        ttk.Label(r, textvariable=self.status_var, relief='sunken', anchor='w', padding=(6, 2)).pack(
            fill='x', side='bottom')

        # evenements
        for t in (self.src_tree, self.dst_tree):
            t.bind('<<TreeviewSelect>>', lambda e, t=t: self.on_select(t))
            t.bind('<space>', lambda e, t=t: (self.play_focus(t), 'break')[1])
            t.bind('<ButtonPress-1>', self.drag_press, add='+')
            t.bind('<B1-Motion>', self.drag_motion, add='+')
            t.bind('<ButtonRelease-1>', self.drag_release, add='+')
        self.src_tree.bind('<Double-1>', lambda e: self.copy_selected())
        self.src_tree.bind('<Return>', lambda e: self.copy_selected())
        self.dst_tree.bind('<Delete>', lambda e: self.clear_selected())
        self.dst_tree.bind('<F2>', lambda e: self.rename())
        self.dst_tree.bind('<Double-1>', lambda e: self.rename())
        r.bind('<Control-s>', lambda e: self.save())
        r.bind('<Control-o>', lambda e: self.open_target())
        r.bind('<Control-n>', lambda e: self.new_target())
        r.protocol('WM_DELETE_WINDOW', self.quit)

    def make_tree(self, parent, cols):
        f = ttk.Frame(parent)
        f.pack(fill='both', expand=True)
        t = ttk.Treeview(f, columns=[c[0] for c in cols], show='headings', selectmode='extended', height=20)
        for cid, text, w in cols:
            t.heading(cid, text=text, anchor='w')
            t.column(cid, width=w, minwidth=30, stretch=(cid != 'num'), anchor='w')
        sb = ttk.Scrollbar(f, command=t.yview)
        t.configure(yscrollcommand=sb.set)
        t.pack(side='left', fill='both', expand=True)
        sb.pack(side='left', fill='y')
        return t

    def status(self, text):
        self.status_var.set(text)

    def update_title(self):
        name = os.path.basename(self.target_path) if self.target_path else "(nouvelle banque)"
        self.target_label.configure(text=name + (" *" if self.dirty else ""))
        self.root.title("Bank Composer DX7 - %s%s" % (name, " *" if self.dirty else ""))

    def set_dirty(self, value=True):
        self.dirty = value
        self.update_title()

    # ------------------------------------------------------------------ source
    def choose_source(self):
        d = filedialog.askdirectory(title="Dossier des banques source", mustexist=True)
        if d:
            self.load_source(d)

    def load_source(self, d):
        self.banks = []
        bad = 0
        files = []
        for base, dirs, names in os.walk(d):
            dirs.sort(key=natural_key)
            files += [os.path.join(base, n) for n in names if n.lower().endswith('.syx')]
        files.sort(key=lambda p: natural_key(os.path.relpath(p, d)))
        for path in files:
            try:
                voices = cb.read_voices(path)
            except (OSError, ValueError):
                bad += 1
                continue
            label = os.path.relpath(path, d).replace('\\', '/')
            k = len(voices) // 32
            for b in range(k):
                self.banks.append((label if k == 1 else '%s (%d/%d)' % (label, b + 1, k),
                                   voices[b * 32:(b + 1) * 32]))
        self.source_dir = d
        self.source_label.configure(text=d)
        self.bank_list.delete(0, 'end')
        for label, _ in self.banks:
            self.bank_list.insert('end', label)
        self.search.set('')
        self.fill_source([])
        msg = "%d banque(s) dans %s" % (len(self.banks), d)
        if bad:
            msg += " ; %d fichier(s) .syx ignore(s) (pas des banques DX7 32 voix)" % bad
        self.status(msg)
        if self.banks:
            self.bank_list.selection_set(0)
            self.show_bank()

    def show_bank(self):
        sel = self.bank_list.curselection()
        if not sel:
            return
        if self.search.get():
            self.search.set('')  # efface la recherche : affiche la banque choisie
        label, voices = self.banks[sel[0]]
        self.fill_source([(v, '%s #%d' % (label, i + 1)) for i, v in enumerate(voices)])

    def on_search(self):
        text = ' '.join(self.search.get().split()).lower()
        if not text:
            self.show_bank()
            return
        rows = [(v, '%s #%d' % (label, i + 1)) for label, voices in self.banks
                for i, v in enumerate(voices) if text in ' '.join(cb.voice_name(v).split()).lower()]
        self.fill_source(rows[:2000])
        self.status("%d son(s) contiennent \"%s\"%s" % (len(rows), text, " (2000 affiches)" if len(rows) > 2000 else ""))

    def fill_source(self, rows):
        self.source_rows = rows
        self.quiet = True
        self.src_tree.delete(*self.src_tree.get_children())
        for i, (v, origin) in enumerate(rows):
            num = origin.rsplit('#', 1)[1]
            self.src_tree.insert('', 'end', iid=str(i), values=(num, cb.voice_name(v), origin.rsplit(' #', 1)[0]))
        self.root.after_idle(self.unquiet)

    def unquiet(self):
        self.quiet = False

    # ------------------------------------------------------------------ ecoute
    def voice_of(self, tree, iid):
        i = int(iid)
        return self.source_rows[i][0] if tree is self.src_tree else self.target[i][0]

    def on_select(self, tree):
        if not self.quiet:
            self.play_focus(tree)

    def play_focus(self, tree):
        iid = tree.focus()
        if not iid:
            return
        try:
            note = int(self.note.get().rsplit('(', 1)[1].rstrip(')'))
            vel = max(1, min(127, int(self.velocity.get()))) / 127.0
            hold = max(0.1, min(8.0, float(self.hold.get())))
        except (ValueError, tk.TclError):
            note, vel, hold = 60, 100 / 127.0, 1.2
        self.player.play(self.voice_of(tree, iid), note, vel, hold)

    # ------------------------------------------------------------------ banque en cours
    def refresh_target(self, select=None):
        self.quiet = True
        t = self.dst_tree
        t.delete(*t.get_children())
        for i, (v, origin) in enumerate(self.target):
            t.insert('', 'end', iid=str(i), values=(i + 1, cb.voice_name(v), origin),
                     tags=('free',) if is_free(v) else ())
        if select:
            t.selection_set([str(i) for i in select])
            t.focus(str(select[0]))
            t.see(str(select[0]))
        self.root.after_idle(self.unquiet)

    def put(self, items, start):
        """Copie items [(voix, provenance)] dans les emplacements start, start+1... (ecrase)."""
        items = items[:32 - start]
        for k, it in enumerate(items):
            self.target[start + k] = it
        self.refresh_target(range(start, start + len(items)))
        self.set_dirty()
        self.status("%d son(s) copie(s) a partir de l'emplacement %d" % (len(items), start + 1))

    def copy_selected(self):
        items = [self.source_rows[int(i)] for i in self.src_tree.selection()]
        if not items:
            return
        dsel = self.dst_tree.selection()
        if dsel:
            start = int(dsel[0])
        else:
            free = [i for i, (v, _) in enumerate(self.target) if is_free(v)]
            if not free:
                self.status("Banque pleine : choisir un emplacement a droite (il sera remplace)")
                return
            start = free[0]
        self.put(items, start)
        # Emplacement choisi a droite : on pre-selectionne le suivant pour enchainer les copies.
        # Sinon on deselectionne, pour que la copie suivante aille au prochain emplacement libre.
        self.quiet = True
        self.dst_tree.selection_set(str(min(start + len(items), 31)) if dsel else ())
        self.root.after_idle(self.unquiet)

    def move(self, rows, dest):
        """Deplace les emplacements rows (tries) pour que le premier arrive en dest."""
        block = [self.target[i] for i in rows]
        rest = [x for i, x in enumerate(self.target) if i not in rows]
        dest = max(0, min(dest, len(rest)))
        self.target = rest[:dest] + block + rest[dest:]
        self.refresh_target(range(dest, dest + len(block)))
        self.set_dirty()

    def shift(self, delta):
        rows = sorted(int(i) for i in self.dst_tree.selection())
        if rows and 0 <= rows[0] + delta and rows[-1] + delta <= 31:
            self.move(rows, rows[0] + delta)

    def clear_selected(self):
        rows = sorted(int(i) for i in self.dst_tree.selection())
        for i in rows:
            self.target[i] = (INIT, '')
        if rows:
            self.refresh_target(rows)
            self.set_dirty()

    def rename(self):
        sel = self.dst_tree.selection()
        if len(sel) != 1:
            return
        i = int(sel[0])
        v, origin = self.target[i]
        name = simpledialog.askstring("Renommer", "Nom du son (10 caracteres max) :",
                                      initialvalue=cb.voice_name(v), parent=self.root)
        if name is None:
            return
        try:
            self.target[i] = (cb.with_name(v, name), origin)
        except ValueError as e:
            messagebox.showerror("Renommer", str(e), parent=self.root)
            return
        self.refresh_target([i])
        self.set_dirty()

    def confirm_discard(self):
        if not self.dirty:
            return True
        r = messagebox.askyesnocancel("Banque modifiee", "Enregistrer la banque en cours ?", parent=self.root)
        if r is None:
            return False
        return self.save() if r else True

    def new_target(self):
        if not self.confirm_discard():
            return
        self.target = [(INIT, '') for _ in range(32)]
        self.target_path = None
        self.refresh_target()
        self.set_dirty(False)
        self.status("Nouvelle banque : 32 x INIT VOICE")

    def open_target(self):
        if not self.confirm_discard():
            return
        path = filedialog.askopenfilename(title="Ouvrir une banque", parent=self.root,
                                          filetypes=[("Banques DX7", "*.syx"), ("Tous", "*.*")],
                                          initialdir=getattr(self, 'source_dir', None))
        if not path:
            return
        try:
            voices = cb.read_voices(path)
        except (OSError, ValueError) as e:
            messagebox.showerror("Ouvrir", "%s :\n%s" % (os.path.basename(path), e), parent=self.root)
            return
        k = len(voices) // 32
        b = 1
        if k > 1:
            b = simpledialog.askinteger("Fichier multi-banques", "Ce fichier contient %d banques. Laquelle ?" % k,
                                        minvalue=1, maxvalue=k, initialvalue=1, parent=self.root)
            if not b:
                return
        name = os.path.basename(path)
        self.target = [(v, '%s #%d' % (name, i + 1)) for i, v in enumerate(voices[(b - 1) * 32:b * 32])]
        self.target_path = path if k == 1 else None  # multi-banques : ne pas l'ecraser par une seule
        self.refresh_target()
        self.set_dirty(k > 1)
        self.status("Ouvert : %s%s" % (path, "" if k == 1 else " (banque %d/%d)" % (b, k)))

    def save(self):
        if not self.target_path:
            return self.save_as()
        try:
            write_syx(self.target_path, [v for v, _ in self.target])
        except OSError as e:
            messagebox.showerror("Enregistrer", str(e), parent=self.root)
            return False
        self.set_dirty(False)
        self.status("Enregistre : %s" % self.target_path)
        return True

    def save_as(self):
        init_dir = os.path.dirname(self.target_path) if self.target_path else getattr(self, 'source_dir', None)
        path = filedialog.asksaveasfilename(title="Enregistrer la banque", parent=self.root,
                                            defaultextension='.syx', initialdir=init_dir,
                                            filetypes=[("Banque DX7 (SysEx 32 voix)", "*.syx")])
        if not path:
            return False
        self.target_path = path
        return self.save()

    def quit(self):
        if self.confirm_discard():
            self.player.cleanup()
            self.root.destroy()

    # ------------------------------------------------------------------ glisser-deposer
    def drag_press(self, e):
        self.drag = {'tree': e.widget, 'x': e.x_root, 'y': e.y_root, 'active': False}

    def drag_motion(self, e):
        d = self.drag
        if not d:
            return
        if not d['active']:
            if abs(e.x_root - d['x']) + abs(e.y_root - d['y']) < 8 or not d['tree'].selection():
                return
            d['active'] = True
            d['rows'] = sorted(int(i) for i in d['tree'].selection())
            tip = tk.Toplevel(self.root)
            tip.overrideredirect(True)
            tip.attributes('-topmost', True)
            n = len(d['rows'])
            text = cb.voice_name(self.voice_of(d['tree'], str(d['rows'][0]))) if n == 1 else "%d sons" % n
            tk.Label(tip, text=text, bg='#ffffe0', relief='solid', bd=1, padx=4).pack()
            d['tip'] = tip
            self.root.configure(cursor='hand2')
        d['tip'].geometry('+%d+%d' % (e.x_root + 14, e.y_root + 8))
        row = self.drop_row(e)
        for iid in self.dst_tree.tag_has('drop'):
            self.dst_tree.item(iid, tags=('free',) if is_free(self.target[int(iid)][0]) else ())
        if row is not None:
            self.dst_tree.item(str(row), tags=('drop',))

    def drop_row(self, e):
        w = self.root.winfo_containing(e.x_root, e.y_root)
        if w is not self.dst_tree:
            return None
        iid = self.dst_tree.identify_row(e.y_root - self.dst_tree.winfo_rooty())
        return int(iid) if iid else None

    def drag_release(self, e):
        d, self.drag = self.drag, None
        if not d or not d['active']:
            return
        d['tip'].destroy()
        self.root.configure(cursor='')
        row = self.drop_row(e)
        for iid in self.dst_tree.tag_has('drop'):
            self.dst_tree.item(iid, tags=('free',) if is_free(self.target[int(iid)][0]) else ())
        if row is None:
            return
        if d['tree'] is self.src_tree:
            self.put([self.source_rows[i] for i in d['rows']], row)
        else:
            rows = d['rows']
            if row in rows:
                return
            # deposer apres un emplacement situe plus bas : le bloc vient se placer sur ce dernier
            dest = row - len([i for i in rows if i < row]) + (1 if row > rows[-1] else 0)
            self.move(rows, dest)


def main():
    root = tk.Tk()
    try:
        ttk.Style().theme_use('vista')
    except tk.TclError:
        pass
    App(root, sys.argv[1] if len(sys.argv) > 1 else None)
    root.mainloop()


if __name__ == '__main__':
    main()
