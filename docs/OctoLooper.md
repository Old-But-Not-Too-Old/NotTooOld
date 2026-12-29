# OCTOLOOPER — Guide utilisateur

**Module : OctoLooper** · 32 HP · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule)) · mono

<p align="center"><img src="img/OctoLooper_panel.png" alt="Façade d’OctoLooper dans VCV Rack" width="576"></p>

**OctoLooper** est un looper audio et CV à 8 pistes pour **VCV Rack 2**. Chacune des 8 pistes fonctionne de façon indépendante, avec un tampon de boucle alloué à l'avance (**jusqu'à 120 secondes par piste** ; voir [Longueur maximale des boucles](#longueur-maximale-des-boucles)), une vitesse de lecture variable (de `-2.00x` à `+2.00x`), un mélange dry/wet linéaire, un premier enregistrement pilotable par trigger et une sortie de trigger de fin de cycle (EOC).

---

## Points forts

- **8 pistes indépendantes :** on enregistre, on boucle, on superpose ou on remplace, et on module de l'audio ou des tensions de contrôle (CV) sur 8 pistes séparées.
- **Boucles longues :** jusqu'à `120 s` par piste. Les tampons sont alloués au chargement du module ou au changement de fréquence d'échantillonnage, jamais dans la boucle audio : le CPU et la latence restent prévisibles.
- **Superposer ou remplacer avec DRY/WET :** pendant le **Punch-In**, la piste enregistre le signal qui sort de l'étage **DRY/WET** (celui qu'on entend sur **OUT**). À `0%`, l'entrée remplace la boucle ; à `100%`, la boucle reste intacte ; entre les deux, l'entrée se mélange à la boucle existante.
- **Retour visuel RGB de l'enregistrement :** le bouton lumineux `REC` de chaque piste montre son état d'un coup d'œil :
  - **Gris pâle :** tampon vide (pas de boucle active), ou fondu de sortie de `CLEAR` en cours.
  - **Rouge vif :** premier enregistrement (`FIRST RECORD`) ou `PUNCH IN` actif.
  - **Vert vif :** lecture normale de la boucle (`PLAYING`).
- **Enregistrement par trigger (`RECORD`) :** quand la piste est vide, un trigger externe démarre et arrête le premier enregistrement.
- **Vitesse variable (de `-2.00x` à `+2.00x`) :** lecture avant et arrière avec interpolation linéaire, et zones d'accroche autour de `0.00x` (arrêt) et de `1.00x` (vitesse normale). Valeur par défaut : `1.00x`.
- **Transitions sans clic :** de courts fondus (environ `2,7 ms` à 48 kHz) aux bornes de la boucle, au début du premier enregistrement, et à l'entrée et à la sortie du **Punch-In** évitent les clics. **CLEAR** éteint la boucle par un fondu de `20 ms`.
- **Retour global à la vitesse normale :** un seul bouton ramène la **SPEED** de toutes les pistes à `1.00x` depuis leur position, par un glissement linéaire dont la durée se règle de `0,1 s` à `60 s`. Toucher le bouton **SPEED** d'une piste pendant le glissement vous en rend le contrôle.
- **Sortie de trigger de fin de cycle (`EOC`) :** une impulsion de `10 V` et `1 ms` à chaque fois que la tête de lecture repasse par la borne de la boucle, en lecture avant comme en lecture arrière.

---

## Façade et commandes

OctoLooper occupe **32 HP** (`162,56 mm × 128,5 mm`). Un bandeau en haut porte le nom du module et les commandes globales de **SPEED RESET**. En dessous, une colonne d'étiquettes à gauche est suivie de 8 colonnes de pistes verticales identiques (de `1` à `8`).

### Commandes globales (bandeau du haut)

| Étiquette | Type | Description |
| :--- | :--- | :--- |
| **RESET TIME** | Bouton (`0,1 s` à `60 s`, `2 s` par défaut) | Durée du glissement vers `1.00x` lancé par **RESET SPEED**. L'échelle est exponentielle : les durées courtes se règlent facilement avec précision. La valeur est lue au moment où l'on appuie sur **RESET SPEED**. |
| **RESET SPEED** | Bouton lumineux | Ramène la **SPEED** des 8 pistes à `1.00x`, de façon linéaire, depuis la position actuelle de chaque piste, en un temps égal à **RESET TIME**. Le voyant reste allumé tant qu'au moins une piste est encore en train de glisser. |

