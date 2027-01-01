# Tape 8 CV : automations vers d'autres modules (v0.6, 2027-01-01 : étapes 1 à 3 et copier-coller codés)

Module compagnon de [Tape 8](Tape8_Specs.md), VCV Rack seulement. Il envoie des automations en CV vers les modules qui font le son. Même largeur (77 HP), à placer juste dessous.

![Maquette : Tape 8 CV sous Tape 8](img/Tape8CV_mockup.png)

*Maquette. En haut, Tape 8 tel qu'il est aujourd'hui. En bas, le nouveau module. Changé depuis : les clips gris et les noms des pistes de Tape 8 n'y sont plus (voir Pistes).*

# L'essentiel

| Sujet | Choix |
|---|---|
| Nombre | 8 pistes de 4 CV (A, B, C, D), soit 32 courbes et 32 sorties |
| Pistes | **indépendantes des pistes audio** : un instrument peut en prendre aucune ou plusieurs, un effet AUX aussi |
| Liaison | automatique, sans câble |
| Transport, tempo, boucle, zoom, AUTO | ceux de Tape 8 |
| Sauvegarde | les courbes sont dans Tape 8 CV |
| Tape 8 | aucun changement visible ; les anciens patchs s'ouvrent comme avant |

Hors v1 : courbes qui suivent les clips, courbes arrondies, séquences de notes (V/oct), version MetaModule.

# Façade

- **Écran** : mêmes position et échelle que Tape 8, pour suivre le morceau d'un module à l'autre. Rien des pistes audio n'y apparaît.
- **Potards A à D** : à l'emplacement de AUX 1, AUX 2, PAN et VOL, avec les mêmes couleurs.
- **Boutons à courbe** : ajoutent ou retirent un CV de l'écran. Plusieurs CV d'une piste se dessinent l'un sur l'autre, chacun dans sa couleur ; le dernier ajouté est au premier plan, avec son nom sous celui de la piste ; les valeurs sont dans le bandeau et dans la vue agrandie. Maj + clic : ce CV seul. Il en reste toujours un.
- **LEVEL** : niveau des quatre CV, même de ceux qui ne sont pas affichés.
- **CV OUT** : une sortie par CV.
- **IN, TO, R** : enregistrement d'un CV externe (voir plus bas).
- **Bandeau** : Tape 8 relié, état (PLAY, REC, AUTO, LOOP), CV sous le pointeur, plage et tension de sortie.

Une ligne s'agrandit comme dans Tape 8 (double-clic sur son nom, ou Z) et montre tout de suite ses quatre courbes ; les boutons A à D en masquent ou en remontrent :

![Maquette : ligne BASS agrandie](img/Tape8CV_zoom.png)

# Une piste

- **Nom** : celui du module où va son premier câble (`VCF`), ou un nom tapé à la main, qui le remplace ; l'effacer le fait revenir. Sans câble ni nom : `TRACK 1`.
- **Couleur** : au choix parmi 8.
- Clic droit sur le nom : nom, couleur, et réglages des quatre CV.

# Un CV

- **Nom** : celui de l'entrée où la sortie est branchée (premier câble), par exemple `CUTOFF`. Un nom tapé à la main le remplace ; l'effacer le fait revenir. Sans câble ni nom : `CV A`. Raccourci s'il est trop long pour l'écran.
- **Plage** : 0–10 V (au départ), 0–5 V, 0–1 V, ±5 V, ±1 V ou **Gate** (marches 0 / 10 V). Clic droit sur le potard, la sortie ou le nom.
- **Sans courbe** : le potard donne la tension.
- **Avec une courbe** : elle commande, et le potard tourne avec elle.
- **À l'arrêt** : la sortie donne la valeur à la position de la tête. Le son est donc déjà réglé avant PLAY.
- Changer la plage garde la forme de la courbe.

# Dessiner les courbes

Mêmes gestes que l'automation de Tape 8 :

