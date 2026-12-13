# Contexte

Je suis développeur en C++, et je souhaite créer un module dans VCVRack 2, compatible avec le module hardware "4MS Metamodule", donc n'utiliser que des fonctions compatibles avec le "4MS metamodule". Il supporte désormais les components Nanosvg, mais essayer de rester simple s'il y a besoin d'en créer.

Je compte utiliser le plugin SDK MetaModule (metamodule-plugin-sdk, basé sur le SDK Rack)
Version du SDK VCV RACK : 2.6.6
Version du SDM Metamodule : 2.4.0
Le code doit être compatible C++11 comme VCV Rack

# Principes généraux, résultats attendus
1. Générer des mélodies automatiquement, mais toujours musicales. C'est à dire pas des notes complétement au hasard. 
2. Générer des rythmes automatiquement, mais toujours musicaux. C'est à dire pas des rythmes complétement au hasard.
3. Les 2 combinés forment des phrases musicales. 
4. Un switch permet de définir si la phrase est regénérée immédiatement ou à la lecture de la prochaine boucle.
5. La longueur de la boucle est exprimée en mesures. 1 potentiomètre permet de définir le nb de mesures (1 à 8). Le nombre de mesures s'affiche dans un simple champs texte à côté du potentiomètre.
6. 1 entrée Input Tempo attend des trig qui définissent la valeur d'une noire (comme un métronome). Une LED (grosse) clignote à côté pour indiquer le tempo.

## Inspirations :  
- Il existe des instruments Kontakt de Native instruments (par exemple "Emotive Strings" ou "Action string") qui propose ce genre de choix parmi des mélodie et rythmes classique. C'est ce genre d'outil que je voudrais : générer des phrases automatiquement mais qui "sonnent bien".
- Une autre inspiration est le module eurorack "Melodicer" de la marque "Vermona"


# Fonctionnalités
- 3 boutons (avec 3 jack input associés) permettent de regénérer soit les notes (mélodie), soit le rythme, soit les 2.

## Définition de la mélodie à chaque génération 
    - 1 potentiomètre switch multiposition permet de choisir la Root Note. La valeur (sous la forme A, C#) s'affiche dans un simple champs texte à côté du switch. 
    - 1 potentiomètre permet de choisir la gamme parmi 24 proposées (parmi les gammes musicales les plus fréquentes, incluant des gammes typiques des pays de l'est et asiatique). Le nom de la gamme s'affiche dans un simple champs texte à côté du potentiomètre. 
    - 2 potentiomètres (avec CV et Attenateur associé) permettent de définir la plage (1 pour le min, 1 pour le max) de hauteur sur les notes peuvent être générés.
    - Les notes générées par la mélodie doivent être dans la tonalité et la gammes sélectionnées, et dans la plage de hauteur définie.
    - Eviter les "sauts" trop importants de hauteur entre 2 notes conjointes d'une même mesure.

## Action sur l'évolution de la mélodie :
    - 1 potentiomètre (0% à 100%) (avec CV et Attenateur associé) permet de définir la probabilité qu'une note de la mélodie évolue. Une note qui évolue respectent les règles donné plus haut dans "##Définition de la mélodie". Plus la probabilité augmente plus la mélodie évolue, mais quand on revient à 0% on doit retrouver la mélodie de départ.
     
## Définition du rythme à chaque génération 
    - les phrases généréés doivent un rythme "réaliste", basé sur des signatures rythmiques connues (noires, croches, doubles-croches, silence). Générer des phrases "par mesures" cohérentes, c'est-à-dire pas n'importe quoi au hasard. Se baser sur des rythmes connus dans la musique classique, musique de l'est.
    - Un swith général permet de définir si on veut une signature "de base" binaires ou ternaires.
    - 1 potentiomètre (0%-100%) permet de définir la probabilité que des mesures soient dans une signature différente de celle sélectionné. Par exemple si je choisit une signature "binaire", je peux augmenter le pourcentage de chance qu'une mesure soit généré en ternaire.
    - 1 potentiomètre (0%-100%) permet de définir la probabilité que des mesures conjointes aient des ryhtmes différents. A 0%, toutes les mesures ont le même rythme, jusqu'à 50% pas de trop grosses variations de ryhtmes entre 2 mesures conjointes, l'ensemble reste musical. Après 50% on peut rentrer dans l'expérimental
    - 1 potentiomètre permet de régler le Legato (comme sur le Vermona Melodicer)
        

## Action sur l'évolution su rythme :
    - 1 potentiomètre "skip note" (0% à 100%) (avec CV et Attenateur associé) permet de définir la probabilité qu'une note soit omise (silence). Plus la probabilité augmente plus de notes "disparaissent", mais quand on revient à 0% on doit retrouver le rythme de départ. Quand la probabilité augmente, commencer par "supprimer" les notes les moins "utiles" au rythme, pour qu'il reste musical.
    
## GENERAL
    les noms qui s'affichent dans les champs textes doivent être lisible sur le 4MS MetaModule.


Est-ce que ces spécifications sont cohérentes ? Peux-tu m'aider à les préciser sinon ?

