# RECORDER — Guide utilisateur

**Module : Recorder** · 10 HP · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule)) · stéréo

<p align="center"><img src="img/Recorder_panel.png" alt="Façade de Recorder dans VCV Rack" width="180"></p>

Recorder est un enregistreur stéréo au format WAV.
Il enregistre IN L / IN R dans un fichier WAV nommé avec la date et l'heure, puis relit le dernier
enregistrement ou n'importe quel fichier WAV choisi avec LOAD.

## Commandes

| Élément | Rôle |
|---|---|
| **Écran** | État (READY / REC / SAVING... / PLAY), durée, nom du fichier, format, réduction du limiteur, vu-mètre L/R en dBFS |
| **GAIN** | Gain d'enregistrement et du THRU, −12 à +12 dB (0 dB : un signal de 5 V crête est enregistré à −3 dBFS) |
| **CLIP** | S'allume si le signal dépasse 0 dBFS avant le limiteur : baisser GAIN |
| **LIMIT** | Haut = limiteur actif (plafond −0,3 dBFS, anticipation de 1,5 ms, sans écrêtage). Bas = écrêtage net à 0 dBFS |
| **REC** | Démarre l'enregistrement, ou l'arrête et ferme le fichier. Clignote pendant la sauvegarde |
| **PLAY** | Lance la lecture du dernier fichier enregistré ou chargé, ou l'arrête (fondu de 5 ms). S'arrête seul à la fin du fichier |
| **LOAD** | Ouvre le navigateur de fichiers pour choisir un WAV. La lecture démarre dès que le fichier est choisi |
| **REC TRIG / PLAY TRIG** | Un trigger fait la même chose qu'un appui sur le bouton correspondant |
| **IN L / IN R** | Entrées enregistrées. IN L seule alimente aussi la droite (mono vers stéréo) |
| **OUT L / OUT R** | Pendant la lecture : le fichier, au niveau de l'enregistrement (un fichier enregistré à 5 V ressort à 5 V). Sinon (au repos ou pendant un enregistrement) : THRU / monitoring, l'entrée × GAIN. Le passage de l'un à l'autre se fait par un fondu de 5 ms |

