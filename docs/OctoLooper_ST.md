# OCTOLOOPER ST — Guide utilisateur

**Module : OctoLooper ST** · 32 HP · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule)) · 4 pistes stéréo + 4 pistes mono

<p align="center"><img src="img/OctoLooper_ST_panel.png" alt="Façade d’OctoLooper ST dans VCV Rack" width="576"></p>

**OctoLooper ST** est la version stéréo d'[OctoLooper](OctoLooper.md) : un looper audio et CV à 8 pistes pour **VCV Rack 2**, dans lequel **les pistes 1 à 4 peuvent enregistrer et relire des boucles stéréo**. Les pistes 5 à 8 sont mono, exactement comme sur OctoLooper.

Tout le reste est commun avec OctoLooper : **REC** et **CLEAR** par piste, vitesse variable (de `-2.00x` à `+2.00x`), superposition ou remplacement avec **DRY/WET**, premier enregistrement pilotable par trigger, sortie **EOC**, et glissement global **RESET SPEED**.

---

## Points forts

- **4 pistes stéréo + 4 pistes mono :** les pistes 1 à 4 ont des jacks **L** et **R** sur **IN** et sur **OUT**. Chacune passe automatiquement en stéréo quand les deux entrées sont branchées, et se comporte comme une piste mono sinon. Les pistes 5 à 8 ont un seul **IN** et un seul **OUT**.
- **Stéréo verrouillée en phase :** sur une piste stéréo, L et R partagent la même tête de lecture, la même vitesse, le même état et les mêmes fondus : les deux côtés d'une boucle ne peuvent jamais se décaler, même à vitesse variable ou en lecture arrière.
- **Boucles longues :** jusqu'à `120 s` par piste (voir [Longueur maximale des boucles et mémoire](#longueur-maximale-des-boucles-et-mémoire)).
- **Superposer ou remplacer avec DRY/WET :** pendant le **Punch-In**, la piste enregistre le mélange **DRY/WET** (ce qu'on entend sur **OUT**) : `0%` remplace, `100%` laisse la boucle intacte, et toute valeur intermédiaire superpose. Sur une boucle stéréo, L et R sont traités de la même façon.
- **Retour visuel RGB de l'enregistrement :** gris = vide (ou effacement en cours), rouge = premier enregistrement ou Punch-In, vert = lecture.
- **Vitesse variable (de `-2.00x` à `+2.00x`) :** lecture avant et arrière avec interpolation linéaire, et zones d'accroche sur `0.00x` et `1.00x`.
- **Retour global à la vitesse normale :** un seul bouton ramène la **SPEED** des 8 pistes à `1.00x`, de façon linéaire, en `0,1 s` à `60 s`. Toucher la **SPEED** d'une piste pendant le glissement vous en rend le contrôle.
- **Transitions sans clic :** de courts fondus (environ `2,7 ms` à 48 kHz) aux bornes de la boucle, au début du premier enregistrement et autour du Punch-In ; **CLEAR** éteint la boucle par un fondu de `20 ms`.
- **Sortie de trigger de fin de cycle (`EOC`) :** une impulsion de `10 V` et `1 ms` à chaque fois que la tête de lecture repasse par la borne de la boucle.

---

## Façade et commandes

OctoLooper ST occupe **32 HP** (`162,56 mm × 128,5 mm`). Un bandeau en haut porte le nom du module et les commandes globales de **RESET SPEED**. En dessous, une colonne d'étiquettes à gauche est suivie de 8 colonnes de pistes (de `1` à `8`). Dans les colonnes 1 à 4, les rangées **IN** et **OUT** ont deux jacks chacune, marqués **L** (gauche) et **R** (droite).

### Commandes globales (bandeau du haut)

| Étiquette | Type | Description |
| :--- | :--- | :--- |
| **RESET TIME** | Bouton (`0,1 s` à `60 s`, `2 s` par défaut) | Durée du glissement vers `1.00x` lancé par **RESET SPEED**. L'échelle est exponentielle : les durées courtes se règlent facilement avec précision. La valeur est lue au moment où l'on appuie sur **RESET SPEED**. |
| **RESET SPEED** | Bouton lumineux | Ramène la **SPEED** des 8 pistes à `1.00x`, de façon linéaire, depuis la position actuelle de chaque piste, en un temps égal à **RESET TIME**. Le voyant reste allumé tant qu'au moins une piste est encore en train de glisser. |

### Commandes et jacks de chaque piste (de haut en bas)

| Étiquette | Type | Description |
| :--- | :--- | :--- |
| **REC** | Bouton lumineux (`RGB`) | Démarre ou arrête le premier enregistrement. Une fois la boucle créée, active ou désactive le **Punch-In**. |
| **CLEAR** | Bouton momentané | Efface la boucle (fondu de sortie de `20 ms`), remet la piste à l'état vide et ramène **SPEED** à `1.00x`. Sur les pistes 1 à 4, libère aussi le choix mono/stéréo (voir plus bas). |
| **SPEED** | Bouton (`-2.00x` à `+2.00x`) | Vitesse et sens de lecture. `0.00x` à midi, `1.00x` juste avant 3 h, avec une petite zone d'accroche sur chacun. Dans VCV Rack, un clic droit permet de saisir une valeur exacte. |
| **DRY/WET** | Bouton (`0%` à `100%`) | Mélange l'entrée directe (`0%`) et la boucle (`100%`). Détermine aussi ce que le **Punch-In** enregistre. |
| **IN** | Entrée : pistes 1 à 4, **L** et **R** / pistes 5 à 8, un seul jack | Audio ou CV. Sur les pistes 1 à 4, brancher **L** seul (ou **R** seul) pour du mono, les deux pour de la stéréo. |
| **RECORD** | Entrée trigger | Démarre ou arrête le **premier** enregistrement tant que la piste est vide. Ignorée une fois la boucle créée. |
| **OUT** | Sortie : pistes 1 à 4, **L** et **R** / pistes 5 à 8, un seul jack | Le mélange `DRY/WET`, limité à `±10 V`. Sur une boucle mono, **L** et **R** portent le même signal. |
| **EOC** | Sortie trigger | Impulsion de `10 V` et `1 ms` à chaque fois que la tête de lecture passe le début ou la fin de la boucle. |

---

## Mono ou stéréo (pistes 1 à 4)

Le mode d'une piste est fixé **au démarrage de son premier enregistrement**, puis conservé tant que la boucle existe :

| Entrées branchées au démarrage de l'enregistrement | Boucle enregistrée en | Ce qui sort |
| :--- | :--- | :--- |
| **L** et **R** | **Stéréo** | **OUT L** joue le côté gauche, **OUT R** le côté droit. |
| **L** seule | Mono (depuis L) | Le même signal mono sur **OUT L** et **OUT R**. |
| **R** seule | Mono (depuis R) | Le même signal mono sur **OUT L** et **OUT R**. |
| aucune | Mono (silence) | Du silence sur les deux sorties. |

Ce qui se passe si l'on change les branchements ensuite :

- **Tant que la piste est vide**, elle suit les entrées en direct : avec les deux entrées branchées, le signal direct passe en stéréo ; sinon, il passe en mono.
- **Boucle mono, puis on branche la seconde entrée :** la boucle reste mono jusqu'à ce qu'on fasse **CLEAR** et qu'on réenregistre. Une piste mono prend toujours son entrée sur **L** quand **L** est branchée, et sur **R** seulement quand **L** ne l'est pas : si l'on a enregistré depuis **R** et qu'on branche ensuite **L**, le signal direct et le **Punch-In** utilisent désormais **L**, et **R** est ignorée.
- **Boucle stéréo, puis on débranche une entrée :** la boucle continue d'être lue en stéréo. Le côté débranché reçoit simplement `0 V`, ce qui ne compte que pour la part directe de **DRY/WET** et pour ce que le **Punch-In** enregistre de ce côté.

> **Astuce :** pour enregistrer en stéréo, brancher **les deux** entrées **avant** d'appuyer sur **REC** (ou d'envoyer le premier trigger **RECORD**). Pour faire passer une piste du mono à la stéréo ou l'inverse, faire d'abord **CLEAR**.

