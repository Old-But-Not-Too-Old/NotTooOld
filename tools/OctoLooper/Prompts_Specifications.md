## Prompt pour créer un 8LFO
#####################################
## Objectif
Je suis développeur en C++, et je souhaite créer un module dans VCVRack 2, compatible avec le module hardware "4MS Metamodule", donc n'utiliser que des fonctions compatibles avec le "4MS metamodule".
Le module que je souhaite créer est un module proposant 8 LFO.

Je dois utiliser le plugin SDK MetaModule (metamodule-plugin-sdk, basé sur le SDK Rack)
Version du SDK VCV RACK : 2.6.6
Version du SDM Metamodule : 2.4.0
Le Code doit être compatible C++11 pour VCV Rack.

## Warning sur la charge CPU
- le 4MS Metamodule a des ressources CPU limitées, donc prendre un soin particulier à ce que le code génère la charge CPU la plus faible possible
- si besoin de limiter la charge CPU, proposer des adaptations pour la réduire.


## Fonctionnalités souhaitées
- 1 input global pour la clock. J'enverrai dedans des trigs en BPM (par exemple 90 BPM, 120 BPM,...)
- 1 input global Trig pour le reset de tous les LFO
- 1 CV Input global modulera la fréquence de tous les LFO. Avec un atténuateur dédié.
- 1 potentiomètre globale agira sur la curve des formes d'onde de tous les LFOS, en continue de Logarithmique à linéaire puis à Exponentiel. Avec un input CV et un potentiomètre attenuateur associé.
- 1 potentiomètre global permettra de décaler la phase de chaque LFO par rapport au précédent, de 0 à 45 degré. Le 1er sert de référence. Avec un input CV et un potentiomètre attenuateur associé.

- pour chacun des 8 LFOs :
    - 1 potentiomètre pour la Fréquence du LFO
        - si pas de clock branchée en input : Fréquence de 2Hz à 400Hz 
        - si clock branchée en input : Fréquence multiple (à droite) ou diviseur (à gauche) de la clock. Par exemple 1/32, 1/16, 1/8, 1/4, 1/2, 1 , 2, 4, 8, 16, 32. 
    - 1 potentiomètre pour le choix de la forme d'onde du LFO : un morphing continue entre les formes SIN, ramp-up, ramp-down, triangle, smooth random. Pas de rectangle. Les mettre dans l'ordre le plus pratique pour le morphing, si possible avec le Smooth random en dernière position.

    - la plage du signal de sortie sera au max de -10V à +10V, quelquesoit le réglage d'offset
        - par défaut la plage de sortie est -5V/+5V = P1
        - 1 potentiometre "Intensité" du LFO : un atténuateur, avec un facteur de 0 à 1 = P2
        - 1 potentiomètre d'Offset du signal de sortie, offset de -5V à + 5V = P3
    - 1 output pour le signal du LFO. Le signal de sortie est donc égal : (P1*P2)+P3, ce qui ne devrait jamais sortir de la plage -10V/+10V
    - 1 output pour le signal inversé

## Spécifications pour le PANEL
- utiliser des components standard du SDK VCV rack
- je préfère un ton sobre, avec un fond sombre, et des cadres de couleur claire derrière les outputs.
- proposer la taille en HP qui permet une lisibilité correcte.
- en haut les paramètres globaux aux 8 LFO
- pour les 8 LFOS : dans l'ordre de haut en bas pour les potentiomètres : 
     1. potentiomètre pour le choix de la forme d'onde du LFO
    2. potentiomètre pour la Fréquence du LFO
    3. potentiomètre d'Offset du signal de sortie
    4. potentiometre "Intensité" 
- le .SVG du panel devra être transformé en .PNG. Je sais le faire, mais garder en tête que le Module devra être lisible sur le metamodule (hauteur max 240). La taille en largeur du Panel peut donc être adaptée pour être plus lisible.


Est-ce que ces spécifications sont cohérentes et suffisantes, où faut-il fournir plus d'informations ?



