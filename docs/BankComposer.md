# BANK COMPOSER — Guide utilisateur

**Outil : Bank Composer** · application Windows · banques DX7 pour le moteur FM 6-op de **Twine**

Bank Composer constitue une **banque DX7 de 32 sons** (fichier `.syx`) à partir de sons pris dans d'autres banques. On ouvre des banques existantes à gauche, on les écoute, puis on fait glisser les sons retenus dans la banque de droite, que l'on enregistre.

L'outil ne modifie pas les sons : il les copie, les range et peut les renommer.

L'écoute passe par **le moteur FM de Twine lui-même** : le son entendu est celui que Twine jouera, avec TIMBRE et MORPH au milieu (réglages par défaut).

---

## 1. Démarrage rapide

1. Double-cliquez sur `twine/tools/bank_composer/BankComposer.bat`.
2. Cliquez sur **Dossier source...** et choisissez un dossier de banques `.syx` (par exemple `twine/tools/syx`).
3. Choisissez une banque dans la liste en haut à gauche : ses 32 sons s'affichent en dessous.
4. Cliquez sur un son : vous l'entendez.
5. Faites glisser les sons qui vous plaisent vers les emplacements de la banque de droite.
6. **Enregistrer** (Ctrl+S) : donnez un nom au fichier `.syx`.

---

## 2. La fenêtre

![Fenêtre de Bank Composer : banques et sons source à gauche, bouton Copier au milieu, banque en cours à droite](img/BankComposer_window.png)

- **Barre du haut** : choix du dossier source et réglages d'écoute.
- **Partie gauche (source)** : les banques du dossier, puis les sons de la banque choisie.
- **Partie droite (banque en cours)** : les 32 emplacements de la banque que vous constituez. Un `*` après le nom signale des modifications non enregistrées. Les emplacements vides (INIT VOICE) sont en gris.
- **Barre d'état** (en bas) : ce qui vient de se passer.

---

## 3. Charger les banques source

**Dossier source...** lit tous les fichiers `.syx` du dossier, **sous-dossiers compris**. Les banques apparaissent avec leur chemin relatif (`Yamaha/ROM1A.syx`).

- Un fichier qui contient **plusieurs banques** apparaît en plusieurs lignes : `GROS.syx (1/3)`, `GROS.syx (2/3)`...
- Les fichiers qui ne sont pas des banques DX7 de 32 voix (dumps d'une seule voix, autres synthés...) sont **ignorés**. La barre d'état indique combien.
- Formats acceptés : dump SysEx DX7 « 32 voix » (4104 octets par banque) ou données brutes (4096 octets par banque).

On peut aussi donner le dossier au lancement, en ligne de commande :
`C:/msys64/mingw64/bin/python3 bank_composer.py C:/MesBanques`

### Chercher un son

Le champ **Chercher**, au-dessus de la liste des sons, cherche dans **toutes les banques du dossier**. Il ignore les majuscules et les espaces multiples : `bass 8` trouve `BASS    8`. La colonne *Banque* indique d'où vient chaque son. Cliquer sur une banque de la liste efface la recherche.

---

## 4. Écouter

- **Un clic** sur un son, à gauche comme à droite, le joue aussitôt.
- Les **flèches ↑ ↓** passent au son suivant et le jouent : pratique pour parcourir une banque.
- **Espace** rejoue le son sélectionné.
- **Stop** coupe le son en cours.

Réglages d'écoute (barre du haut) :

| Réglage | Effet | Défaut |
|---|---|---|
| **Note** | Hauteur jouée, de C1 à C7 (numéro MIDI entre parenthèses) | C4 (60) |
| **Vélocité** | Force de frappe, de 1 à 127 : beaucoup de sons DX7 deviennent plus brillants avec la vélocité | 100 |
| **Durée (s)** | Temps pendant lequel la note est tenue avant d'être relâchée (le relâchement s'entend ensuite) | 1,2 s |

Pour juger une basse, descendez la note (C2 ou C3) ; pour une nappe, allongez la durée.

---

## 5. Constituer la banque

### Partir d'une banque

- **Nouvelle** (Ctrl+N) : banque vierge, 32 emplacements INIT VOICE.
- **Ouvrir...** (Ctrl+O) : reprend une banque existante pour la modifier. Si le fichier contient plusieurs banques, l'outil demande laquelle. Dans ce cas, **Enregistrer** demandera un nouveau nom, pour ne pas écraser le fichier d'origine avec une seule banque.

### Copier des sons de gauche à droite