Les pistes 5 à 8 sont toujours mono et fonctionnent exactement comme celles d'OctoLooper.

---

## Longueur maximale des boucles et mémoire

La longueur maximale est de **`120 s` par piste**. Une piste capable de stéréo (1 à 4) réserve deux tampons, un par côté, qu'on l'utilise en stéréo ou non : OctoLooper ST utilise donc **12 tampons** (8 + 4) au lieu de 8, soit environ `138 Mo` de RAM par instance à 48 kHz.

- Les boucles sont stockées en échantillons de 16 bits (résolution d'environ `0,3 mV`), ce qui suffit largement pour l'audio et pour un CV 1 V/oct. Les signaux au-delà de `±10 V` sont écrêtés.
- Chaque instance a ses propres tampons. Si vous n'avez besoin que de pistes mono, **OctoLooper** consomme environ un tiers de mémoire en moins.
- Si le système ne peut pas fournir toute la mémoire demandée, la piste reçoit automatiquement une longueur maximale plus courte (la moitié, le quart…) au lieu d'échouer. Une piste stéréo garde toujours ses deux côtés à la même longueur. Une piste à laquelle aucune mémoire ne peut être allouée reste inactive.
- Quand la longueur maximale est atteinte pendant le premier enregistrement, la boucle se ferme d'elle-même et la lecture démarre.
- Les boucles **ne sont pas sauvegardées** avec le patch. Elles sont perdues à la fermeture ou au rechargement du patch, ainsi qu'au changement de fréquence d'échantillonnage.

---

## Utilisation

### 1. Enregistrer une boucle stéréo
1. Brancher les sorties gauche et droite de la source sur **IN L** et **IN R** de la piste 1, 2, 3 ou 4.
2. Brancher **OUT L** et **OUT R** sur la table de mixage ou l'interface audio.
3. Appuyer sur **REC** (**la LED passe au rouge**), jouer, puis appuyer de nouveau sur **REC** pour fermer la boucle (**la LED passe au vert**).

> **Remarque :** pendant le premier enregistrement, il n'y a pas encore de boucle à relire : **OUT** ne transmet que le signal direct. Avec `DRY/WET = 100%`, on n'entend donc rien pendant l'enregistrement. Baisser **DRY/WET** pour écouter l'entrée.

### 2. Enregistrement piloté par trigger (entrée `RECORD`)
1. Vérifier que la piste est **vide** (après le chargement du patch ou après **CLEAR**).
2. Envoyer un premier trigger sur **RECORD** pour démarrer l'enregistrement, et un second pour l'arrêter et lancer la lecture.
3. Une fois la boucle créée, les triggers sont ignorés : la boucle ne peut pas être interrompue par accident. Le **Punch-In** se fait avec **REC**.

Le bouton **REC** et l'entrée **RECORD** peuvent être combinés librement pour le premier enregistrement.

### 3. Punch-In : remplacer ou superposer (`REC` + `DRY/WET`)
1. Pendant la lecture d'une boucle (**vert**), appuyer sur **REC** pour passer en **Punch-In** (**rouge**).
2. La piste écrit le mélange **DRY/WET** dans la boucle, à la position de la tête de lecture :

   | DRY/WET | Résultat du Punch-In |
   | :--- | :--- |
   | `0%` | **Remplacement :** l'entrée écrase la boucle. |
   | entre les deux | **Superposition :** l'entrée et la boucle existante sont fondues. |
   | `100%` | **Aucun changement :** la boucle est réécrite telle quelle. |

3. Appuyer de nouveau sur **REC** pour quitter le **Punch-In**.

Sur une boucle stéréo, **IN L** est écrite dans le côté gauche et **IN R** dans le côté droit. Sur une boucle mono, une seule entrée est utilisée : **L** si elle est branchée, sinon **R** (voir [Mono ou stéréo](#mono-ou-stéréo-pistes-1-à-4)).

Le mélange est un fondu enchaîné, pas une somme : le niveau ne monte pas d'un passage à l'autre. À une vitesse autre que `1.00x`, une même position peut être écrite plusieurs fois de suite, et la boucle se rapproche plus vite de l'entrée.

### 4. Vitesse variable, lecture arrière et gel (`SPEED`)
- **`1.00x` :** vitesse normale (avec une zone d'accroche autour).
- **Vers `0.00x` :** plus lent, puis arrêt à midi (zone d'accroche). **OUT** garde l'échantillon situé sous la tête de lecture et aucune impulsion **EOC** n'est envoyée.
- **Sous `0.00x` :** lecture arrière, jusqu'à `-2.00x`.
- **Au-dessus de `1.00x` :** plus rapide, jusqu'à `+2.00x`.

Les deux côtés d'une boucle stéréo bougent toujours ensemble.

### 5. Revenir à la vitesse normale (`RESET SPEED`)
1. Régler **RESET TIME** sur la durée du glissement (`0,1 s` pour un retour quasi instantané, jusqu'à `60 s` pour une lente dérive).
2. Appuyer sur **RESET SPEED**. Chaque piste dont la **SPEED** n'est pas déjà à `1.00x` glisse linéairement vers `1.00x`, et toutes les pistes arrivent en même temps, quelle que soit leur valeur de départ. Les boutons bougent à l'écran, et le voyant du bouton reste allumé jusqu'à l'arrivée de la dernière piste.
3. Toucher la **SPEED** d'une piste pendant le glissement (ou double-cliquer dessus, saisir une valeur, ou appuyer sur le **CLEAR** de cette piste) arrête le glissement sur **cette piste seulement**. Les autres pistes continuent de glisser.
4. Appuyer de nouveau sur **RESET SPEED** pendant un glissement le relance depuis les positions actuelles, avec la valeur actuelle de **RESET TIME**.

> **Remarque :** pendant le glissement, les zones d'accroche de **SPEED** sont désactivées pour que le changement de vitesse soit parfaitement régulier : une piste qui part en lecture arrière passe par `0.00x` sans marquer de pause, et arrive à `1.00x` sans saut final.

### 6. Effacer une piste (`CLEAR`)
- **CLEAR** éteint la boucle par un fondu de `20 ms` (le signal direct continue de passer), puis la LED **REC** repasse au **gris** et **SPEED** revient à `1.00x`.
- Sur une piste vide ou pendant le premier enregistrement, la piste est remise à zéro immédiatement.
- **CLEAR** est prioritaire sur l'enregistrement et le Punch-In. **REC** est ignoré pendant le fondu de sortie.
- Sur les pistes 1 à 4, le prochain enregistrement choisit de nouveau entre mono et stéréo d'après les entrées branchées à ce moment-là.

---

## Conseils

- **Retours d'effets stéréo :** enregistrer la sortie stéréo d'une reverb ou d'un delay sur les pistes 1 à 4 pour en garder la largeur, puis jouer avec **SPEED** pour obtenir des nappes transposées vers le bas ou inversées.
- **Sources mono sur pistes stéréo :** une source mono branchée sur **IN L** donne une boucle mono sur **OUT L** et **OUT R**. On peut alimenter directement une table de mixage stéréo, sans multiple.
- **Boucler du CV :** les boucles sont stockées sans filtrage : CV, LFO et séquences en escalier se bouclent comme de l'audio. La borne de la boucle comporte un court fondu (environ `2,7 ms`) vers `0 V`, inaudible en audio mais qui crée un bref creux sur un CV. Les boucles qui se terminent près de `0 V` fonctionnent le mieux. Sur les pistes 1 à 4, deux CV liés branchés sur **L** et **R** (par exemple une hauteur et un gate) sont bouclés ensemble et restent parfaitement synchronisés.
- **Enchaîner les pistes :** utiliser **EOC** pour piloter d'autres modules, ou l'entrée **RECORD** d'une autre piste (vide), pour des montages polyrythmiques.
- **Performance et mémoire :** tous les tampons sont alloués à l'avance : la charge CPU reste stable pendant le jeu. Les pistes mono (et les pistes stéréo en mode mono) ne coûtent pas plus de CPU que sur OctoLooper. Garder en tête les chiffres de RAM ci-dessus si vous utilisez plusieurs instances.

---

## Annexe : 4ms MetaModule

OctoLooper ST est conçu pour tourner de façon stable en temps réel sur le MetaModule. La façade et les commandes sont les mêmes que dans VCV Rack ; seule la longueur maximale des boucles change :

| Version | Longueur max. par piste | RAM pour un OctoLooper ST (48 kHz) |
| :--- | :--- | :--- |
| 4ms MetaModule | `60 s` | environ `69 Mo` |
| VCV Rack | `120 s` | environ `138 Mo` |

- Le MetaModule dispose de 512 Mo de RAM, partagés avec son firmware, les autres plugins et le patch, et chaque instance a ses propres tampons. Si vous n'avez besoin que de pistes mono, **OctoLooper** consomme environ un tiers de mémoire en moins.
- Tous les tampons sont alloués à l'avance : la charge CPU reste stable pendant le jeu.