## Prompt pour adapter le MultiMod
#####################################
## Objectif
Je suis développeur en C++, et je souhaite créer un module dans VCVRack 2, compatible avec le module hardware "4MS Metamodule", donc n'utiliser que des fonctions compatibles avec le "4MS metamodule".
Le module que je souhaite recréer est le module hardware MultiMod de la marque "Make Noise".

Je compte utiliser le plugin SDK MetaModule (metamodule-plugin-sdk, basé sur le SDK Rack)
Version du SDK VCV RACK : 2.6.6
Version du SDM Metamodule : 2.4.0

## Fonctionnalités souhaitées
Je te passe le le fichier multimod-manual.pdf qui contient les spéc fonctionnelles ainsi qu'une idée pour dessiner le Panel. 
Le chapitre "introduction" décrit le principe de fonctionnement

## Adaptations à faire sur le PANEL
- pas besoin de reprendre le graphismes spécifiques du module, les labels suffisent
- les boutons Hold et Shape ont des retours visuels sur le module hardware, voir s'il est possible de proposer une adaptation pour que ces couleurs (ou équivalent) puissent être lisible sur le Module quand il est chargé dans le MetaModule
- adapter la taille du .SVG pour qu'il soit compatible avec VCV Rack 2
- le .SVG du panel devra être transformé en .PNG. Je sais le faire, mais garder en tête que le Module devra être lisible sur le metamodule (hauteur max 240). La taille en largeur du Panel peut donc être adaptée pour être plus lisible.

## Warning sur la charge CPU
- le 4MS Metamodule a des ressources CPU limitées, donc prendre un soin particulier à ce que le code génère la charge CPU la plus faible possible
- si besoin de limiter la charge CPU, proposer des adaptations pour la réduire.

Est-ce que ces spécifications sont suffisantes, où faut-il fournir plus d'informations ?


## Prompt pour créer un visualiseur 8 voies
###########################################
## Contexte
Je suis développeur en C++, et je souhaite créer un module dans VCVRack 2, compatible avec le module hardware "4MS Metamodule", donc n'utiliser que des fonctions compatibles avec le "4MS metamodule".

Je dois utiliser le SDK VCV Rack 2 et le SDK MetaModule (metamodule-plugin-sdk, basé sur le SDK Rack)
Version du SDK VCV RACK : 2.6.6
Version du SDM Metamodule : 2.4.0

Le module que je souhaite créer s'inspire du module SCOPE natif de VCV RACK, à savoir un oscilloscope, avec la différence que je veux pouvoir afficher 8 channel et pas seulement 2.

## Fonctionnalités souhaitées
- L'appeler 8xScope
- 8 channel
- 1 jack input et 1 jack outpout par channel
- chaque channel à une plage d'affichage -10V à 10V ou -5V à 5V. 1 switch "Range" global à tous les channel permet de switcher entre -10V à 10V (valeur haute du switch) ou -5V à 5V (valeur basse du switch). 
- 1 potentiomètre GAIN (0 à 5V) global aux 8 channels agit sur la valeur en Input avant affichage, mais pas sur la valeur en Output. Ceci pour améliorer le confort de lecture quand les valeurs sont trop faibles.
- si la valeur en entrée dépasse la plage d'affichage, afficher la valeur max d'affichage (crête)
- 1 potentiomètre TIME global aux 8 canaux permet de changer la vitesse de défilement (comme sur SCOPE de VCV Rack 2)

