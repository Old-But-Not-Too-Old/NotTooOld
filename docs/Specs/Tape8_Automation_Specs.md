# Tape 8 : automation (v1.0, codée)

Codée et testée le 2026-12-29 (groupes `curves` et `auto` de `tests/Tape8_test.cpp`). Reste l'essai avec un vrai contrôleur MIDI. Complète [Tape8_Specs.md](Tape8_Specs.md).

Enregistrer les mouvements de **VOL, PAN, AUX 1, AUX 2 et Mute** de chaque piste, les voir, les corriger à la main, les effacer.

![Maquette : automation de VOL](img/Tape8_automation_mockup.png)

*Maquette, bouton VOL allumé. Trait plein : piste automatisée. Tirets : pas de courbe, le potard décide. En gris : 0 dB.*

# L'essentiel

| Sujet | Choix |
|---|---|
| Une courbe | par piste et par paramètre, soit 40 au plus ; des points reliés par des droites. Mute : des marches |
| Sans courbe | le potard commande, comme aujourd'hui |
| Avec une courbe | elle commande ; avant le premier point et après le dernier, la valeur reste fixe |
| Écrire | seulement si **AUTO** est allumé, pendant la lecture ou REC |
| Clips déplacés | l'automation les suit ; option du menu pour la laisser en place |

Hors v1 : MASTER, RET 1, RET 2, Solo, courbes arrondies, copier-coller de points.

# Voir

- Les cinq boutons à courbe affichent leur paramètre sur les 8 pistes. Un seul à la fois ; un nouvel appui revient aux clips.
- Bouton éteint : aucune courbe. Contour vif : au moins une piste est automatisée. Plein : affiché.
- Les clips passent en gris. Les courbes ont la couleur du paramètre, bordée de noir : AUX 1 bleu, AUX 2 violet, PAN vert, VOL orange, Mute jaune.
- Un potard automatisé **tourne à l'écran** avec sa courbe et porte un point blanc. Le bouton M s'allume de même.

# Enregistrer

1. Allumer **AUTO**, puis PLAY ou REC. Armer la piste n'est pas nécessaire.
2. Bouger un potard : la courbe est remplacée tant que le geste dure.
3. À la fin du geste :
   - s'il y a une suite à la courbe, elle reprend ;
   - sinon, la dernière valeur reste. Un fondu de sortie ne remonte donc pas tout seul.

- **Souris** : le geste dure tant que le bouton est tenu, même sans bouger.
- **Contrôleur, par MIDI-Map** : le lâcher n'est pas connu. Le geste finit après 0,5 s sans mouvement. Option du menu : il dure jusqu'à STOP.
- **Mute** : chaque appui écrit un changement. L'état dure jusqu'au changement suivant déjà écrit.
- **En boucle** : chaque tour réécrit seulement ce qui est touché. Un geste à cheval sur le retour est coupé en deux.
- Le geste est réduit à quelques points, avec un écart d'au plus 0,5 % de la course. Il n'est pas calé sur la grille.
- **Un geste = une annulation.** AUTO est éteint à l'ouverture d'un patch.

**AUTO éteint**, bouger un potard automatisé s'entend pendant le geste, puis la courbe reprend. Rien n'est écrit.

## Potards MIDI
Un potard MIDI n'est pas à la position de la courbe. On reprend le rattrapage des modules Seq* : il agit dès le premier mouvement, sans saut, et les deux arrivent en butée ensemble.

# Corriger à la main

**En zoom**, plusieurs paramètres peuvent être affichés : une bande par courbe, de haut en bas AUX 1, AUX 2, PAN, VOL, Mute. Hors zoom, un seul à la fois ; en quittant le zoom, le dernier affiché reste (`Tape8::showAuto`, `autoShown`).

Avec une courbe affichée, la souris agit sur elle, plus sur les clips. La règle, la boucle et le zoom ne changent pas.

| Geste | Effet |
|---|---|
| Clic dans le vide | ajoute un point |
| Glisser un point | le déplace, avec sa valeur affichée (`+3.4 dB`) ; il ne dépasse pas ses voisins |
| Maj en glissant | réglage fin de la valeur |
| Alt en glissant | ignore la grille |
| Glisser dans le vide | sélectionne une zone, sur une ou plusieurs pistes |
| Suppr, `DEL` | efface les points sélectionnés |
| Double-clic sur un point | l'efface |
| Clic droit sur un point | valeur exacte, effacer |
| Clic droit ailleurs | effacer la courbe : de la zone de boucle, ou de toute la piste |

