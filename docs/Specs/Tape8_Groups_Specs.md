# Tape 8 : groupes de 8 pistes (v1.0, validée le 2026-12-31)

Enregistrer séparément les 8 pistes de SeqFM, SeqTwine ou SeqSampler par un seul câble (**MULTI**), et les ranger sur une seule ligne. Complète [Tape8_Specs.md](Tape8_Specs.md) et [Tape8_Automation_Specs.md](Tape8_Automation_Specs.md). VCV Rack seulement. Maquette validée le 2026-12-31.

# L'essentiel

| Sujet | Choix |
|---|---|
| Un groupe | une ligne qui contient 8 pistes stéréo, A à H |
| Nombre | **3 au plus**, sur n'importe quelles lignes ; les autres lignes restent normales |
| Fermé | une ligne ; montage et R agissent sur les 8 pistes |
| Ouvert | ses pistes A à H prennent les 8 lignes, boutons et potards compris |
| Son | les 8 pistes sont mixées, puis passent par les réglages de la ligne |

Trois groupes et cinq pistes normales font 29 pistes. Mesuré avec 32 : 3,8 % d'un cœur en enregistrement, 210 Mo de mémoire, aucune perte. La mémoire d'un groupe n'est réservée qu'à sa création.

# Créer un groupe

- Brancher **MULTI** sur **IN L** d'une ligne **sans clip** : elle devient un groupe. Tape 8 reconnaît le câble à ses 16 canaux. IN R ne sert pas.
- Le groupe prend le nom du module branché (`SEQTWINE`), si la ligne porte encore son nom par défaut. Ses pistes s'appellent A à H.
- Clic droit sur le nom : *Group of 8 tracks*, pour créer un groupe ou revenir à une piste normale. Possible seulement si la ligne n'a **aucun clip**.
- Ligne qui a déjà des clips, ou quatrième câble MULTI : la ligne reste normale, additionne les canaux comme aujourd'hui, et un message le dit.
- Débrancher le câble ne change rien : le groupe et ses clips restent.

# Groupe fermé

La ligne porte l'étiquette `8 TRK ›` sous son nom. Ses clips montrent 8 petites bandes, une par piste, et le nom du groupe.

**Un bloc** est ce qu'on voit et déplace comme un clip : tous les clips des 8 pistes qui se chevauchent. Il commence avec le premier et finit avec le dernier. Deux prises bout à bout restent deux blocs, car aucun clip ne traverse la limite. Rien n'est mémorisé : si l'on décale un clip de la piste C dans le groupe ouvert, le bloc suit.

| Geste sur un bloc | Effet sur les 8 pistes |
|---|---|
| Déplacer, copier, dupliquer, supprimer, scinder | ensemble, sans changer leur décalage entre elles |
| Tirer un bord | rogne tout ce qui dépasse ; rallonge les clips qui touchent ce bord |
| Fondu | sur les clips qui touchent ce bord |
| Volume, transposition | la même valeur est ajoutée à chaque clip |
| Déplacer ou coller vers un autre groupe | A sur A, B sur B… |
| Déplacer ou coller vers une piste normale | refusé, avec un message |

Un bloc posé remplace ce qu'il recouvre, sur les 8 pistes. Fermé, un bloc se sélectionne toujours en entier.

Un geste = un seul Ctrl+Z.

# Groupe ouvert

- **Ouvrir** : double-clic sur le nom du groupe, ou Z au-dessus de lui.
- **Revenir** : `‹ ALL` au-dessus des noms, ou A (Échap : un seul niveau). R, M et S de la ligne sont à moitié allumés quand seules des pistes du groupe le sont. Le nom du groupe s'affiche à côté de `‹ ALL`.
- Les 8 lignes, les boutons R M S, les potards AUX 1, AUX 2, PAN, VOL et les vumètres sont ceux des pistes A à H.
- Chaque piste se monte comme une piste normale. Double-clic sur son nom, ou Z : elle prend tout l'écran ; Échap revient au groupe, puis à toutes les lignes.
- Les prises **IN** restent celles des lignes 1 à 8 : elles sont grisées.
- Transport, règle, boucle, marqueurs, CLK, RST, RUN et PATTERN ne changent pas. Ouvrir ou fermer pendant un enregistrement ne coupe rien.
- Pour passer un clip d'un groupe à une piste normale : Ctrl+C dans le groupe ouvert, puis Ctrl+V, souris sur la piste. De même dans l'autre sens : le clip va sur la piste du groupe ouvert qui est sous la souris.

# Enregistrer

- **R fermé** : arme ou désarme les 8 pistes. Allumé à moitié si seules certaines le sont.
- **R ouvert** : une seule piste. On peut refaire la piste C et garder les sept autres.
- Une prise remplace ce qu'elle recouvre, piste par piste, comme aujourd'hui.
- **Piste silencieuse** (jamais plus de 0,5 mV pendant toute la prise) : pas de clip, et le passage recouvert devient vide. Son fichier est supprimé.
- Un fichier par piste : `012_SEQTWINE_C.wav`.
- L'écoute de l'entrée et *Input arrives late* se règlent pour tout le groupe.
- Un groupe sans câble n'enregistre pas le mix : armé, il affiche `NO INPUT`. Seule une piste normale peut enregistrer le mix.
- Place : environ 140 Mo par minute et par groupe. `REC LEFT` en tient compte.

# Mixer

`pistes A–H (AUX, PAN, VOL, M, S) → somme → AUX, PAN, VOL, M, S de la ligne → MASTER`