### Commandes et jacks de chaque piste (de haut en bas)

| Étiquette | Type | Description |
| :--- | :--- | :--- |
| **REC** | Bouton lumineux (`RGB`) | Démarre ou arrête le premier enregistrement. Une fois la boucle créée, active ou désactive le **Punch-In**. La couleur reflète l'état de la piste (gris = vide, rouge = enregistrement ou punch-in, vert = lecture). |
| **CLEAR** | Bouton momentané | Efface la boucle (le signal wet s'éteint par un fondu de `20 ms`), remet la piste à l'état vide et ramène **SPEED** à `1.00x`. Prioritaire sur l'enregistrement et le punch-in. |
| **SPEED** | Bouton (`-2.00x` à `+2.00x`) | Règle la vitesse et le sens de lecture. `1.00x` se trouve juste avant 3 h, `0.00x` à midi, `-2.00x` tout à gauche (7 h) et `+2.00x` tout à droite (5 h). De petites zones d'accroche maintiennent le bouton exactement sur `0.00x` et sur `1.00x`. Dans VCV Rack, un clic droit sur le bouton permet de saisir une valeur exacte. |
| **DRY/WET** | Bouton (`0%` à `100%`) | Mélange l'entrée directe (`0%`) et la lecture de la boucle (`100%`). Détermine aussi ce que le **Punch-In** enregistre (voir plus bas). |
| **IN** | Entrée audio / CV | Entrée principale. Accepte de l'audio ou du CV (hauteur, modulation, enveloppes). |
| **RECORD** | Entrée trigger | Démarre ou arrête le **premier** enregistrement tant que la piste est vide ou en cours de premier enregistrement. Ignorée une fois la boucle créée. |
| **OUT** | Sortie audio / CV | Le mélange `DRY/WET`, limité à `±10 V`. |
| **EOC** | Sortie trigger | Impulsion de `10 V` et `1 ms` à chaque fois que la tête de lecture passe le début ou la fin de la boucle. |

---

## Longueur maximale des boucles

La longueur maximale est de **`120 s` par piste**, soit environ `92 Mo` de RAM pour les 8 pistes à 48 kHz.

- Les boucles sont stockées en échantillons de 16 bits, ce qui suffit largement pour l'audio et pour un CV 1 V/oct (résolution d'environ `0,3 mV`). Les signaux au-delà de `±10 V` sont écrêtés.
- Chaque instance d'OctoLooper dans un patch a ses propres tampons : plusieurs instances multiplient ce chiffre.
- Si le système ne peut pas fournir toute la mémoire demandée, la piste reçoit automatiquement une longueur maximale plus courte (la moitié, le quart…) au lieu d'échouer. Si aucune mémoire ne peut lui être allouée, elle reste inactive.
- Quand la longueur maximale est atteinte pendant le premier enregistrement, la boucle se ferme d'elle-même et la lecture démarre.
- Les boucles **ne sont pas sauvegardées** avec le patch. Elles sont perdues à la fermeture ou au rechargement du patch, ainsi qu'au changement de fréquence d'échantillonnage.

---

## Utilisation

### 1. Enregistrement manuel et lecture de la boucle
1. Brancher une source audio ou CV sur **IN**.
2. Appuyer une fois sur **REC** pour démarrer le premier enregistrement (**la LED passe au rouge**). La longueur de la boucle est la durée enregistrée, dans la limite de la longueur maximale de la version utilisée.
3. Appuyer une seconde fois sur **REC** pour fermer la boucle et lancer la lecture (**la LED passe au vert**).

> **Remarque :** pendant le premier enregistrement, il n'y a pas encore de boucle à relire : **OUT** ne transmet que le signal direct. Avec `DRY/WET = 100%`, on n'entend donc rien pendant l'enregistrement. Baisser **DRY/WET** sous `100%` pour écouter l'entrée pendant qu'on enregistre.