| Geste | Résultat |
|---|---|
| **Glisser** un son de gauche sur un emplacement de droite | Le son est copié **à cet emplacement** (il remplace ce qui s'y trouvait) |
| **Double-clic** (ou **Entrée**) sur un son de gauche | Le son va dans le **premier emplacement libre** (INIT VOICE) |
| Bouton **Copier →** | Comme le double-clic. Si un emplacement est sélectionné à droite, le son y va, et l'emplacement suivant est sélectionné pour enchaîner les copies |

- On peut sélectionner **plusieurs sons** à gauche (Ctrl+clic, Maj+clic) puis cliquer sur **Copier →** : ils sont placés à la suite.
- Le glisser-déposer déplace la sélection en cours : pour glisser plusieurs sons à la fois, préférez **Copier →**.
- Si la banque est pleine (aucun INIT VOICE), sélectionnez à droite l'emplacement à remplacer avant de copier.

### Ranger, vider, renommer

| Geste | Résultat |
|---|---|
| **Glisser** un son à l'intérieur de la banque de droite | Le **déplace** : les autres sons se décalent |
| **↑ Monter** / **↓ Descendre** | Déplace d'un cran le ou les sons sélectionnés |
| **Vider** ou **Suppr** | Remet l'emplacement à INIT VOICE |
| **Renommer**, **F2** ou **double-clic** à droite | Change le nom du son (10 caractères ASCII au maximum) |

La colonne *Provenance* rappelle d'où vient chaque son (`DX01.syx #5`). Elle n'est pas enregistrée dans le fichier.

> **Astuce** : renommez les sons qui portent le même nom ou un nom illisible (`UUUUUUUUUU`). Twine affiche ces noms.

---

## 6. Enregistrer

- **Enregistrer** (Ctrl+S) : écrit le fichier ouvert ; pour une nouvelle banque, demande un nom.
- **Enregistrer sous...** : écrit sous un autre nom.

Le fichier produit est un **dump DX7 standard** (4104 octets). Twine, Dexed ou un vrai DX7 peuvent le lire.

Les emplacements restés vides sont enregistrés tels quels (INIT VOICE) : sur Twine, ils donnent un son sinusoïdal simple.

En fermant la fenêtre, ou avec **Nouvelle** / **Ouvrir...**, l'outil propose d'enregistrer les modifications en cours.

---

## 7. Mettre la banque dans Twine

Les banques sont **compilées dans le module** : il faut régénérer puis recompiler.

1. Copiez le `.syx` dans `twine/tools/syx/`.
2. Twine contient **12 banques au maximum**, triées par nom. Pour en ajouter une, retirez-en une autre, ou préfixez le nom par un numéro pour **réserver un emplacement** : `05_MABANQUE.syx` occupe l'emplacement 5.
3. Régénérez :
   ```
   C:/msys64/mingw64/bin/python3 twine/tools/regenerate.py
   ```
   Le script signale les fichiers ignorés et les erreurs de checksum.
4. Recompilez le plugin pour VCV Rack et pour MetaModule (commandes dans `CLAUDE.md`).

Le nom du fichier (sans le préfixe ni `.syx`) devient le nom de la banque affiché par Twine.

---

## 8. Raccourcis clavier

| Touche | Action |
|---|---|
| Clic / ↑ ↓ | Écouter |
| Espace | Réécouter |
| Double-clic / Entrée (à gauche) | Copier dans le premier emplacement libre |
| Suppr (à droite) | Vider l'emplacement |
| F2 / double-clic (à droite) | Renommer |
| Ctrl+N | Nouvelle banque |
| Ctrl+O | Ouvrir une banque |
| Ctrl+S | Enregistrer |

---

## 9. En cas de problème

| Symptôme | Cause et solution |
|---|---|
| Double-cliquer sur `BankComposer.bat` ne fait rien | Le Python de MSYS2 est introuvable. Vérifiez que `C:\msys64\mingw64\bin\pythonw.exe` existe. Pour voir l'erreur, lancez `C:/msys64/mingw64/bin/python3 bank_composer.py` dans un terminal |
| Barre d'état : « écoute indisponible : dx7render.dll introuvable » | Recompilez la bibliothèque d'écoute : `bash twine/tools/bank_composer/build_dx7render.sh` |
| Un fichier `.syx` n'apparaît pas | Ce n'est pas une banque DX7 de 32 voix (dump d'une seule voix, autre synthé, fichier abîmé) |
| Un son est très faible ou muet | Certains sons ont besoin d'une vélocité plus forte, d'une autre note ou d'une durée plus longue (attaque lente). Certains sons « utilitaires » des cartouches d'origine sont réellement vides |
| Le son entendu diffère de Twine | L'écoute correspond à TIMBRE = MORPH = 0,5 et au réglage MACRO neutre. Si vous jouez Twine avec d'autres réglages, le son change |
| Le DSP FM de Twine a été modifié | Relancez `build_dx7render.sh` pour que l'écoute reste fidèle |

---

## 10. Les fichiers de l'outil

Dans `twine/tools/bank_composer/` :

| Fichier | Rôle |
|---|---|
| `BankComposer.bat` | Lanceur (double-clic) |
| `bank_composer.py` | L'application (Python 3 + Tkinter, Python de MSYS2) |
| `dx7render.cpp` | Rendu audio d'un son avec le moteur FM de Twine |
| `dx7render.dll` | Ce rendu compilé, utilisé pour l'écoute |
| `build_dx7render.sh` | Recompile `dx7render.dll` (g++ MinGW64) |

L'application utilise aussi `twine/tools/compose_bank.py` pour lire les banques. Ce script fonctionne également seul, en ligne de commande :

```
python3 compose_bank.py list  <dossier|fichier.syx> [--find TEXTE]       # lister les sons
python3 compose_bank.py build <recette.txt> -o <sortie.syx> [--src DOSSIER]
```

La recette contient une ligne par son, par exemple `DX01.syx 5` ou `DX02.syx "E.PIANO 1" = MONPIANO`. Le détail est en tête du script.
