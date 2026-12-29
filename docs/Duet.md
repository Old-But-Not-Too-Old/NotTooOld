# DUET — Guide utilisateur

**Module : Duet** · 16 HP · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule)) · mono

<p align="center"><img src="img/Duet_panel.png" alt="Façade de Duet dans VCV Rack" width="288"></p>

Duet est un **double VCO numérique**. Ses deux sections, OSC 1 et OSC 2, sont identiques et proposent chacune 20 algorithmes de synthèse.

Le principe est simple : dans chaque section, on choisit un algorithme avec **ALGO**, puis on façonne le son avec un seul bouton, **PARAM**. Le reste est classique : octave, accord, sync.

La variété vient des **interactions entre les deux sections**, et elles ne demandent aucun câble :

- l'entrée PARAM de chaque section reçoit la sortie de l'autre ;
- OSC 2 se synchronise sur OSC 1 (dès que son interrupteur SYNC n'est pas sur OFF) ;
- OSC 2 suit la note d'OSC 1.

Il suffit d'ouvrir un atténuverteur pour qu'un oscillateur module l'autre.

---

## 1. Démarrage rapide

1. Branchez **OUT 1** (ou **MIX**) sur votre mixeur, en passant par un VCA si besoin. Vous entendez OSC 1 en Saw/Tri à C4.
2. Branchez un séquenceur ou un clavier sur **V/OCT 1**. OSC 2 suit la même note, car V/OCT 2 est normalisé à V/OCT 1.
3. Tournez **ALGO 1** pour parcourir les 20 algorithmes, puis **PARAM 1** pour modifier le timbre.
4. Écoutez **MIX** : OSC 2 joue un sinus une octave au-dessus.
5. Ouvrez **CV AMT 1**, l'atténuverteur au-dessus du jack PARAM 1. OSC 2 module alors le timbre d'OSC 1, sans câble.

Réglages par défaut :

- OSC 1 en Saw/Tri, OSC 2 en Sine une octave au-dessus (OCT 2 sur +1) ;
- PARAM à 50 %, TUNE et atténuverteurs au centre ;
- sync sur OFF.

---

## 2. La façade

Les deux sections sont en miroir : OSC 1 à gauche, OSC 2 à droite. Les contrôles partagés et les jacks sont en bas.

### 2.1 Une section (OSC 1 ou OSC 2)

| Élément | Rôle |
|---|---|
| **ALGO** (bouton cranté) | Choix de l'algorithme, 20 positions. L'infobulle affiche son nom. |
| **PARAM** (grand bouton orange) | Le paramètre de l'algorithme, 0 à 100 %. Son effet est décrit au §3. |
| **OCT** (bouton cranté) | Octave, de −4 à +4. Au centre, 0 V donne C4. |
| **TUNE** | Accord continu sur ±½ octave (±6 demi-tons) autour de l'octave choisie. Au centre, l'octave est juste. |
| **SYNC** (interrupteur 3 positions) | **OFF** (en bas), **HARD** ou **SOFT** (en haut), voir §7. La source est écrite à côté : **SYNC FROM SYNC IN** pour OSC 1, **SYNC FROM OSC 1** pour OSC 2. |
| **LED SYNC** | Clignote à chaque événement de sync reçu (si SYNC n'est pas sur OFF). |

### 2.2 Rangée commune

| Élément | Rôle |
|---|---|
| **CV AMT** (gauche, sur le jack PARAM 1) | Atténuverteur de la CV de PARAM 1, de −100 % à +100 %. À 100 %, ±5 V déplacent PARAM de ±50 %. |
| **FM MODE** | Rôle de l'entrée FM : **TZ** (en bas), **LIN** ou **VCA** (en haut). Voir §6. |
| **FM AMT** | Atténuverteur de l'entrée FM (OSC 1 uniquement). |
| **CV AMT** (droite, sur le jack PARAM 2) | Atténuverteur de la CV de PARAM 2. |

Chaque atténuverteur est placé juste au-dessus de son jack. Au centre, il ne laisse passer aucune CV. À gauche, la CV est inversée.

### 2.3 Entrées et sorties

8 entrées, de gauche à droite : **V/OCT 1, PARAM 1, ALGO 1, FM, SYNC, ALGO 2, PARAM 2, V/OCT 2**.
Les liaisons internes sont rappelées en petit sous les jacks : « OUT 2 », « > OSC 1 », « OUT 1 », « V/OCT 1 » (§8).

4 sorties, sur fond inversé : **OUT 1, SUB, MIX, OUT 2**. OUT 1, SUB et OUT 2 ont une LED (§9).

---

## 3. Les 20 algorithmes

| # | Algorithme | Ce que fait PARAM (0 → 100 %) |
|---|---|---|
| 1 | **Saw/Tri** | Triangle → dent de scie. |
| 2 | **Sine** | Symétrie. À 50 %, sinus pur ; vers les extrémités, montée ou descente raide (« scie douce »). |
| 3 | **Square/Pulse** | Rapport cyclique, de 50 % (carré) à 5 % (impulsion fine). |
| 4 | **Quad saw** | 4 scies à la même fréquence, décalées en phase. À 0, une seule scie, plus forte. Vers 100 %, chaque scie est décalée d'¼ de cycle : son creux. Moduler PARAM donne un effet de PWM sur des scies. |
| 5 | **Additive odd** | Harmoniques impaires 1, 3, 5… 13 (7 sinus). PARAM ajoute les partiels un à un, du sinus vers le carré. |
| 6 | **Additive even** | Fondamentale + harmoniques paires 2, 4… 12 : octaves superposées, son d'orgue. |
| 7 | **Additive all** | Harmoniques 1 à 7 : du sinus vers la scie. |
| 8 | **Unison square** | 3 carrés désaccordés, de 0 à ±30 cents. La loi est quadratique : le début de course est fin. |
| 9 | **Unison saw** | 5 scies désaccordées, même loi : son « supersaw ». |
| 10 | **Crush saw** | Scie réduite en nombre de niveaux, de 24 à 3. |
| 11 | **Crush sine** | Sinus réduit en nombre de niveaux, de 24 à 3. |
| 12 | **Sync square** | Carré en hard sync sur un oscillateur maître caché. PARAM règle le rapport esclave / maître, de 1 à 8 : balayage typique de la sync. |
| 13 | **Sync pulse** | Comme 12, avec une impulsion à 25 %. |
| 14 | **Sync saw** | Comme 12, avec une scie. |
| 15 | **Sync tri** | Triangle en soft sync (inversion de sens), rapport 1 → 8 : plus doux. |
| 16 | **Sync sine** | Sinus en soft sync, rapport 1 → 8. |
| 17 | **Ring** | Deux sinus multipliés. PARAM règle le rapport du 2ᵉ sinus, de 0,5 à 8 : sons métalliques, cloches. |
| 18 | **Noise LP** | Bruit blanc dans un passe-bas résonant. PARAM règle la résonance, de 0 à presque l'auto-oscillation. |
| 19 | **Noise BP** | Bruit dans un passe-bande. PARAM règle la largeur, de 4 octaves à 1/12 d'octave. |
| 20 | **Noise reso** | Bruit dans un résonateur, Q de 2 à 500 : bruit « accordé », sifflements. |

Remarques :

- **Les bruits sont jouables.** La hauteur (V/OCT, OCT, TUNE) règle la fréquence de coupure. Avec Noise reso et PARAM vers 90 %, on joue des mélodies sifflées. La sync n'agit pas sur les bruits.
- **Self-sync (12 à 16)** : le rapport reste constant quand la note change, donc le timbre suit le clavier.
- **Volume homogène** : tous les algorithmes sortent à peu près au même niveau (3,2 V RMS ± 2 dB à PARAM 50 %). Changer d'ALGO ne fait pas sauter le volume. L'additif, le Quad saw et les bruits compensent aussi PARAM.
- **Changement sans clic** : changer d'ALGO ou de SYNC passe par un fondu de 5 ms.

---

## 4. Choisir l'algorithme par CV (entrées ALGO 1 et ALGO 2)

La tension **décale** l'algorithme choisi au bouton :

- **0,5 V par algorithme** : +1 V avance de deux algorithmes, −0,5 V recule d'un ;
- à 0 V, c'est la position du bouton qui joue ;
- **la liste est circulaire** : après 20 vient 1. Une rampe ou un LFO lent parcourt toute la liste sans buter ;
- une petite hystérésis évite qu'une CV bruitée hésite entre deux algorithmes ;
- le changement se fait sans clic.

L'entrée est faite pour changer de timbre en rythme (séquenceur, S&H), pas pour moduler à l'audio. PARAM garde sa valeur d'un algorithme à l'autre.

L'infobulle du bouton ALGO montre la position du bouton. Pour savoir ce qui joue vraiment (bouton + CV), survolez le jack ALGO : il affiche « Playing: … ».

---

## 5. Accord

- 0 V = **C4** (261,63 Hz) avec OCT sur 0 et TUNE au centre.
- **OCT** avance par octaves, de −4 à +4. **TUNE** couvre ±6 demi-tons en continu : quinte, quarte, ou léger désaccord autour de l'unisson.
- **V/OCT 2 non branché reçoit V/OCT 1** : OSC 2 suit la note d'OSC 1, avec son propre OCT et son propre TUNE. L'intervalle entre les deux oscillateurs se règle donc avec OCT 2 et TUNE 2.
- Par défaut, OSC 2 est une octave au-dessus d'OSC 1.

---

## 6. FM (entrée FM, OSC 1)

L'entrée **FM** et l'atténuverteur **FM AMT** agissent sur OSC 1. **FM MODE** choisit leur rôle :

| Position | Effet |
|---|---|
| **TZ** (en bas) | FM linéaire **à travers zéro**. La fréquence d'OSC 1 est multipliée par (1 + I × v/5), avec I de 0 à 4 selon FM AMT. Sous zéro, l'onde est lue à l'envers. Le timbre reste stable sur tout le clavier : c'est la FM des sons de cloches et de basses métalliques. Sur les bruits, elle module la coupure. |
| **LIN** | FM exponentielle légère, ±1 octave au maximum pour ±5 V : vibrato, modulations douces. |
| **VCA** (en haut) | L'entrée règle le volume d'OSC 1 : 0 à 5 V donne 0 à 100 %, FM AMT compris. **Sans câble, le VCA est ouvert.** |

Pour une FM entre les deux sections, branchez **OUT 2** dans **FM**, réglez OSC 2 en Sine et ouvrez FM AMT. OCT 2 et TUNE 2 donnent les rapports harmoniques (OSC 2 à +1 oct, +1 oct + quinte avec TUNE 2 sur +7 demi-tons… au-delà de +6, passez à l'octave suivante et descendez TUNE).

---

## 7. Sync

Chaque section a son interrupteur SYNC, avec une source fixe :

- **OSC 1 ← entrée SYNC.** Sans câble dans SYNC, l'interrupteur SYNC d'OSC 1 n'a pas d'effet. Le seuil est de 1,5 V ; l'entrée se réarme sous 0,1 V.
- **OSC 2 ← OSC 1**, toujours, que l'entrée SYNC soit branchée ou non. OSC 2 se synchronise sur chaque cycle d'OSC 1 : il prend la hauteur d'OSC 1, et son propre accord (OCT 2, TUNE 2) règle le timbre.
- **En cascade** : si OSC 1 est lui-même en hard sync sur l'entrée SYNC, chaque reset d'OSC 1 resynchronise aussi OSC 2.

| Position | Effet |
|---|---|
| **OFF** (en bas) | aucune sync |
| **HARD** | **Hard sync** : la phase repart à zéro à chaque événement |
| **SOFT** (en haut) | **Soft sync** : le sens de lecture s'inverse à chaque événement. Plus doux que le hard sync. |

---

## 8. Les liaisons internes : jouer sans câble

Ces connexions relient les sections. Elles restent actives quand les sorties sont branchées.

| Jack ou réglage | Reçoit | Effet |
|---|---|---|
| **PARAM 1** (jack libre) | **OUT 2** | Ouvrez CV AMT 1 : OSC 2 module le timbre d'OSC 1, à fréquence audio (FM de forme d'onde, timbres complexes). Avec OSC 2 très bas (OCT 2 sur −4), la modulation devient un battement plus lent. |
| **PARAM 2** (jack libre) | **OUT 1** | Pareil dans l'autre sens. Les deux à la fois créent une modulation croisée qui peut devenir chaotique. |
| **SYNC 2** (toujours) | **OSC 1** | Mettez SYNC 2 sur HARD : OSC 2 se synchronise sur OSC 1. Montez OCT 2 / TUNE 2 pour le balayage classique de la sync. |
| **V/OCT 2** (jack libre) | **V/OCT 1** | OSC 2 suit la note d'OSC 1. |

### Idées de patch

- **Sync classique** : OSC 2 en Saw/Tri à 100 %, SYNC 2 sur HARD, OSC 1 qui joue la note. Modulez TUNE 2 pour le cri de la sync. Écoutez OUT 2.
- **Timbre animé** : un LFO externe lent dans PARAM 1, ou OSC 2 très bas (OCT 2 sur −4) avec CV AMT 1 ouvert à moitié. Essayez avec Quad saw, Unison saw ou Additive.
- **Unisson épais** : les deux sections en Unison saw, TUNE 2 légèrement décalé, écoutez MIX.
- **Deux voix** : une séquence dans V/OCT 1, une autre dans V/OCT 2 : deux oscillateurs indépendants.
- **Bruit mélodique** : OSC 1 en Noise reso, PARAM vers 90 %, une séquence sur V/OCT 1.

---

## 9. Sorties, niveaux et LED

| Sortie | Signal |
|---|---|
| **OUT 1, OUT 2** | Environ ±5 V crête (≈ 3,2 V RMS) ; les carrés sont ramenés à ±3,5 V pour ne pas sonner plus fort. |
| **SUB** | Carré une octave sous OSC 1, ±5 V. |
| **MIX** | (OUT 1 + OUT 2) / 2. |

- Un limiteur doux agit au-delà de 8 V. Aucune sortie ne dépasse ±10 V, même avec une FM extrême ou des modulations croisées.
- Les sorties ont 2 échantillons de retard, le prix de l'anti-repliement. C'est inaudible, et SUB est retardé d'autant pour rester aligné.
- **LED OUT 1 / OUT 2** : bicolores, elles suivent le signal (vert = positif, rouge = négatif).
- **LED SUB** : suit le carré.
- **LED SYNC** de chaque section : flash à chaque événement de sync reçu. Pour OSC 2 avec SYNC sur HARD ou SOFT, elle reste allumée en continu, puisque OSC 1 lui envoie un événement à chaque cycle.

---

## 10. Menu contextuel

Un seul réglage, de confort : **Fixed random seed**.

- Coché, le générateur aléatoire repart toujours de la même graine. Les bruits et les phases de départ des unissons sont identiques à chaque chargement du patch.
- Décoché (par défaut), chaque instance a sa propre graine.
- Le réglage est enregistré dans le patch.

**Randomize** (menu de Rack) tire au hasard ALGO, PARAM, SYNC, FM MODE et les atténuverteurs. Il ne touche pas à OCT ni à TUNE : le timbre change sans désaccorder le module.

---

## 11. Dépannage

| Symptôme | Cause probable |
|---|---|
| OSC 1 muet | FM MODE sur VCA avec un câble dans FM, et FM AMT au centre ou la tension à 0 V. |
| CV AMT ouvert mais rien ne se passe | La CV ajoutée sature PARAM déjà en butée ; ramenez PARAM vers 50 %. |
| La normalisation PARAM ← OUT n'a pas d'effet | L'atténuverteur CV AMT est au centre. Un câble dans le jack PARAM coupe aussi la normalisation. |
| OSC 2 ne suit pas la note d'OSC 1 | Un câble est branché dans V/OCT 2. |
| SYNC d'OSC 1 ne fait rien | Rien n'est branché dans l'entrée SYNC : OSC 1 se synchronise seulement sur elle. |
| La sync ne fait rien | Interrupteur SYNC sur OFF, algorithme de bruit, ou rapport de fréquences entier exact (l'esclave est déjà en phase). |
| OSC 2 sonne à la hauteur d'OSC 1 malgré OCT 2 | SYNC 2 est sur HARD ou SOFT : OSC 2 est synchronisé sur OSC 1. |
| ALGO ne joue pas ce qu'affiche le bouton | Une tension est présente sur l'entrée ALGO. Le jack indique l'algorithme joué (« Playing: … »). |
| Entrée polyphonique | Duet est mono : seul le canal 1 est utilisé. |

---

## Annexe : 4ms MetaModule

- Le module est identique sous Rack et sur le MetaModule : même panneau, pas de menu nécessaire au son.
- L'écran affiche le nom de l'algorithme, l'octave, l'accord en demi-tons et la position de SYNC.
- Le pire cas en CPU est l'Unison saw sur les deux sections.