### 2. Enregistrement piloté par trigger (`RECORD`)
1. Vérifier que la piste est **vide** (après le chargement du patch ou après **CLEAR**).
2. Envoyer un **premier trigger** sur **RECORD** pour démarrer l'enregistrement (**la LED passe au rouge**).
3. Envoyer un **second trigger** sur **RECORD** pour arrêter l'enregistrement, fixer la longueur de la boucle et lancer la lecture (**la LED passe au vert**).
4. Une fois la boucle créée (`PLAYING` ou `PUNCH IN`), les triggers sur **RECORD** sont ignorés : la boucle ne peut pas être interrompue par accident. Le **Punch-In** se fait avec le bouton **REC**.

Le bouton **REC** et l'entrée **RECORD** peuvent être combinés librement pour le premier enregistrement (par exemple, démarrer avec le bouton et arrêter avec un trigger).

### 3. Punch-In : remplacer ou superposer (`REC` + `DRY/WET`)
1. Pendant la lecture d'une boucle (**LED verte**), appuyer sur **REC** pour passer en **Punch-In** (**la LED passe au rouge**).
2. Tant que le **Punch-In** est actif, la piste écrit en continu dans la boucle, à la position de la tête de lecture. Ce qui est écrit est le signal de **OUT**, c'est-à-dire le mélange **DRY/WET** de l'entrée et de la boucle existante : c'est donc **DRY/WET** qui décide du résultat :

   | DRY/WET | Résultat du Punch-In |
   | :--- | :--- |
   | `0%` | **Remplacement :** l'entrée écrase la boucle. |
   | entre les deux | **Superposition :** l'entrée et la boucle existante sont fondues (à `50%`, par exemple, moitié entrée et moitié boucle existante). |
   | `100%` | **Aucun changement :** la boucle est réécrite telle quelle. |

3. Appuyer de nouveau sur **REC** pour quitter le **Punch-In** (**la LED repasse au vert**). De courts fondus à l'entrée et à la sortie évitent les clics.

À savoir :

- Le mélange est un **fondu enchaîné, pas une somme** : les niveaux de l'entrée et de la boucle diminuent à mesure qu'on tourne le bouton, si bien que le niveau de la boucle ne monte pas d'un passage à l'autre.
- On peut tourner **DRY/WET** pendant le punch-in. Chaque passage écrit selon la position du bouton à ce moment-là.
- Le Punch-In fonctionne à toutes les vitesses. Mais quand **SPEED** n'est pas à `1.00x` (ou à l'arrêt), une même position de la boucle peut être écrite plusieurs fois de suite : le mélange s'applique alors à répétition, et la boucle se rapproche plus vite de l'entrée.