- Le temps suit SNAP, la valeur est libre. Un point s'attire sur 0 dB ou au centre à 2 % près, sauf avec Alt ou Maj.
- **Mute** : glisser trace un passage coupé, ou le rouvre si on part d'un passage coupé. Un clic inverse une case de la grille.
- `SPLIT` et `DUP` sont inactifs dans cette vue.
- Menu : `Remove all automation`, après confirmation.

Une piste mesure 29 px de haut à 100 % de zoom : un pixel vaut environ 5 % de la course. D'où la valeur affichée, Maj et la saisie exacte.

# Avec les clips

| Action sur un clip | Automation dessous (les 5 paramètres) |
|---|---|
| Déplacer | part avec lui, et remplace celle de l'arrivée |
| Copier, coller, dupliquer | copiée |
| Changer de piste | va sur la nouvelle piste ; un paramètre sans courbe au départ laisse l'arrivée intacte |
| Scinder, rogner, fondus, volume | inchangée |
| Supprimer, nouvelle prise par-dessus | reste en place |

- Hors des zones de départ et d'arrivée, **aucune valeur ne change** : des points sont ajoutés aux limites.
- Option du menu, active par défaut : `Automation follows the clips`.
- Le volume par clip est indépendant : il s'applique avant VOL.

# Exports et sorties

- **Mix** : contient l'automation.
- **Pistes séparées et TRACKS (POLY)** : pris avant le mixage, donc sans automation.
- Départs AUX : ils suivent VOL et Mute automatisés, comme aujourd'hui.

# Technique

- **Les paramètres Rack ne sont jamais modifiés par une courbe.** MIDI-Map réécrit en permanence la dernière position de chaque potard : si la courbe écrivait aussi, les deux se battraient. La courbe va droit au mixeur, et le potard affiche la valeur jouée. À la prise à la souris, le paramètre reçoit d'abord cette valeur, pour ne pas sauter.
- Positions des points en temps musicaux, valeurs en course de potard (0 à 1). Un changement de tempo ou de fréquence ne décale rien.
- `src/Tape8Auto.hpp`, sans dépendance à Rack : courbe, lecture, réduction des gestes, copie de zones.
- Lecture toutes les 32 échantillons (0,7 ms), lissée par le mixeur. Coût visé : moins de 0,1 % de CPU.
- Le thread audio lit une version figée des courbes. Une modification en prépare une autre, échangée sans verrou. L'ancienne est libérée hors du thread audio.
- Les gestes passent par un tampon sans verrou ; un autre thread les réduit et les pose dans le morceau.
- Annulation : les courbes s'ajoutent aux clips dans l'historique existant. Sauvegarde dans le patch. Un ancien patch s'ouvre sans courbe.

# Tests

- Lecture : valeur exacte entre les points, avant, après, au saut de tête et au retour de boucle.
- Écriture : écart d'au plus 0,5 % avec le geste d'origine ; hors du geste, courbe inchangée ; boucle ; fin après 0,5 s.
- MIDI-Map simulé (valeur réécrite en permanence) : aucune écriture sans mouvement, aucun saut au premier mouvement.
- Déplacer, copier, annuler, rétablir : suites tirées au hasard, valeurs intactes hors des zones touchées.
- Aucun clic au début et à la fin d'un geste ; changement de tempo ; sauvegarde et relecture.

# Étapes

1. Courbes, lecture par le mixeur, affichage, potards qui bougent, sauvegarde
2. Correction à la main
3. Enregistrement avec AUTO, souris puis MIDI
4. Suivi des clips
5. Guides FR et EN

Les étapes 1 et 2 donnent déjà une automation utilisable, dessinée à la souris.

# Décisions

1. **Contrôleur MIDI** : fin du geste après 0,5 s sans mouvement ; option jusqu'à STOP.
2. **Fin d'un geste sans suite** : la dernière valeur reste.
3. **Clip supprimé** : son automation reste en place.