| Geste | Effet |
|---|---|
| Clic dans la piste | ajoute un point, calé sur SNAP (Alt : libre) |
| Glisser un point | le déplace entre ses voisins ; la tension s'affiche (Maj : réglage fin) |
| Double-clic sur un point | le supprime |
| Maj + clic sur un point | l'ajoute à la sélection ou l'en retire |
| Glisser dans le vide (Maj sur un gate) | sélectionne une zone calée sur SNAP (Alt : libre), sur une ou plusieurs lignes ; en vue agrandie, sur les bandes traversées |
| Ctrl+A, après un clic dans l'écran | sélectionne tout ce qui est affiché |
| Échap | désélectionne |
| Suppr ou DEL | supprime les points sélectionnés, et les passages des gates de la zone |
| Ctrl+C, COPY | copie la zone |
| Ctrl+V, PASTE | colle à la tête (calée sur SNAP en lecture), à partir de la ligne sous le pointeur ; avec le bouton, sur les lignes d'origine |
| Ctrl+D | duplique juste après la zone, qui suit |
| Clic droit sur un point | tension exacte, suppression |
| Clic droit ailleurs | Simplify, effacer dans la boucle, effacer la courbe, nom, plage |

- Plages ± : 0 V attire le point.
- **Zone** : elle porte sur toutes les courbes affichées ; sa fin appartient à la suite. Coller remplace la même durée et ne change rien en dehors. Chaque lettre va sur la même lettre, qui s'affiche si elle était masquée. Un CV sans courbe ne touche pas à l'arrivée. En vue agrandie, seule la ligne visible reçoit le collage.
- **Potard tourné** (souris ou MIDI) : son CV s'affiche au début du mouvement et y reste. S'il n'y avait qu'un CV affiché, il prend sa place ; sinon, il s'ajoute au premier plan.
- **Plusieurs CV superposés** : un clic ajoute un point sur celui du premier plan. Saisir un point d'un autre CV le fait passer devant ; sinon, clic droit sur sa courbe, *Bring to front*.
- **Gate** : glisser dessine ou efface un passage, un clic change une case de la grille.
- **Potard d'un CV qui a une courbe** : il tourne avec elle et porte un point blanc. Le tourner sans AUTO s'entend tant qu'il est tenu, sans rien écrire.

# Enregistrer et corriger

Mêmes règles et mêmes gestes que l'[automation de Tape 8](Tape8_Automation_Specs.md) : écriture si **AUTO** est allumé sur Tape 8 pendant la lecture ou REC, souris ou MIDI-Map, points, Maj, Alt, zone, Simplify, un geste = une annulation.

La barre d'espace, le clic dans la règle, le zoom et le défilement agissent sur Tape 8 : les deux écrans bougent ensemble.

# Raccourcis

Ils agissent quand le pointeur est n'importe où sur Tape 8 CV, et commandent Tape 8.

| Touche | Effet |
|---|---|
| Espace | lecture, pause |
| 7, 8 (pavé numérique) | REC, AUTO |
| Ctrl+L | LOOP |
| Z, A, Échap | agrandir la ligne, revenir aux 8 lignes |
| 1, 2, 3, 0 | ajouter ou retirer A, B, C, D (mêmes touches que AUX 1, AUX 2, PAN, VOL) |
| 4 | les quatre CV, ou un seul |
| R | armer l'entrée CV de la ligne |

Écrire une automation ne demande pas REC : AUTO puis PLAY suffisent.

# Enregistrer un CV externe

Pour garder le mouvement d'un LFO ou d'un séquenceur, puis le retoucher.

1. Brancher le CV sur **IN**. Câble polyphonique : canaux 1 à 4 vers A à D. Câble mono : vers le CV choisi dans **TO**.
2. Allumer **R** sur la ligne, puis AUTO et PLAY sur Tape 8.
3. La courbe est remplacée du début de l'écriture jusqu'à STOP, ou jusqu'à ce que R ou AUTO soit éteint.