- Les pistes d'un groupe neuf sont à 0 dB, PAN au centre : le groupe sonne comme la sortie MAIN du séquenceur avant VOLUME, puisque MULTI est déjà après sa page MIX.
- **Niveau du groupe** : huit pistes à 0 dB dépassent souvent 10 V (mesuré : 13 V avec SeqTwine, 30 V avec SeqFM ; leur MAIN les retient par une saturation douce). À la création d'un groupe, le VOL de la ligne, s'il est encore à 0 dB, passe à **−9 dB** ; il revient à 0 dB si le groupe est défait sans qu'on y ait touché. Le vumètre d'un groupe fermé montre le niveau **après VOL** (celui d'une piste seule reste avant) : rouge si le mix du groupe, ou une de ses pistes à l'entrée, dépasse 10 V.
- **Départs AUX** d'une piste du groupe : ils suivent aussi le VOL et le Mute du groupe. Baisser le groupe baisse donc sa réverbe. Avec l'option *avant le volume*, seul le Mute compte.
- **Solo dans un groupe** : il ne coupe que les autres pistes de ce groupe. Le S de la ligne met en solo le groupe entier.
- **TRACKS (POLY)** : 8 canaux comme aujourd'hui. Le canal d'un groupe est le mix de ses 8 pistes, avant les réglages de la ligne.

**Contrôleur MIDI** : les potards et boutons associés aux lignes 1 à 8 avec MIDI-Map **suivent la vue ouverte**. Groupe ouvert, ils règlent ses pistes A à H ; groupe fermé, les 8 lignes.

- Changer de vue ne change aucune valeur. Le potard agit dès le premier mouvement, sans saut, avec le rattrapage des modules Seq* : la valeur et le potard arrivent en butée ensemble.
- Boutons R, M, S : chaque appui inverse l'état affiché.
- Un potard associé alors que le groupe est ouvert vise cette piste-là : il ne suit pas la vue.

# Automation

- Le groupe a ses courbes (VOL, PAN, AUX 1, AUX 2, Mute), comme une piste normale, et chacune de ses pistes aussi. Les deux s'ajoutent.
- Fermé, on voit et on écrit les courbes du groupe ; ouvert, celles des pistes.
- Déplacer un bloc déplace les deux, si *Automation follows the clips* est actif. Un clip déplacé dans le groupe ouvert n'emporte que les courbes de sa piste.

# Importer et exporter

- WAV déposé sur un groupe fermé : piste A. Plusieurs fichiers d'un coup : A, B, C… Sur une piste du groupe ouvert : cette piste.
- **Exporter les pistes** : les 8 pistes de chaque groupe, un fichier chacune, comme les autres pistes : avant le mixage.
- Exporter le mix, dossier audio, *Move unused takes* : les groupes sont compris.

# Noms à l'écran

Le menu des clips a déjà un *Group*, qui réunit des clips en un seul. Pour éviter la confusion, il devient **Join clips** / **Split back**. Les morceaux existants ne changent pas.

# Sauvegarde

- Les anciens patchs s'ouvrent sans changement.
- Les groupes sont enregistrés à part des 8 lignes. Un patch avec groupes ouvert dans une version plus ancienne garde les lignes normales, mais perd les groupes s'il est enregistré avec elle.
- La vue ouverte est retenue dans le patch.

# Hors de cette version

Plus de 3 groupes, groupes de pistes normales, groupe dans un groupe, sorties séparées des pistes d'un groupe, conversion d'un groupe qui a des clips en piste stéréo (à la place : l'écouter en solo et enregistrer le mix sur une piste normale).

# Technique

- 8 lignes + 3 × 8 pistes = 32 pistes dans le moteur ; les masques actuels (32 bits) suffisent. Tampons réservés à la création du groupe, hors du thread audio.
- Paramètres Rack ajoutés à la fin de la liste : 3 × 8 pistes × 7 (R, M, S, AUX 1, AUX 2, PAN, VOL) = 168. La façade montre ceux de la vue. MIDI-Map réécrit sans arrêt ses paramètres : ceux des lignes ne sont donc que la position du potard ; seul leur mouvement compte, et la valeur de la ligne est gardée à part dès qu'elle en diffère.
- Les blocs sont calculés à partir des clips (tolérance 1 ms).

**Tests** : reconnaissance du câble, 24 pistes de groupe et 5 normales enregistrées puis relues à l'échantillon près, piste silencieuse, armement partiel, blocs (tous les gestes et leur annulation), mixage du groupe, départs AUX, solo, automation, anciens patchs, passage long de 10 minutes avec 3 groupes.

# Étapes

| | Contenu | À essayer |
|---|---|---|
| 4a | moteur à 32 pistes, création, enregistrement, lecture, ligne fermée, R / M / S / VOL du groupe | enregistrer 3 séquenceurs |
| 4b | groupe ouvert : vue, boutons, potards, montage par piste, automation | mixer et refaire une piste |
| 4c | montage des blocs, import, export, guides FR / EN, captures à refaire | un morceau entier |

# Décisions (2026-12-31)

- Le fichier d'une piste restée silencieuse est supprimé : seul cas où Tape 8 supprime une prise.
- Solo dans un groupe : local au groupe.
- Potards MIDI : ils suivent la vue ouverte.
- Export : 8 fichiers par groupe.
- *Group* des clips devient *Join clips*, *Ungroup* devient *Split back*.
