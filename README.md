# Centre de recyclage intelligent

Application en C (interface GTK 3) pour gerer un centre de recyclage des dechets :
types de dechets, apports, operations de tri, file de traitement et statistiques.

> Les donnees sont gardees en memoire uniquement. La sauvegarde dans des fichiers
> est a ajouter par le groupe.

## Compilation et execution

Dependances (Installing GTK to render the GUI) :

    Ubuntu : sudo apt install build-essential pkg-config libgtk-3-dev
    / 
    windows : same as Unix if using WSL or 
    pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-make mingw-w64-x86_64-gtk3 mingw-w64-x86_64-pkg-config (using MSYS2)
    ---
    After installation, add the *\mingw64\bin directory to Window's PATH or use the MSYS2 Mingw64 terminal.

Commandes :

    mingw32-make         # compile
    mingw32-make run      # compile et execute
    <!-- make test     # teste le coeur metier (sans GTK)
    make clean -->

## Organisation du projet

    include/    en-tetes (.h)
    src/main.c  point d'entree GTK
    src/core/   logique metier, sans GTK
    src/ui/     interface GTK (un fichier par onglet)
    tests/      tests du coeur metier 

## Modules obligatoires

| Module                     | Structure de donnees        | Fichiers                    |
|----------------------------|-----------------------------|-----------------------------|
| Types de dechets           | liste chainee               | core/waste_type.c           |
| Apports et quantites       | liste chainee               | core/delivery.c             |
| Operations de tri          | liste chainee (historique)  | core/sorting.c              |
| File des lots a traiter    | file FIFO (liste chainee)   | core/treatment_queue.c      |
| Statistiques               | tableau dynamique calcule   | core/stats.c                |

Linked list : Type déchets.
Linked list : Apports.
Linked list : Déchets triées.
File : Déchets en attente de traitement (FIFO suivant date de tri).
Pile : Annulation des modification, suppression des type de déchets.  (à dévélopper)
Tableau : Statistique / Chaine de charactéres. 
Arbre binaire: ??

## Modules complementaires (a concevoir)

1. Gestion des capacites de stockage et alertes.
2. Gestion des apporteurs et tracabilite.

(Voir le rapport pour la description detaillee.)
