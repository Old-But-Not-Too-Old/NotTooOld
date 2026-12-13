# XLMap — Spécifications (v0.1, brouillon)

# Contexte

Module **VCV Rack uniquement** qui sert d'éditeur de mapping MIDI pour un contrôleur **Novation Launch Control XL mk1**. Les patchs sont préparés dans VCV Rack puis exportés vers le 4ms MetaModule (`.yml`) par le module Hub MetaModule.

- Aujourd'hui, l'utilisateur fait ses mappings avec le module Core **MIDI-MAP**. C'est fiable (les mappings arrivent correctement dans le `.yml`) mais fastidieux : pas de vue du contrôleur, pas de presets par template, pas de retour LED.
- Le module XLMap **n'est pas porté sur MetaModule** : il est absent de `plugin-mm.json` et de `CMakeLists.txt`. Sur le MetaModule il ne se charge pas, comme MIDI-MAP aujourd'hui, mais les mappings exportés restent valides.
- Slug et nom proposés : **`XLMap`** / **XL Map**. Description `plugin.json` sans marque dans le nom (ex. *« Visual MIDI mapper for 24-knob / 8-fader / 16-button controllers »*). La compatibilité « Launch Control XL » peut être citée dans le manuel.

# Contrainte d'export MetaModule (constatée dans le code 4ms)

Source : dépôt `4ms/4ms-vcv`, `src/mapping/midi_modules.cc` et `src/mapping/patch_writer.cc`.

1. L'exporteur ne détecte les mappings MIDI que dans les modules dont le **slug de modèle vaut `MIDI-Map`** (`module->model->slug == "MIDI-Map"`). Il lit leur `dataToJson()` et n'utilise pas les `ParamHandle`. Un mapping fait par un autre module (XLMap, stoermelder MIDI-CAT…) **n'est pas exporté**.
2. Champs lus : `maps[] = {cc, moduleId, paramId}` et `midi.channel` (un seul canal par module MIDI-Map, ou omni). `smooth` est lu mais pas exporté.
3. Écrit dans le `.yml` : `midi_maps` avec `panel_knob_id = MidiCC0 + cc`, `min = 0`, `max = 1`, `curve_type = 0`. Donc **pas de plage min/max ni de courbe** à l'export.
4. **CC uniquement** : les Notes ne sont pas exportées par MIDI-Map. Une entrée avec `cc == 0` est ignorée.

Conséquence : **XLMap ne fait pas le mapping lui-même. Il pilote des modules Core MIDI-MAP** placés à côté de lui, qui restent la source de vérité, dans VCV comme dans le `.yml`.

# Architecture retenue

```
[ XLMap ] [ MIDI-MAP (template U1) ] [ MIDI-MAP (template U2) ] ...
   éditeur     cibles d'export : un MIDI-MAP par template utilisé
```

- XLMap est un **éditeur**. Il écrit la table de mapping de chaque MIDI-MAP voisin via `dataFromJson()` : `maps`, `midi.driver`, `midi.deviceName` et `midi.channel`.
- Les MIDI-MAP sont détectés **à droite** de XLMap, en chaîne contiguë via `rightExpander`, en vérifiant `plugin->slug == "Core"` et `model->slug == "MIDI-Map"`.
- Dans VCV, ce sont les MIDI-MAP qui déplacent réellement les paramètres. Le comportement dans VCV est donc identique à celui du MetaModule. Cela évite aussi un conflit : VCV n'accepte qu'un seul `ParamHandle` par paramètre.
- XLMap a sa propre entrée MIDI (positions des contrôles, learn, détection du template) et sa propre sortie MIDI (LEDs).
- **Alternative écartée** : donner à XLMap le slug de modèle `MIDI-Map` et imiter son JSON. Ça marcherait aujourd'hui parce que l'exporteur ne vérifie pas le slug du plugin, mais ça casserait au premier durcissement côté 4ms.

# Fonctions

## 1. Panneau
- Disposition du LCXL mk1 : 3 rangées de 8 knobs (Send A, Send B, Pan/Device), 8 faders, 8 boutons Focus, 8 boutons Control, et à droite Device, Mute, Solo, Record Arm, Up, Down, Left, Right.
- Chaque contrôle est un **sélecteur** (cliquable) avec un indicateur d'état : non mappé, mappé, sélectionné/learn.
- Le knob ou fader affiché suit la position reçue du contrôleur. C'est un affichage seulement : on ne le tourne pas à la souris.
- Afficheur texte : template actif, contrôle sélectionné, cible (`Module : paramètre`), CC/canal.
- Pas de jacks. Largeur libre (VCV seul).

## 2. Presets contrôleur (un par template)
Un **preset contrôleur** décrit ce qu'envoie un template du LCXL : pour chaque contrôle, son canal, son numéro de CC et son type (knob/fader, ou bouton momentané/toggle).

