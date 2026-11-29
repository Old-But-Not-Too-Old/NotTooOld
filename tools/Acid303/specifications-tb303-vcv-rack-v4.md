# Spécifications Techniques : Réplique Roland TB-303 (Module Autonome VCV Rack)

Ce document définit le cahier des charges technique et fonctionnel pour concevoir une réplique fidèle de la voix de synthèse de la **Roland TB-303** sous forme de module autonome (sans séquenceur intégré) pour **VCV Rack**.

---

## 1. Architecture Sonore & Comportement DSP

### 1.1. L'Oscillateur (VCO)
* **Formes d'onde :** Uniquement **Dent de scie (Sawtooth)** et **Carrée (Square)**, sélectionnables via un interrupteur.
* **Spécificité de l'onde carrée :** Elle n'est pas générée nativement mais issue d'un circuit *waveshaper* (à transistors) alimenté par la dent de scie. Elle présente un **rapport cyclique asymétrique** (~40/60) et des angles légèrement arrondis/saturés dans le bas du spectre.
* **Plage de fréquences :** ~30 Hz à 500 Hz (optimisée pour les registres de basse).

### 1.2. Le Filtre (VCF) — *Le cœur du caractère sonore*
* **Topologie :** Filtre passe-bas en échelle de diodes (**Diode Ladder**).
* **Pente :** **18 dB/octave** (et non 24 dB/oct). Bien que composé de 4 étages, un condensateur de couplage modifie la réponse en fréquence pour produire cette pente caractéristique de 18 dB/oct.
* **Résonance (Q) :** Ne va **pas jusqu'à l'auto-oscillation** sur une unité d'origine. À forte résonance, les basses fréquences conservent leur assise mais le signal sature légèrement de manière organique.
* **Plage de coupure (Cutoff) :** Restreinte (environ 40 Hz à 2,5 kHz).

### 1.3. Enveloppes, VCA et Circuit d'Accent
Dans la TB-303, l'enveloppe, l'accent et le filtre sont **interdépendants** (circuit *Accent Sweep*) :
* **Enveloppe principale (MEG) :** Enveloppe **AD** simple (Attack fixe ~3 ms, Decay variable de 200 ms à 2 sec). Pas de Sustain ni de Release complexes.
* **VCA :** Piloté par une enveloppe fixe très courte déclenchée par le Gate, avec un léger relâchement pour éviter les clics, modulée en amplitude lors d'un accent.
* **Comportement de l'Accent (Crucial) :** Lorsqu'un pas est accentué :
  1. Le gain du VCA augmente.
  2. Le temps de **Decay de l'enveloppe du filtre se raccourcit** automatiquement (devient fixe et très rapide, autour de 200 ms) pour produire le claquement typique (*squelch*).
  3. **Effet d'accumulation (*Wow effect*) :** Si plusieurs notes accentuées s'enchaînent rapidement, le condensateur du circuit d'accent n'a pas le temps de se décharger complètement, faisant monter progressivement la fréquence de coupure du filtre à chaque pas.