- L'entrée est lue dans la plage du CV, et limitée à cette plage.
- Pendant l'écriture, la sortie suit l'entrée.
- R est éteint à l'ouverture d'un patch.
- Un mouvement sans suite garde sa dernière valeur ; une courbe qui avait une suite la reprend.
- En boucle, chaque tour remplace le précédent. Une annulation par tour, pour toutes les entrées ensemble.
- Une plage Gate passe à l'état haut au-dessus de 1 V.
- La courbe est réduite pendant l'écriture, avec un écart d'au plus 0,5 % de la plage : une trentaine de points pour un LFO lent, environ 140 par seconde pour un LFO à 11 Hz. Au-delà de 200 points, elle est rangée sous forme compacte dans le patch. C'est bien pour un filtre, pas pour des notes : 0,5 % de 10 V font 50 mV, soit plus d'un demi-ton.

# Liaison avec Tape 8

- Un seul Tape 8 dans le patch : relié automatiquement, où qu'il soit. Plusieurs : le plus proche au-dessus, sinon choix dans le menu. Le choix est gardé dans le patch.
- Le menu règle la fin d'un geste MIDI (0,5 s sans mouvement, ou STOP), comme sur Tape 8 mais séparément.
- Deux Tape 8 CV peuvent suivre le même Tape 8.
- **Sans Tape 8** : `NO TAPE 8`, les courbes restent et les sorties gardent la valeur de la dernière position.
- Supprimer un des deux modules ne modifie pas l'autre.

# Technique

- **Tape 8** : ni paramètre, ni prise, ni donnée de patch en plus. Il expose une petite structure, `src/Tape8Link.hpp` : position, tempo, état, boucle, vue, AUTO, et demandes (lecture, tête, zoom).
- **Structure figée et numérotée** : pendant le développement, Tape 8 est dans NotTooOld et Tape 8 CV dans NotTooOld_dev, donc dans deux bibliothèques compilées séparément. Une version inconnue affiche `UPDATE TAPE 8`.
- Le module relié est retrouvé par son identifiant à chaque pas de contrôle, jamais par un pointeur gardé : Tape 8 peut être supprimé à tout moment.
- **Courbes** : `Tape8Auto.hpp` réutilisé (lecture, écriture des gestes, réduction). Ses tailles (32 pistes × 5 paramètres) contiennent déjà 8 × 4 CV. Un gate est une courbe ordinaire, haute au-dessus de la moitié : changer de plage garde la forme.
- **Écran** : la vue automation de `Tape8.cpp` est liée à `Tape8`. Tape 8 CV en a sa propre version, avec les mêmes gestes, pour ne pas toucher à l'écran publié ; les couleurs et les dessins communs sont dans `src/Tape8Ui.hpp`.
- Sorties calculées toutes les 32 échantillons, avec interpolation ; sauts et gates francs. CPU visé : moins de 0,2 % d'un cœur.

# Tests

- Suites actuelles de Tape 8 inchangées et réussies après l'extraction de l'écran.
- Patchs Tape 8 enregistrés avec la version publiée : ouverture et nouvelle sauvegarde, comparaison du contenu.
- Valeur de sortie exacte dans chaque plage ; arrêt, saut de tête, retour de boucle.
- Entrée CV : écart d'au plus 0,5 %, poly et mono, boucle.
- Suppression de chaque module pendant la lecture, duplication, deux Tape 8, ouverture du patch dans les deux ordres.

# Étapes

1. Liaison, façade, 32 potards et sorties, noms et plages, affichage synchronisé, raccourcis
2. Courbes dessinées à la souris, sauvegarde, vue agrandie
3. Écriture avec AUTO : souris, MIDI, puis entrées CV
4. COPY / PASTE (fait), guides FR et EN (faits)

Un essai dans Rack après chaque étape. Le module est utilisable dès l'étape 2.

# Décisions

Validé le 2027-01-01 : module séparé sous Tape 8 ; 4 CV par piste ; pas de suivi des clips en v1 ; entrées CV dès la v1.

Validé ensuite le même jour : une prise IN par ligne, polyphonique, avec TO pour un câble mono ; AUTO commun, sur Tape 8 ; mêmes raccourcis clavier que Tape 8 ; nom des CV repris du câble ou tapé à la main ; nom du module : Tape 8 CV (slug `Tape8CV`).

Changé après l'essai de l'étape 1, le même jour : pistes CV indépendantes des pistes audio (noms et couleurs propres, plus de clips gris) ; plusieurs CV affichés ensemble hors de la vue agrandie.