- **16 slots** : templates User 1-8 et Factory 1-8. Valeurs par défaut : celles des templates factory du LCXL mk1 (à vérifier dans le *Programmer's Reference Guide*).
- **Learn contrôleur** : sélectionner un contrôle sur le panneau, puis bouger le contrôle physique. Son canal et son CC sont enregistrés.
- **Sauvegarde et rappel** : `Save preset…` / `Load preset…` dans le menu contextuel, en fichiers `.json` dans `asset::user("NotTooOld_dev/XLMap/")`. Un fichier peut contenir les 16 templates (« profil contrôleur complet »).
- Le preset contrôleur est aussi sauvé dans le patch (`dataToJson`), donc un patch reste autonome.
- **Détection automatique du template** : le LCXL mk1 envoie un SysEx au changement de template (`F0 00 20 29 02 11 77 <tt> F7`, à vérifier). XLMap bascule l'affichage sur ce template.
- **Avertissements** :
  - un contrôle en Note (boutons des templates factory) ne peut pas être exporté. Il faut configurer ce bouton en **CC** dans le template user (Novation Components) ;
  - CC 0 non exporté ;
  - doublon canal+CC dans un même template.

## 3. Mapping vers le patch
- **Learn cible**, comme MIDI-MAP : sélectionner un contrôle (sur le panneau ou en bougeant le contrôle physique), puis cliquer/toucher un paramètre d'un module du rack (`APP->scene->rack->touchedParam`).
- Menu contextuel d'un contrôle : `Unmap`, et `Go to target` (centre la vue sur le module ciblé).
- Menu global : liste de tous les mappings du template actif, `Clear template`, `Clear all`.
- Chaque template utilisé ↔ un MIDI-MAP voisin. Si un template a des mappings mais pas de MIDI-MAP associé, un message propose **« Ajouter un MIDI-MAP »**, qui l'insère à droite de la chaîne.
- Re-synchronisation des MIDI-MAP : à chaque modification, et au chargement du patch. Si un MIDI-MAP a été modifié à la main, XLMap propose « importer » ou « écraser ».
- **Pas de min/max ni de courbe en v1** : l'export ne les transmet pas, et l'objectif est un patch identique dans VCV et sur MetaModule.

## 4. Retour LED (mk1 : boutons, rouge ou éteint)
- Pour chaque bouton mappé, la LED est **rouge si la valeur du paramètre cible est > 0,5**, éteinte sinon. Une option permet plutôt « rouge = bouton mappé ».
- Envoi par SysEx LCXL mk1 (`F0 00 20 29 02 11 78 <template> <index> <valeur> F7`, valeurs off/rouge à vérifier). Seuls les changements sont envoyés, au plus ~30 Hz, depuis le thread UI (pas depuis `process()`).
- Au changement de template, ou à la reconnexion, tout l'état des LEDs du template est renvoyé.
- **Uniquement dans VCV** : sur le MetaModule, XLMap n'est pas chargé et le LCXL garde son comportement LED interne.

## 5. Boutons momentanés / toggle
MIDI-MAP applique `valeur CC / 127` au paramètre. Un bouton momentané envoie donc 1 à l'appui et 0 au relâchement. Pour un effet toggle, il faut **régler le bouton en toggle dans le template user** (Novation Components), ce qui donne le même comportement dans VCV et sur MetaModule. XLMap le note dans son preset contrôleur, pour l'affichage seulement.

# Tests à faire avant de coder (bloquants)

| # | Test | Si échec |
|---|---|---|
| T1 | Patch avec **deux MIDI-MAP** (canaux 1 et 2) → export `.yml` → les deux jeux sont-ils dans `midi_maps` et fonctionnent-ils sur MetaModule ? (L'exporteur semble ne remplir qu'une structure `ccs`.) | Un seul MIDI-MAP en omni, avec **CC distincts entre templates** : XLMap contrôle l'unicité |
| T2 | Un MIDI-MAP réglé sur un canal précis est-il respecté sur MetaModule (`midi_chan`) ? | Idem T1 |
| T3 | `dataFromJson()` appelé sur un MIDI-MAP depuis un autre module (thread UI) recrée bien les mappings, sans crash ni verrou | Passer par `moduleFromJson` / commande d'historique |
| T4 | Format SysEx LED et template du LCXL mk1 (*Programmer's Reference Guide*) | — |
| T5 | Bouton en mode toggle dans un template user mk1 : la LED suit-elle sans XLMap ? | Accepter que la LED ne reflète l'état que dans VCV |

# Hors périmètre v1
- Version MetaModule du module.
- Plage min/max, courbes, soft takeover (non exportables).
- Autres contrôleurs (XL mk2/mk3, Launch Control…). Prévoir néanmoins la description du contrôleur sous forme de table, pour pouvoir l'étendre plus tard.

# Intégration dans le plugin
- `src/XLMap.cpp`, déclaré dans `plugin.hpp` / `plugin.cpp` et dans `plugin.json`.
- **Pas** dans `plugin-mm.json` ni dans `CMakeLists.txt`. Le `p->addModel(modelXLMap)` doit être sous `#ifndef METAMODULE`, pour que le build MetaModule ne cherche pas le symbole.
- `res/XLMap.svg` généré par script (`tools/XLMap/`), avec le layout en en-tête `src/XLMapLayout.hpp`, comme les autres modules.
