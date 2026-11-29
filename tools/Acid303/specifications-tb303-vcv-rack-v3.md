# Spécifications Techniques — Réplique TB-303 pour VCV Rack

Ce cahier des charges définit l'architecture sonore, le comportement des circuits et l'interface d'un module de synthèse autonome inspiré de la **Roland TB-303** pour **VCV Rack** (sans séquenceur intégré, conçu pour être piloté par un séquenceur externe).

---

## 1. Architecture du Moteur Sonore (DSP)

### 1.1 Oscillateur (VCO)
L'oscillateur est volontairement minimaliste mais possède des caractéristiques analogiques spécifiques :
* **Formes d'onde :** Uniquement **Dent de scie (Sawtooth)** et **Carrée (Square)**, sélectionnables via un interrupteur à 2 positions.
* **Spécificité de l'onde carrée :** Elle n'est pas générée par un comparateur idéal, mais via un circuit *waveshaper* alimenté par la dent de scie. Elle présente un **rapport cyclique asymétrique** (environ 40/60) et des angles légèrement arrondis/saturés dans le bas du spectre.
* **Plage de fréquences :** Optimisée pour les registres de basse (environ 30 Hz à 500 Hz en base, extensible via V/Oct).

### 1.2 Filtre (VCF) — *Diode Ladder*
Le filtre est l'élément déterminant du caractère sonore :
* **Topologie :** Filtre passe-bas en échelle de diodes (**Diode Ladder**).
* **Pente :** **18 dB/octave** (et non 24 dB/oct). Bien que composé de 4 étages, un condensateur de couplage modifie la réponse en phase et en fréquence pour produire cette pente de 18 dB/oct.
* **Résonance (Q) :** Ne doit **pas atteindre l'auto-oscillation** à son réglage maximum. À forte résonance, le signal subit une légère saturation douce sans perte totale des basses fréquences.
* **Plage de coupure (Cutoff) :** Plage restreinte fidèle à l'originale (environ 40 Hz à 2,5 kHz hors modulation d'enveloppe).

### 1.3 Enveloppes, VCA et Circuit d'Accent
Dans la TB-303, l'enveloppe, le VCA et le filtre interagissent de manière non linéaire :
* **Enveloppe principale (MEG) :** Enveloppe **AD** (Attack fixe à ~3 ms, Decay exponentiel variable de 200 ms à 2 sec). Pas de Sustain ni de Release réglables.
* **VCA :** Piloté par une enveloppe dédiée déclenchée par le `Gate`, avec un temps de relâchement très court pour éviter les clics numériques.
* **Comportement du circuit d'Accent :** Lorsqu'un pas est accentué :
  1. **Gain VCA :** Augmentation immédiate de l'amplitude de sortie.
  2. **Raccourcissement du Decay :** Le temps de déclin de l'enveloppe du filtre est forcé à une valeur fixe très courte (~200 ms), quelle que soit la position du potentiomètre *Decay*, créant le claquement caractéristique (*squelch*).
  3. **Accumulation (*Wow effect*) :** Si plusieurs notes accentuées s'enchaînent rapidement, le condensateur du circuit d'accent n'a pas le temps de se décharger complètement, ce qui fait monter progressivement la fréquence de coupure du filtre à chaque pas accentué.

---

## 2. Logique Slide & Gate (Pilotage Externe)

En l'absence de séquenceur interne, le module interprète les signaux externes de la manière suivante :
* **Déclenchement (Gate) :** L'enveloppe ne se déclenche que sur un **front montant** (*rising edge*, seuil > 1V) de l'entrée `Gate`. Si un séquenceur maintient le `Gate` à l'état haut d'une note à l'autre, l'enveloppe n'est pas redéclenchée (**mode Legato**).
* **Glissement (Slide) :** Lorsque l'entrée `Slide` reçoit un signal haut (> 1V), un filtre passe-bas analogique (slew limiter exponentiel) est activé sur la tension d'entrée `V/Oct`.
  * **Valeur d'origine par défaut :** À l'initialisation du module dans VCV Rack (`configParam`), le potentiomètre *Slide Time* est réglé par défaut sur la constante de temps historique de la TB-303 (**~60 ms**).
  * **Modulation moderne :** L'utilisateur peut ajuster manuellement cette durée (de 0 ms à ~500 ms) via le potentiomètre dédié ou la moduler dynamiquement via l'entrée `Slide Time CV`.

