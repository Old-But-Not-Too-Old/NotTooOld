## UNE VERSION UNIQUEMENT SIMPLIFIE mais avec 8 Piste

## Contexte
Je suis développeur en C++, et je souhaite créer un module dans VCVRack 2, compatible avec le module hardware "4MS Metamodule", donc n'utiliser que des fonctions compatibles avec le "4MS metamodule".

J'ai déjà un projet plugin.
Je compte utiliser le plugin SDK MetaModule (metamodule-plugin-sdk, basé sur le SDK Rack)
Version du SDK VCV RACK : 2.6.6
Version du SDM Metamodule : 2.4.0

## Présentation
Je veux créer un module permettant d'enregistrer une boucle à la volée sur une longueur libre (temps max en secondes à définir en fonction des limites de la version qui doit fonctionner sur le 4MS metamodule), et que la lecture démarre en boucle dès la fin de l'enregistrement (sans clic entre fin et début de boucle). 

Je souhaite ce fonctionnement sur 8 canaux (donc 8 fois le fonctionnement que je décris) avec chacun leurs in, out, boutons et knobs.

Ci-dessous le fonctionnement souhaité sur chaque canal : 

Un knob permet de régler le pourcentage Dry/wet : 
        - DRY : reproduit le signal en input
        - WET : reproduit le signal présent dans le buffer de Loop

Fonctionnement du Bouton Record : 
    - Le bouton RECORD permet de déclencher et d'arrêter l'enregistrement du signal en Input
        - 1er clic lance le RECORD (1er enregistrement)
        - 2ieme clic arrête le RECORD et la lecture démarre en boucle (sans clic entre fin et début de boucle).
    - Le 1er enregistrement définit la longueur de la boucle. 
    - Mode Punch-In / Punch-Out : si on reclique sur RECORD pendant la lecture, un nouvel enregistrement écrase le 1er (en mode punch-in/punch-out) jusqu'à ce qu'on reclique sur RECORD, sans interrompre la lecture. Ainsi on peut écraser une partie seulement de la boucle en cours de lecture. L'enregistrement ne doit pas repartir du début de la boucle, mais bien écraser la boucle à partir de l'endroit où est la lecture en cours.

Le bouton CLEAR permet de vider le buffer de la loop et de remettre à zéro la longueur de la boucle. Ainsi le RECORD suivant est considéré comme le 1er enregistrement.


## Les Inputs
    - 8 jack Input pour les 8 sources (CV ou Audio) qui seront enregistrées dans les 8 buffers
    - 8 jack Ouput pour la sortie des 8 pistes
    - 8 jack Output qui envoient un Trig à la fin de la lecture de la boucle (End-Of-Cycle)

## Les Contrôles
    - 8 boutons Record (avec une grosse LED Rouge indiquant quand le Record est en cours). La LED passe à Vert en mode Lecture, et Grise quand le buffer est vide.
    - 8 boutons Clear
    - 8 knobs Dry/Wet
    - Le panel doit être adaptée pour une lecture optimisé sur le Metamodule. Les LED peuvent être remplacés par des visuels plus lisibles si besoin.

## Contraintes Performances
- Les perfs doivent être acceptables sur le 4MS Metamodule, donc il faut me dire si c'est possible avec 8 pistes en CV et Audio. Si pas possible avec de l'audio, une version avec 8 pistes en CV sera acceptable.
- Essayer d'estimer les temps max (en secondes) en version Audio ou en version CV que les buffers pourraient avoir.
- Voir si le Metamodule pourra supporter plusieurs RECORD en même temps, en version Audio ou en version CV. 
- Si les performances le permettent en Audio, voir si on peut ajouter 8 knobs pour régler la vitesse de lecture de la boucle (de -2x à + 2X). Si seulement la version CV est possible, ne pas ajouter cette option.

Peut-on évaluer si mes spécifications sont suffisantes ?