### 1.4. Logique Slide & Gate (Pilotage Externe)
Sans séquenceur intégré, le comportement emblématique de la 303 repose sur la gestion des signaux entrants :
* **Slide (Portamento) :** Géré par un filtre passe-bas (slew limiter exponentiel) appliqué à l'entrée `V/Oct` lorsque l'entrée `Slide` est active (> 1V).
* **Temps de Slide (Modifié avec valeur d'origine par défaut) :** Contrairement à l'originale câblée en dur, un potentiomètre permet de faire varier la constante de temps du glissement (de **0 ms à 500 ms**). **À l'initialisation du module dans VCV Rack, ce paramètre est réglé par défaut sur ~60 ms** (valeur historique exacte du circuit RC de la TB-303).
* **Comportement Legato :** Pour que l'enveloppe ne se redéclenche pas lors d'un slide, le séquenceur externe doit maintenir son signal `Gate` actif (100 % de la durée du pas) entre la note glissée et la note suivante. Le module déclenche son enveloppe uniquement sur un **front montant** (*rising edge*) du jack `Gate`.

---

## 2. Interface en Façade (Contrôles & Knobs)

### 2.1. Contrôles Principaux (6 Potentiomètres Historiques + Slide Time)
1. **Tuning :** Accordage fin de l'oscillateur (±1 octave ou ±7 demi-tons). Défaut : `0.0` (accordage nominal).
2. **Cutoff :** Fréquence de coupure du filtre passe-bas (40 Hz à 2,5 kHz).
3. **Resonance :** Résonance du filtre (jusqu'au seuil avant auto-oscillation).
4. **Env Mod :** Quantité de modulation de l'enveloppe appliquée au Cutoff.
5. **Decay :** Temps de déclin de l'enveloppe du filtre (200 ms à 2 sec).
6. **Accent :** Intensité globale de l'effet d'accent (impact sur le VCA et le *Sweep* du filtre).
7. **Slide Time :** Temps de glissement du portamento (plage : `0 ms` à `500 ms`). **Valeur par défaut à l'initialisation : `60 ms`**.

### 2.2. Contrôles Complémentaires (VCV Rack)
* **Waveform (Switch 2 positions) :** Sélection entre **Saw** (dent de scie) et **Square** (carrée asymétrique). Défaut : `Saw`.
* **Volume (Output Level) :** Niveau de sortie général du VCA.
* **Atténuateurs CV (Trimpots recommandés) :** Petits potentiomètres dédiés aux entrées *Cutoff CV*, *Resonance CV*, *Env Mod CV* et *Slide Time CV* pour doser l'amplitude des modulations externes.

---

## 3. Connectique (Jacks Input / Output)

### 3.1. Jacks d'Entrée (Inputs)

| Nom du Jack | Type de signal (Standard VCV) | Rôle dans le moteur 303 |
| :--- | :--- | :--- |
| **V/Oct** | CV (1V/octave) | Contrôle la hauteur de note (pitch) du VCO. |
| **Gate** | Gate (0V / +10V) | Déclenche l'enveloppe sur front montant et ouvre le VCA. Maintenir haut pour le *Legato*. |
| **Accent** | Gate ou CV (0V à +10V) | Active le circuit d'accentuation. *(Gérer en CV continu permet de doser l'accent via la vélocité).* |
| **Slide** | Gate (0V / +10V) | Active le circuit de portamento sur l'entrée *V/Oct* tant que le signal est haut (> 1V). |
| **Slide Time CV** | CV (0V à +10V ou ±5V) | Modulation externe de la durée du glissement (s'additionne au potentiomètre *Slide Time*). |
| **Cutoff CV** | CV (-5V à +5V ou 0V à +10V) | Modulation externe de la fréquence de coupure (LFO, enveloppe externe). |
| **Resonance CV** | CV (0V à +10V) | Modulation externe de la résonance du filtre. |
| **Env Mod CV** | CV (0V à +10V ou ±5V) | Modulation externe de la profondeur d'action de l'enveloppe sur le filtre (s'additionne au potentiomètre *Env Mod*). |

### 3.2. Jacks de Sortie (Outputs)

| Nom du Jack | Type de signal | Rôle |
| :--- | :--- | :--- |
| **Out** | Audio (-5V à +5V) | Sortie audio principale post-VCA. |
| **Env Out** | CV (0V à +10V) | Sortie de l'enveloppe interne (incluant les pics d'accent) pour moduler d'autres modules. |

---

## 4. Tableau Récapitulatif des Paramètres Cibles

| Bloc | Paramètre clé | Valeur / Comportement cible |
| :--- | :--- | :--- |
| **VCO** | Onde Carrée | Asymétrique (~40/60 via saturation/shaping de la Saw) |
| **VCF** | Type & Pente | Diode Ladder, 18 dB/oct, sans auto-oscillation |
| **ENV** | Courbe | Attack fixe (3 ms), Decay exponentiel (200 ms – 2 s) |
| **ACCENT** | Interaction | Raccourcit le Decay à ~200 ms + charge cumulative sur le Cutoff |
| **SLIDE** | Activation & Durée | Gate On/Off + Slew exponentiel réglable (0–500 ms, **défaut : 60 ms**) |
| **CV MOD** | Entrées externes | `Cutoff CV`, `Resonance CV`, `Env Mod CV`, `Slide Time CV` |