---

## 3. Interface en Façade (Knobs & Switches)

### 3.1 Contrôles Historiques
1. **Tuning :** Accordage fin de l'oscillateur (±1 octave ou ±7 demi-tons).
2. **Cutoff :** Fréquence de coupure de base du filtre passe-bas (40 Hz à 2,5 kHz).
3. **Resonance :** Intensité de la résonance (jusqu'au seuil avant auto-oscillation).
4. **Env Mod :** Quantité de modulation envoyée par l'enveloppe principale vers le Cutoff du filtre.
5. **Decay :** Temps de déclin de l'enveloppe du filtre (200 ms à 2 sec, ignoré sur les pas accentués).
6. **Accent :** Intensité globale de l'effet d'accentuation (dosage du pic de volume et du *Sweep* du filtre).

### 3.2 Contrôles Complémentaires (Adaptation VCV Rack)
7. **Slide Time :** Réglage de la durée du portamento (plage : `0 ms` à `500 ms`, **valeur par défaut à l'initialisation : `60 ms`**).
8. **Waveform (Switch 2 positions) :** Sélecteur de forme d'onde (`Saw` / `Square`).
9. **Volume :** Niveau de sortie audio général post-VCA.
10. **Atténuateurs CV (Trimpots) :** Dosage bipolaire ou unipolaire pour les entrées `Cutoff CV`, `Resonance CV` et `Slide Time CV` *(recommandé)*.

---

## 4. Connectique (Jacks Input / Output)

### 4.1 Entrées (Inputs)

| Nom du Jack | Type de Signal | Plage Standard VCV | Description / Rôle |
| :--- | :--- | :--- | :--- |
| **V/Oct** | CV | 1V / Octave | Contrôle la hauteur de note (pitch) du VCO. |
| **Gate** | Gate | 0V / +10V | Déclenche l'enveloppe (front montant) et ouvre le VCA. |
| **Accent** | Gate / CV | 0V à +10V | Active le circuit d'accentuation (> 1V) ou module son intensité proportionnellement à la tension reçue. |
| **Slide** | Gate | 0V / +10V | Active le circuit de portamento sur l'entrée *V/Oct* tant que le signal est haut (> 1V). |
| **Cutoff CV** | CV | -5V à +5V | Modulation externe de la fréquence de coupure du filtre. |
| **Resonance CV** | CV | 0V à +10V | Modulation externe de la résonance du filtre. |
| **Slide Time CV** | CV | -5V à +5V / 0-10V | Modulation externe de la durée du glissement (*Slide Time*). |
| **Env Mod CV** | CV | 0V à +10V | *(Optionnel)* Automatisation de la profondeur de modulation de l'enveloppe. |

### 4.2 Sorties (Outputs)

| Nom du Jack | Type de Signal | Plage Standard VCV | Description / Rôle |
| :--- | :--- | :--- | :--- |
| **Out** | Audio | -5V à +5V | Sortie audio principale post-VCA. |
| **Env Out** | CV | 0V à +10V | *(Optionnel)* Sortie de l'enveloppe interne (incluant les pics d'accent) pour moduler d'autres modules. |

---

## 5. Tableau Récapitulatif des Cibles DSP

| Bloc | Paramètre | Comportement / Valeur cible |
| :--- | :--- | :--- |
| **VCO** | Onde Carrée | Asymétrique (waveshaping issu de la Saw) |
| **VCF** | Architecture | Diode Ladder, pente 18 dB/oct, sans auto-oscillation |
| **ENV** | Courbe AD | Attack fixe ~3 ms, Decay exponentiel (200 ms – 2 s) |
| **ACCENT** | Interaction | Force Decay à ~200 ms + charge cumulative sur le Cutoff |
| **SLIDE** | Portamento | **60 ms par défaut** (variable via knob/CV) + mode Legato |
