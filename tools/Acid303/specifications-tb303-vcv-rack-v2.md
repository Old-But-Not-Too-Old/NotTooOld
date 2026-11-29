# Spécifications Techniques : Réplique TB-303 (Module VCV Rack Autonome)

Ce cahier des charges définit l'architecture sonore, le comportement dynamique et l'interface (façade) d'un module **voix de synthèse TB-303 autonome** (sans séquenceur intégré, piloté par un séquenceur externe) pour VCV Rack.

---

## 1. Architecture Sonore (Moteur DSP)

### 1.1 Oscillateur (VCO)
* **Formes d'onde :** Dent de scie (*Sawtooth*) et Carrée (*Square*), sélectionnables par un switch.
* **Spécificité de l'onde carrée :** Générée par un circuit *waveshaper* (à base de transistors) alimenté par la dent de scie. Elle présente un **rapport cyclique asymétrique** (~40/60) et des coins légèrement arrondis/saturés dans les basses fréquences.
* **Plage de fréquences :** Environ 30 Hz à 500 Hz (optimisée pour les basses), calibrée sur le standard 1V/Octave.

### 1.2 Filtre (VCF) — *Le cœur du son*
* **Topologie :** Filtre passe-bas en échelle de diodes (**Diode Ladder**).
* **Pente :** **18 dB/octave** (et non 24 dB/oct comme un filtre Moog). Bien qu'il comporte 4 étages, un condensateur de couplage modifie la réponse en fréquence pour produire cette pente de 18 dB/oct.
* **Résonance (Q) :** Ne va **pas jusqu'à l'auto-oscillation** sur une machine d'origine. À forte résonance, les basses fréquences conservent leur assise et le signal sature légèrement.
* **Plage de coupure (Cutoff) :** Restreinte (environ 40 Hz à 2,5 kHz).

### 1.3 Enveloppes, VCA et Circuit d'Accent
Dans la TB-303, l'enveloppe, l'accent et le filtre sont interdépendants (*Accent Sweep*) :
* **Enveloppe principale (MEG) :** Enveloppe **AD** simple (**Attack fixe ~3 ms**, **Decay variable de 200 ms à 2 s**). Aucun Sustain ni Release complexe.
* **VCA :** Contrôlé par une enveloppe fixe très courte déclenchée par le Gate (avec un léger relâchement pour éviter les clics), modulée en amplitude par l'Accent.
* **Comportement de l'Accent :** Lorsqu'un pas est accentué :
  1. Le volume du VCA augmente proportionnellement au potentiomètre *Accent*.
  2. Le temps de **Decay de l'enveloppe du filtre se raccourcit** automatiquement (devient fixe et très rapide, ~200 ms) pour produire le « claquement » (*squelch*).
  3. **Accumulation (*Wow effect*) :** Si plusieurs notes accentuées s'enchaînent rapidement, un condensateur dans le circuit d'accent n'a pas le temps de se décharger, faisant monter progressivement la fréquence de coupure du filtre à chaque pas.

### 1.4 Logique Slide et Gate (Pilotage Externe)
Sans séquenceur interne, la gestion du jeu acid repose sur l'interaction avec le séquenceur externe :
* **Slide (Portamento) :** Temps de glissement fixe (**~60 ms**), de type exponentiel (circuit RC) appliqué sur l'entrée *V/Oct* tant que le jack *Slide* est actif (> 1V).
* **Comportement Legato :** L'enveloppe ne se déclenche que sur un **front montant (*rising edge*)** du signal *Gate*. Si le séquenceur externe maintient le Gate haut entre deux pas lors d'un slide, la note reste liée sans redéclencher l'enveloppe.

---

## 2. Interface en Façade (Knobs & Switches)

### 2.1 Contrôles Principaux (Les 6 contrôles historiques)
1. **Tuning :** Accordage fin de l'oscillateur (±1 octave ou ±7 demi-tons).
2. **Cutoff :** Fréquence de coupure du filtre passe-bas (40 Hz à 2,5 kHz).
3. **Resonance :** Résonance du filtre (calibrée juste sous le seuil d'auto-oscillation).
4. **Env Mod :** Quantité de modulation de l'enveloppe appliquée au Cutoff.
5. **Decay :** Temps de déclin de l'enveloppe du filtre (200 ms à 2 s).
6. **Accent :** Intensité globale de l'effet d'accent (impact sur le VCA et le *Sweep* du filtre).

### 2.2 Contrôles Complémentaires (Adaptation VCV Rack)
* **Waveform (Switch 2 positions) :** Sélection entre **Saw** (dent de scie) et **Square** (carrée asymétrique).
* **Volume (Output Level) :** Niveau de sortie général du VCA.
* **Atténuateurs CV  :** Petits trimpots dédiés aux entrées *Cutoff CV*, *Resonance CV* et *Env Mod CV* pour doser les modulations externes.

---

## 3. Connectique (Jacks Input / Output)

### 3.1 Entrées (Inputs)

| Nom du Jack | Type de signal (Standard VCV) | Rôle dans le moteur 303 |
| :--- | :--- | :--- |
| **V/Oct** | CV (1V/octave) | Contrôle la hauteur de note (pitch) du VCO. |
| **Gate** | Gate (0V / +10V) | Déclenche l'enveloppe sur front montant et ouvre le VCA. |
| **Accent** | Gate ou CV (0V à +10V) | Active le circuit d'accentuation (gérer en CV permet de doser via la vélocité). |
| **Slide** | Gate (0V / +10V) | Active le portamento fixe (~60 ms) sur *V/Oct* tant que le signal est haut (> 1V). |
| **Cutoff CV** | CV (-5V à +5V / 0V à +10V) | Modulation externe de la fréquence de coupure (LFO, enveloppe externe). |
| **Resonance CV** | CV (0V à +10V) | Modulation externe de la résonance du filtre. |
| **Env Mod CV** | CV (0V à +10V) | Automatisation externe de la profondeur de l'enveloppe. |

### 3.2 Sorties (Outputs)

| Nom du Jack | Type de signal | Rôle |
| :--- | :--- | :--- |
| **Out (Audio)** | Audio (-5V à +5V) | Sortie audio principale post-VCA. |
| **Env Out** | CV (0V à +10V) | Sortie de l'enveloppe interne (incluant les pics d'accent). |

---

## 4. Tableau Récapitulatif d'Implémentation

| Bloc | Paramètre clé | Valeur / Comportement cible |
| :--- | :--- | :--- |
| **VCO** | Onde Carrée | Asymétrique ~40/60 (via waveshaping de la Saw) |
| **VCF** | Type & Pente | Diode Ladder, 18 dB/oct, sans auto-oscillation |
| **ENV** | Courbe | Attack fixe (3 ms), Decay exponentiel (200 ms - 2 s) |
| **ACCENT** | Interaction | Raccourcit le Decay (~200 ms) + charge cumulative sur le Cutoff |
| **SLIDE** | Glissement | 60 ms exponentiel + déclenchement Gate uniquement sur front montant |