On peut enregistrer et lire en même temps (par exemple relire une prise pendant qu'on en enregistre une autre).

## Niveaux

Le fichier est écrit à un niveau normal pour un ordinateur, et non au niveau modulaire :
5 V crête donne −3 dBFS. Le vu-mètre est gradué de −48 à 0 dBFS. Il est vert, puis jaune
au-dessus de −12 dBFS et rouge au-dessus de −3 dBFS. Un repère de crête reste affiché 1,5 s.
Avec le limiteur, viser des crêtes autour de −6 à −3 dBFS. « LIM −x dB » indique la réduction
de gain en cours : quelques dB sur les crêtes, c'est normal ; beaucoup plus, il faut baisser GAIN.

## Fichiers

- **Nom** : `AAAA-MM-JJ_HH-MM-SS.wav`, à l'heure de début de l'enregistrement.
- **Dossier par défaut** : `<dossier utilisateur Rack>/NotTooOld/Recordings` (menu « Open recording folder »).
  Le menu permet de choisir un autre dossier. Ce choix est enregistré dans le patch.
- **Format écrit** : WAV PCM stéréo, 24 bits (par défaut) ou 16 bits avec dither, à la fréquence
  d'échantillonnage du moteur.
- **Formats lus** : WAV PCM 8, 16, 24 ou 32 bits, ou float 32/64 bits, mono ou stéréo, à n'importe
  quelle fréquence d'échantillonnage (rééchantillonnage linéaire). Au-delà de 2 canaux, seuls les 2 premiers sont lus.

## Durée maximale

Menu **Max recording length** : 10 min, 30 min, 1 h (par défaut), 2 h ou illimité.
L'enregistrement s'arrête seul à la durée choisie.

En 24 bits / 48 kHz, un enregistrement prend environ 1 Go par heure (16 bits : 0,66 Go/h).
Pour rester lisible par tous les logiciels, un fichier ne dépasse pas ~2 Go, soit environ
2 h en 24 bits / 48 kHz. En mode illimité, l'enregistrement continue dans un nouveau fichier :
`…_part2.wav`, `…_part3.wav`, etc. La seule limite est alors la place libre sur le disque.

## Fiabilité

- **Pas de coupure si le disque ralentit** : l'audio n'accède jamais directement au disque. Les
  échantillons passent par une mémoire tampon de ~10 s, vidée en tâche de fond. Si le disque est trop
  lent pendant plus de 10 s, des échantillons sont perdus et l'écran affiche « DISK TOO SLOW ».
- **Écriture refusée** : un bloc dont l'écriture échoue est réessayé (« DISK BUSY, RETRYING »), puis le
  fichier est rouvert après 1 s. L'enregistrement n'est abandonné (« WRITE ERROR », avec le code
  d'erreur) qu'après 10 s d'échecs continus.
- **Arrêt brutal** : l'en-tête du fichier est mis à jour toutes les 5 s. En cas de plantage ou de
  coupure, le fichier reste lisible et seules les dernières secondes sont perdues.
- **Fermer le patch ou supprimer le module** pendant un enregistrement ferme proprement le fichier.
  La mise en sourdine du patch, elle, suspend l'écriture : arrêter l'enregistrement avant de couper le son.
- **Changer la fréquence d'échantillonnage** pendant un enregistrement l'arrête : le fichier garde sa fréquence d'origine.
- **Lecture** : la lecture lit ~5 s à l'avance. Un disque trop lent provoque un trou dans le son et le message « DISK TOO SLOW ».

## Messages

| Message | Signification |
|---|---|
| SAVED | Fichier fermé et enregistré |
| NO CARD / FOLDER | Dossier impossible à créer (disque absent ou protégé en écriture) |
| DISK BUSY, RETRYING | Une écriture a échoué ; elle est réessayée, sans perte tant que cela dure moins de ~10 s |
| CANNOT CREATE FILE / WRITE ERROR | Échec d'écriture persistant (disque plein ou retiré) ; le code d'erreur est indiqué dans la notification |
| DISK TOO SLOW | Disque trop lent : échantillons perdus à l'enregistrement, ou trou dans le son à la lecture |
| NO FILE TO PLAY | Rien n'a encore été enregistré ou chargé |
| CANNOT OPEN FILE / WAV NOT SUPPORTED | Fichier introuvable, ou format non lu (MP3, FLAC, AIFF…) |
| NEW FILE (2 GB) | Passage au fichier suivant (`_partN`) |

---

## Annexe : 4ms MetaModule

La façade, les commandes et les niveaux sont les mêmes que dans VCV Rack. Les différences portent sur les fichiers, la carte SD et l'affichage.

### Fichiers

- **Nom** : `REC_001.wav`, `REC_002.wav`, etc. L'horloge du MetaModule n'étant pas réglée, la date est
  inutilisable : les fichiers apparaissent sur PC avec une date du 01/01/2000. Le numéro suit le
  plus grand `REC_nnn` présent dans le dossier ; après `REC_999` viennent `REC_1000`, etc.
- **Dossier par défaut** : la racine de la carte SD (`sdc:/`), ou de la clé USB (`usb:/`) s'il n'y a pas de
  carte. La notification « SAVED » indique le chemin complet du fichier.
- **Fréquence d'échantillonnage** : celle du moteur, 48 kHz en général.

### Carte SD

- La mémoire tampon de ~10 s absorbe les ralentissements de la carte SD.
- La carte est partagée avec le firmware : une écriture peut échouer ponctuellement. C'est le cas
  prévu par le message « DISK BUSY, RETRYING », sans conséquence tant qu'il dure moins de ~10 s.
- **Carte retirée ou appareil éteint en cours d'enregistrement** : le fichier reste lisible, seules
  les dernières secondes sont perdues (l'en-tête est mis à jour toutes les 5 s).
- « NO CARD / FOLDER » signifie qu'il n'y a ni carte ni clé USB, ou que la carte est protégée.
- Les messages s'affichent aussi en notification en haut de l'écran.

### L'écran en grand (Display)

Sur le MetaModule, l'écran du module est petit dans la vue du panneau. Pour enregistrer
confortablement, ouvrir l'écran du module dans le **Display** du MetaModule : il occupe alors
tout l'écran et se lit très bien de loin. On y suit en direct :

- l'état et la durée : `● REC 02:47` en rouge pendant l'enregistrement, `PLAY 00:12/03:05` en vert
  pendant la lecture, `SAVING...` pendant la fermeture du fichier, `READY` au repos ;
- le nom du fichier en cours d'enregistrement, ou du fichier que PLAY va lire ;
- le format (`24-bit 48.0k`) et, en jaune, la réduction de gain du limiteur (`LIM -1.8`) ;
- le vu-mètre L/R : vert jusqu'à −12 dBFS, jaune jusqu'à −3 dBFS, rouge au-delà ; le trait blanc est la
  crête des 1,5 dernières secondes ;
- les messages : `SAVED`, `DISK BUSY, RETRYING` (sans conséquence), `WRITE ERROR`, etc.

![Écran du Recorder pendant un enregistrement](img/Recorder_display_rec.png)

*Illustration : l'écran redessiné d'après le code du module, avec les tailles de texte du
MetaModule. Sur l'appareil, la police et le lissage diffèrent un peu.*

C'est la façon la plus pratique de régler GAIN avant une prise : viser des crêtes dans la zone jaune,
sans que `LIM` n'affiche plus de quelques dB.