### 4. Vitesse variable, lecture arrière et gel (`SPEED`)
- **Par défaut (`1.00x`) :** vitesse normale, vers l'avant. Une petite zone d'accroche autour de `1.00x` permet d'y revenir facilement.
- **Ralentir et arrêter (`1.00x` → `0.00x`) :** en tournant vers la gauche, la vitesse diminue jusqu'à midi, où une zone d'accroche maintient exactement `0.00x`. La tête de lecture s'arrête et **OUT** garde l'échantillon situé à cette position (en audio, c'est un niveau constant, donc du silence). Aucune impulsion **EOC** n'est émise à l'arrêt.
- **Lecture arrière (`0.00x` → `-2.00x`) :** en continuant vers la gauche après midi, la boucle est lue à l'envers, jusqu'à `-2.00x` en fin de course.
- **Avance rapide (`1.00x` → `+2.00x`) :** en tournant vers la droite à partir de `1.00x`, la lecture avant accélère, jusqu'à `+2.00x` en fin de course.

### 5. Revenir à la vitesse normale (`RESET SPEED`)
1. Régler **RESET TIME** sur la durée de glissement voulue (`0,1 s` pour un retour quasi instantané, jusqu'à `60 s` pour une lente dérive).
2. Appuyer sur **RESET SPEED**. Chaque piste dont la **SPEED** n'est pas déjà à `1.00x` glisse linéairement vers `1.00x` exactement en ce temps, quelle que soit sa valeur de départ. Une piste à `-2.00x` parcourt plus de chemin qu'une piste à `1.50x`, mais les deux arrivent en même temps. Les boutons bougent à l'écran pendant le glissement, et le voyant du bouton reste allumé jusqu'à l'arrivée de la dernière piste.
3. Toucher le bouton **SPEED** d'une piste pendant le glissement (ou double-cliquer dessus, saisir une valeur, ou appuyer sur le **CLEAR** de cette piste) arrête le glissement sur **cette piste seulement**. Le réglage manuel l'emporte et les autres pistes continuent de glisser.
4. Appuyer de nouveau sur **RESET SPEED** pendant un glissement le relance depuis les positions actuelles, avec la valeur actuelle de **RESET TIME**.

> **Remarque :** pendant le glissement, les zones d'accroche de **SPEED** sont désactivées pour que le changement de vitesse soit parfaitement régulier : une piste qui part en lecture arrière passe par `0.00x` sans marquer de pause, et arrive à `1.00x` sans saut final.

### 6. Effacer une piste (`CLEAR`)
- Appuyer sur **CLEAR** pour effacer la boucle : elle s'éteint par un fondu de `20 ms` (le signal direct continue de passer), puis la LED **REC** repasse au **gris** et **SPEED** revient à `1.00x`.
- Pendant le premier enregistrement, ou sur une piste vide, **CLEAR** remet la piste à zéro immédiatement.
- **CLEAR** est prioritaire sur l'enregistrement et le punch-in. **REC** est ignoré tant que le fondu de sortie est en cours.

---

## Conseils

- **Boucler du CV :** les signaux sont stockés sans filtrage : on peut enregistrer des CV de modulation, des LFO ou des séquences en escalier et en changer la vitesse comme de l'audio. Attention : la borne de la boucle comporte un court fondu (environ `2,7 ms`) vers `0 V` pour éviter les clics. Inaudible en audio, il crée sur un CV un bref creux vers `0 V` une fois par cycle. Pour du CV, le mieux est une boucle qui se termine sur une limite nette de la modulation (ou un signal déjà proche de `0 V` à la borne).
- **Empiler des couches :** régler **DRY/WET** entre `20%` et `70%` pendant le punch-in pour superposer des couches sans effacer ce que contient déjà la boucle. Passer à `0%` pour remplacer un passage.
- **Premier enregistrement calé sur l'horloge :** brancher une horloge ou le gate d'un séquenceur sur le **RECORD** d'une piste vide pour démarrer et arrêter le premier enregistrement en rythme avec le patch. Comme **RECORD** n'agit que sur le premier enregistrement, il ne touchera plus la boucle ensuite.
- **Enchaîner les pistes :** envoyer la sortie **EOC** d'une piste vers d'autres modules (séquenceurs, enveloppes, autres entrées **RECORD**) pour créer des motifs polyrythmiques à partir de boucles de longueurs différentes. Une impulsion **EOC** envoyée sur le **RECORD** d'une autre piste n'a d'effet que si cette piste est vide ou en cours de premier enregistrement.
- **Performance et mémoire :** tous les tampons sont alloués à l'avance, au chargement du module ou au changement de fréquence d'échantillonnage : la charge CPU reste stable pendant le jeu et ne dépend pas de la longueur des boucles. Avec plusieurs instances d'OctoLooper, surveiller la RAM totale (voir [Longueur maximale des boucles](#longueur-maximale-des-boucles)).

---

## Annexe : 4ms MetaModule

OctoLooper est conçu pour tourner de façon stable en temps réel sur le MetaModule (ARM Cortex-A7). La façade et les commandes sont les mêmes que dans VCV Rack ; seule la longueur maximale des boucles change :

| Version | Longueur max. par piste | RAM pour 8 pistes (48 kHz) |
| :--- | :--- | :--- |
| 4ms MetaModule | `60 s` | environ `46 Mo` |
| VCV Rack | `120 s` | environ `92 Mo` |

- Le MetaModule dispose de 512 Mo de RAM, partagés avec son firmware, les autres plugins et le patch. Chaque instance d'OctoLooper a ses propres tampons : avec plusieurs instances, surveiller la RAM totale.
- Tous les tampons sont alloués à l'avance : la charge CPU reste stable pendant le jeu et ne dépend pas de la longueur des boucles.