Graphiquement : 
- module équivalent à 14-16HP (peut être plus si ce n'est pas suffisant, mais doit pouvoir s'afficher en entier sur le 4MS MetaModule)
- je veux pouvoir visualiser 8 channel, soit dans 1 colonne de haut en bas, soit dans 2 colonnes de 4 channels si c'est mieux lisible sur le 4MS Metamodule qui a un petit écran
- Représenter la ligne du 0V pour chaque channel 
- Afficher un rectangle de couleur en background de chaque channel, pour ne pas les confondre visuellement. Alterner entre 2 couleurs (par exemple gris assez foncé et noir).
- Afficher les courbes dans des couleurs bien distinctes du fond. Si la gestion des couleurs prends trop de ressources, toutes les lignes peuvent être blanches (à condition qu'elles se distinguent bien du fonc)
- Afficher le n° (1 à 8) à gauche du channel
- adapter la taille du pannel .SVG pour qu'il soit compatible avec VCV Rack 2
- le .SVG du panel devra être transformé en .PNG. Je sais le faire, mais garder en tête que le Module devra être lisible sur le metamodule (hauteur max 240). 

## Warning sur la charge CPU
- le 4MS Metamodule a des ressources CPU limitées, donc prendre un soin particulier à ce que le code génère la charge CPU la plus faible possible
- si besoin de limiter la charge CPU, proposer des adaptations pour la réduire.

## Livrables attendus
- le fichier .cpp du Module
- le panel au format SVG. Si c'est plus économique pour toi, un fichier .py de génération du SVG et l'instruction pour le générer me suffisent.
- les components au format SVG
J'ai déjà un plugin existant, pas besoin de me générer le plugin.json ni le plugin.cpp ou plugin.hh

Est-ce que ces spécifications sont suffisantes, où faut-il fournir plus d'informations ?
Je propose par commencer par une pre-view du panel afin de le valider avant de générer le code.


################
## Prompt pour adapter le Polimaths
#####################################
## Objectif
Je suis développeur en C++, et je souhaite créer un module dans VCVRack 2, compatible avec le module hardware "4MS Metamodule", donc n'utiliser que des fonctions compatibles avec le "4MS metamodule".
Le module que je souhaite recréer est le module hardware Polimaths de la marque "Make Noise".

Je compte utiliser le plugin SDK MetaModule (metamodule-plugin-sdk, basé sur le SDK Rack)
Version du SDK VCV RACK : 2.6.6
Version du SDM Metamodule : 2.4.0

## Fonctionnalités souhaitées
Je te passe le le fichier polimaths-manual.pdf qui contient les spéc fonctionnelles ainsi qu'une idée pour dessiner le Panel. Les pages 1 à 5 sont inutiles. 
Le chapitre "introduction" décrit le principe de fonctionnement

## Adaptations à faire sur le PANEL
- pas besoin de reprendre les graphismes spécifiques du module, les labels suffisent. Par contre sur les attenuverters et bouton "Strength" garder les signes + et - ainsi que l'indication du niveau central. 
- sur le panel, essayer de garder les mêmes positions relatives des knows, input et output, button,etc que l'original  
- pas besoin de dessiner des Screw
- dessiner des flèches pour montrer quel CV input agit sur quel paramètre
- pour le knob Curve, essayer de garder une indication visuel pour rappeler les 3 formes proposées.
- les boutons Cycle et Mode ont des retours visuels sur le module hardware, voir s'il est possible de proposer une adaptation pour que ces couleurs (ou équivalent) puissent être lisibles sur le Module quand il est chargé dans le MetaModule
- adapter la taille du .SVG pour qu'il soit compatible avec VCV Rack 2
- le .SVG du panel devra être transformé en .PNG. Je sais le faire, mais garder en tête que le Module devra être lisible sur le metamodule (hauteur max 240). La taille en largeur du Panel peut donc être adaptée pour être plus lisible.

## Warning sur la charge CPU
- le 4MS Metamodule a des ressources CPU limitées, donc prendre un soin particulier à ce que le code génère la charge CPU la plus faible possible
- si besoin de limiter la charge CPU, proposer des adaptations pour la réduire.

Est-ce que ces spécifications sont suffisantes, où faut-il fournir plus d'informations ?



################
## Prompt pour adapter le Vostok-HALO
#####################################
## Objectif
Je suis développeur en C++, et je souhaite créer un module dans VCVRack 2, compatible avec le module hardware "4MS Metamodule", donc n'utiliser que des fonctions compatibles avec le "4MS metamodule".
Le module que je souhaite recréer est le module hardware HALO de la marque "Vostok Instrument".

Je compte utiliser le plugin SDK MetaModule (metamodule-plugin-sdk, basé sur le SDK Rack)
Version du SDK VCV RACK : 2.6.6
Version du SDM Metamodule : 2.4.0

## Fonctionnalités souhaitées
Je te passe le le fichier Halo_User_Manual.pdf qui contient les spéc fonctionnelles ainsi qu'une idée pour dessiner le Panel. 
Le chapitre "introduction" décrit le principe de fonctionnement

## Adaptations à faire sur le PANEL
- pas besoin de dessiner des Screw dans les 4 coins
- le module originale a une animation lumineuse des chiffres pour indiquer le niveau du LFO. Pas la peine de reprendre ça. 
- adapter la taille du .SVG pour qu'il soit compatible avec VCV Rack 2
- le .SVG du panel devra être transformé en .PNG. Je sais le faire, mais garder en tête que le Module devra être lisible sur le metamodule (hauteur max 240). La taille en largeur du Panel peut donc être adaptée pour être plus lisible.

## Warning sur la charge CPU
- le 4MS Metamodule a des ressources CPU limitées, donc prendre un soin particulier à ce que le code génère la charge CPU la plus faible possible
- si besoin de limiter la charge CPU, proposer des adaptations pour la réduire.

Est-ce que ces spécifications sont suffisantes, où faut-il fournir plus d'informations ?



################
## Prompt pour adapter le MAKE NOISE XPO
#####################################
## Objectif
Je suis développeur en C++, et je souhaite créer un module dans VCVRack 2, compatible avec le module hardware "4MS Metamodule", donc n'utiliser que des fonctions compatibles avec le "4MS metamodule".
Le module que je souhaite recréer est le module hardware XPO de la marque "Make Noise".

Je compte utiliser le plugin SDK MetaModule (metamodule-plugin-sdk, basé sur le SDK Rack)
Version du SDK VCV RACK : 2.6.6
Version du SDM Metamodule : 2.4.0

## Fonctionnalités souhaitées
Je te passe le le fichier xpo-manual.pdf qui contient les spéc fonctionnelles ainsi qu'une idée pour dessiner le Panel. 
Le chapitre "Overview" décrit le principe de fonctionnement

## Adaptations à faire sur le PANEL
- sur le panel, essayer de garder la même organisation et les mêmes positions relatives des knows, input et output, button,etc que l'original  
- pas besoin de dessiner des Screw
- dessiner des flèches pour montrer quel CV input agit sur quel paramètre
- adapter la taille du .SVG pour qu'il soit compatible avec VCV Rack 2
- le .SVG du panel devra être transformé en .PNG. Je sais le faire, mais garder en tête que le Module devra être lisible sur le metamodule (hauteur max 240). La taille en largeur du Panel peut donc être adaptée pour être plus lisible.

## Warning sur la charge CPU
- le 4MS Metamodule a des ressources CPU limitées, donc prendre un soin particulier à ce que le code génère la charge CPU la plus faible possible
- si besoin de limiter la charge CPU, proposer des adaptations pour la réduire.

Est-ce que ces spécifications sont suffisantes, où faut-il fournir plus d'informations ?

################
## Prompt pour adapter le MAKE NOISE XPAN
#####################################
## Objectif
Je suis développeur en C++, et je souhaite créer un module dans VCVRack 2, compatible avec le module hardware "4MS Metamodule", donc n'utiliser que des fonctions compatibles avec le "4MS metamodule".
Le module que je souhaite recréer est le module hardware X-PAN de la marque "Make Noise".
Appeler le module (et le .svg) "CROSS PAN"

Je compte utiliser le plugin SDK MetaModule (metamodule-plugin-sdk, basé sur le SDK Rack)
Version du SDK VCV RACK : 2.6.6
Version du SDM Metamodule : 2.4.0

## Fonctionnalités souhaitées
Je te passe le le fichier x-pan-manual.pdf qui contient les spéc fonctionnelles ainsi qu'une idée pour dessiner le Panel. 
Je te passe un fichier .svg pour s'inspirer des codes couleurs et typo.
Le chapitre "Introduction" décrit le principe de fonctionnement

## Adaptations à faire sur le PANEL
- sur le panel, essayer de garder la même organisation et les mêmes positions relatives des knows, input et output, button,etc que l'original  
- essayer de reproduite la partie graphique (textes, lettres), sauf la marque "Make Noise" en bas de panel
- pas besoin de dessiner des Screw
- adapter la taille du .SVG pour qu'il soit compatible avec VCV Rack 2
- le .SVG du panel devra être transformé en .PNG. Je sais le faire, mais garder en tête que le Module devra être lisible sur le metamodule (hauteur max 240). La taille en largeur du Panel peut donc être adaptée pour être plus lisible.

## Warning sur la charge CPU
- le 4MS Metamodule a des ressources CPU limitées, donc prendre un soin particulier à ce que le code génère la charge CPU la plus faible possible
- si besoin de limiter la charge CPU, proposer des adaptations pour la réduire.

Est-ce que ces spécifications sont suffisantes, où faut-il fournir plus d'informations ?


################
## Prompt pour adapter le MAKE NOISE WOGGLEBUG
#####################################
## Objectif
Je suis développeur en C++, et je souhaite créer un module dans VCVRack 2, compatible avec le module hardware "4MS Metamodule", donc n'utiliser que des fonctions compatibles avec le "4MS metamodule".
Le module que je souhaite recréer est le module hardware WOGGLEBUG de la marque "Make Noise".


Je compte utiliser le plugin SDK MetaModule (metamodule-plugin-sdk, basé sur le SDK Rack)
Version du SDK VCV RACK : 2.6.6
Version du SDM Metamodule : 2.4.0

## Fonctionnalités souhaitées
Je te passe le le fichier wogglebugmanual.pdf qui contient les spéc fonctionnelles ainsi qu'une idée pour dessiner le Panel. 
Je te passe un fichier .svg pour s'inspirer des codes couleurs et typo.
Le chapitre "Overview" décrit le principe de fonctionnement

## Adaptations à faire sur le PANEL
- sur le panel, essayer de garder la même organisation et les mêmes positions relatives des knows, input et output, button,etc que l'original  
- essayer de reproduite la partie graphique (textes, lettres), sauf la marque "Make Noise" en bas de panel
- essayer de garder la charte graphique du .svg passé en exemple, avec des sections de couleurs différentes (AUDIO en haut, CV au centre, CLK en bas)
- pas besoin de dessiner des Screw
- adapter la taille du .SVG pour qu'il soit compatible avec VCV Rack 2
- le .SVG du panel devra être transformé en .PNG. Je sais le faire, mais garder en tête que le Module devra être lisible sur le metamodule (hauteur max 240). La taille en largeur du Panel peut donc être adaptée pour être plus lisible.

## Warning sur la charge CPU
- le 4MS Metamodule a des ressources CPU limitées, donc prendre un soin particulier à ce que le code génère la charge CPU la plus faible possible
- si besoin de limiter la charge CPU, proposer des adaptations pour la réduire.

Est-ce que ces spécifications sont suffisantes, où faut-il fournir plus d'informations ?

################
## Prompt pour adapter le Vostok-HALO
#####################################
## Objectif
Je suis développeur en C++, et je souhaite créer un module dans VCVRack 2, compatible avec le module hardware "4MS Metamodule", donc n'utiliser que des fonctions compatibles avec le "4MS metamodule".
Le module que je souhaite recréer est le module hardware SIGMA de la marque "Vostok Instrument".
J'ai déjà un projet VCV Rack (plugin)

Je compte utiliser le plugin SDK MetaModule (metamodule-plugin-sdk, basé sur le SDK Rack)
Version du SDK VCV RACK : 2.6.6
Version du SDM Metamodule : 2.4.0

## Fonctionnalités souhaitées
Le manuel est disponible ici : https://www.vostokinstruments.com/sigma-user-manual
Le chapitre "introduction" décrit le principe de fonctionnement.
Je te passer un SVG en exemple et je souhaite garder la même charte graphique. Faire 2 sections (en haut pour les sorties simples, en bas pour toutes les sorties logiques)

## Adaptations à faire sur le PANEL
- La taille peut passer à 16HP voire plus si c'est nécessaire pour améliorer la lecture des infos.
- Je te passe un SVG en exemple et je souhaite garder la même charte graphique. Faire 2 sections (en haut pour les sorties simples, en bas pour toutes les sorties logiques)
- j'aime bien quand les outputs sont sur un fond clair comme dans le .svg fourni
- pas besoin de dessiner des Screw dans les 4 coins
- le module originale a une animation lumineuse des chiffres pour indiquer le niveau du LFO. Pas la peine de reprendre ça. 
- adapter la taille du .SVG pour qu'il soit compatible avec VCV Rack 2
- le .SVG du panel devra être transformé en .PNG. Je sais le faire, mais garder en tête que le Module devra être lisible sur le metamodule (hauteur max 240). La taille en largeur du Panel peut donc être adaptée pour être plus lisible.

## Warning sur la charge CPU
- le 4MS Metamodule a des ressources CPU limitées, donc prendre un soin particulier à ce que le code génère la charge CPU la plus faible possible
- si besoin de limiter la charge CPU, proposer des adaptations pour la réduire.

Est-ce que ces spécifications sont suffisantes, où faut-il fournir plus d'informations ?

###############
## Prompt pour adapter le MULTIWAVE
#####################################
## Objectif
Je suis développeur en C++, et je souhaite créer un module dans VCVRack 2, compatible avec le module hardware "4MS Metamodule", donc n'utiliser que des fonctions compatibles avec le "4MS metamodule".
Le module que je souhaite recréer est le module hardware MULTIWAVE de la marque "Make Noise".
Appeler le module (et le .svg) "MULTIWAVE"

J'ai déjà un projet plugin.
Je compte utiliser le plugin SDK MetaModule (metamodule-plugin-sdk, basé sur le SDK Rack)
Version du SDK VCV RACK : 2.6.6
Version du SDM Metamodule : 2.4.0


## Fonctionnalités souhaitées
Je te passe le le fichier multiwave-manual.pdf qui contient les spéc fonctionnelles ainsi qu'une idée pour dessiner le Panel. 
Je te passe un fichier .svg pour s'inspirer des codes couleurs et typo.
Le chapitre "Introduction" décrit le principe de fonctionnement

## Adaptations à faire sur le PANEL
- sur le panel, essayer de garder la même organisation et les mêmes positions relatives des knows, input et output, button,etc que l'original  
- pas besoin de dessiner des Screw
- garder dessinées les flèches entre les CV Input et le controle impacté
- garder les signes - et + autour des atténuateurs
- j'aime bien quand les outputs sont sur un fond clair comme dans le .svg fourni
- les boutons Mod Shape, Follow, Mode et Page 2 ont des retours visuels sur le module hardware, voir s'il est possible de proposer une adaptation pour que ces couleurs (ou équivalent) puissent être lisibles sur le Module quand il est chargé dans le MetaModule
- adapter la taille du .SVG pour qu'il soit compatible avec VCV Rack 2
- le .SVG du panel devra être transformé en .PNG. Je sais le faire, mais garder en tête que le Module devra être lisible sur le metamodule (hauteur max 240). La taille HP en largeur du Panel peut donc être adaptée pour être plus lisible.

## Warning sur la charge CPU
- le 4MS Metamodule a des ressources CPU limitées, donc prendre un soin particulier à ce que le code génère la charge CPU la plus faible possible
- si besoin de limiter la charge CPU, proposer des adaptations pour la réduire.

Est-ce que ces spécifications sont suffisantes, où faut-il fournir plus d'informations ?


#########
prochaine fois, préciser que j'ai déjà un projet plugin


###########
## Pour appliquer une charte graphique à un .SVG Existant
###########
je souhaite adapter un panel .SVG crée pour VCR Rack et qui doit rester compatible avec un affichage sur le metamodule.
Donc je souhaite modifier le fichier  QuadLogicLFO.svg pour lui appliquer la charte graphique (couleur et texte) du fichier X-PAN.svg.
Par exemple la section du bas, "LOGIC SECTION" pourrait être dans un cadre de couleur différente que la section du haut. Dans ce cas supprimer la ligne pointillé entre les 2 sections.