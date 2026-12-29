# ACID 303 — Guide utilisateur

**Module : Acid303** · 12 HP · VCV Rack 2 · existe aussi pour le 4ms MetaModule ([annexe](#annexe--4ms-metamodule)) · mono

<p align="center"><img src="img/Acid303_panel.png" alt="Façade de Acid303 dans VCV Rack" width="216"></p>

Acid303 est une **voix de basse acide** : un oscillateur (dent de scie ou carré), un filtre passe-bas résonant qui « couine », une enveloppe de filtre et un amplificateur, avec les deux gestes qui font ce son, l'**accent** et le **slide** (glissement d'une note à l'autre). Il n'a pas de séquenceur intégré : il se joue depuis n'importe quel séquenceur qui fournit une hauteur, un gate, et si possible un accent et un slide.

Acid303 s'inspire de la **TB-303** de Roland. C'est une réalisation indépendante, ni affiliée à Roland ni approuvée par Roland ; le nom n'est cité que pour indiquer l'inspiration.

---

## 1. Démarrage rapide

1. Branchez la sortie de hauteur d'un séquenceur sur **V/OCT**, sa sortie de gate sur **GATE**, et **OUT** sur votre mixeur.
2. Lancez le séquenceur : vous entendez une basse filtrée.
3. Tournez **CUTOFF** et **RESO** : c'est là que tout se joue. Montez **ENV MOD** pour que chaque note « s'ouvre », réglez sa durée avec **DECAY**.
4. Si votre séquenceur a des sorties d'accent et de slide, branchez-les sur **ACCENT** et **SLIDE**.

---

## 2. La façade

- **En haut** : les quatre entrées de jeu, **V/OCT**, **GATE**, **ACCENT** et **SLIDE**.
- **Bandes CV** : pour CUTOFF, RESO, ENV MOD et SLIDE, un petit bouton d'atténuation (atténuverteur, gradué de − à +) et une entrée **CV**.
- **Section principale** : TUNE, CUTOFF (le grand bouton), RESO ; ENV MOD, DECAY, ACCENT ; SLIDE, l'inverseur **WAVE** et VOLUME.
- **En bas** : les sorties **OUT** (le son) et **ENV** (l'enveloppe) dans le cadre orange.

---

## 3. Les réglages

| Commande | Plage | Défaut | Rôle |
|---|---|---|---|
| **TUNE** | −7 à +7 demi-tons | 0 (repère orange) | Accord de l'oscillateur. |
| **WAVE** | SAW / SQR | SAW (en bas) | Dent de scie ou carré (un carré un peu asymétrique, obtenu en déformant la dent de scie). |
| **CUTOFF** | 40 Hz à 2,5 kHz | 316 Hz | Fréquence de coupure du filtre, avant l'enveloppe. |
| **RESO** | 0 à 100 % | 30 % | Résonance. Monte jusqu'au sifflement caractéristique, sans jamais entrer en auto-oscillation. |
| **ENV MOD** | 0 à 100 % | 50 % | Ampleur de l'ouverture du filtre à chaque note (jusqu'à 4,5 octaves au-dessus de CUTOFF). |
| **DECAY** | 0,2 à 2 s | 0,4 s | Durée de la retombée de l'enveloppe de filtre. |
| **ACCENT** | 0 à 100 % | 50 % | Intensité de l'accent (voir §5). |
| **SLIDE** | 0 à 500 ms | 60 ms | Durée du glissement entre deux notes liées (voir §6). |
| **VOLUME** | 0 à 100 % | 70 % | Niveau de sortie. |

Le filtre a une pente d'environ 18 dB par octave et sature doucement quand on le pousse : plus la résonance est forte, plus le son devient rugueux.

---

## 4. Gate et enveloppe

- **GATE** ouvre l'amplificateur tant qu'il est haut (au-dessus de 1 V). La note s'arrête quand le gate retombe.
- Chaque **front montant** du gate relance l'**enveloppe de filtre** : une attaque très courte (3 ms), puis une retombée réglée par DECAY.
- Si le gate **reste haut** d'une note à la suivante, l'enveloppe n'est pas relancée : les notes sont **liées** (legato). C'est ce qui permet le slide.

La sortie **ENV** donne cette enveloppe, de 0 à 10 V, accents compris : pratique pour moduler un autre module au rythme de la basse.

---

## 5. Accent

L'entrée **ACCENT** est lue au moment où le gate monte. Toute tension au-dessus de 0,5 V accentue la note, d'autant plus que la tension est forte (10 V = accent maximal). Une note accentuée :

- a une enveloppe de filtre **courte** (environ 200 ms), quel que soit DECAY ;
- reçoit un **coup de filtre** supplémentaire (jusqu'à 2,5 octaves) ;
- est **plus forte** (jusqu'à +50 %).

Le bouton **ACCENT** dose les deux derniers effets. Les accents **s'accumulent** : sur plusieurs notes accentuées rapprochées, le coup de filtre monte de note en note, ce qui donne le « wow » caractéristique des lignes acides.

---

## 6. Slide

Tant que l'entrée **SLIDE** est haute (au-dessus de 1 V), la hauteur ne saute plus d'une note à l'autre : elle **glisse**, à la vitesse réglée par le bouton SLIDE (0 à 500 ms). Quand SLIDE est bas, la hauteur suit V/OCT instantanément.

Pour un slide classique, le séquenceur doit faire deux choses sur la note qui glisse vers la suivante : garder le **gate haut** jusqu'à la note suivante (pas de nouvelle attaque), et mettre **SLIDE** à l'état haut.

---

## 7. Entrées CV

Chaque entrée CV passe par l'atténuverteur placé au-dessus (au centre : aucun effet ; à droite : effet positif ; à gauche : effet inversé) :

| Entrée | Atténuverteur à fond à droite |
|---|---|
| **CUTOFF CV** | 1 V/octave : la coupure suit la hauteur des notes si vous y branchez aussi V/OCT. |
| **RESO CV** | 10 V parcourent toute la course de RESO. |
| **ENV MOD CV** | 10 V parcourent toute la course de ENV MOD. |
| **SLIDE CV** | 1 V ajoute 50 ms au temps de slide. |

V/OCT suit la norme 1 V/octave, 0 V = do 4 (C4).

---

## 8. Idées d'utilisation

- **Ligne acide classique** : CUTOFF bas (vers 10 h), RESO 70 %, ENV MOD 60 %, DECAY court, accents et slides depuis le séquenceur ; tournez lentement CUTOFF et RESO pendant que la ligne joue.
- **Basse ronde** : WAVE SQR, RESO 10 %, ENV MOD 20 %, DECAY 1 s.
- **Filtre qui respire** : un LFO lent sur CUTOFF CV, atténuverteur vers 30 %.
- **Suivi de clavier** : V/OCT multiplié vers CUTOFF CV, atténuverteur à fond : le timbre reste le même sur tout le clavier.
- **Plus de grain** : la sortie OUT dans une saturation (overdrive) avant le mixeur.

---

## Annexe : 4ms MetaModule

Acid303 fonctionne de la même façon sur le MetaModule : même façade, mêmes commandes, même son. Le module est léger en CPU : les coefficients du filtre et des enveloppes ne sont recalculés qu'un échantillon sur huit.
