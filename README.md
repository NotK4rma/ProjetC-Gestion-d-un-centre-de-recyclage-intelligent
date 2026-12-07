# Centre de recyclage intelligent

Application en C (interface GTK 3) pour gérer un centre de recyclage intélligent des dechets.
**Projet réaliser par**:
- **Taha Yassine Lamouchi**
- **Amr Kboubi**
- **Adib Mekni**
- **Classe: II1A**



## Compilation et execution

Dependances (Installation du GTK pour le GUI) :

    Ubuntu : sudo apt install build-essential pkg-config libgtk-3-dev
    / 
    windows : Identique à Unix si vous utilisez WSL 
    ou 
    pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-make mingw-w64-x86_64-gtk3 mingw-w64-x86_64-pkg-config (using MSYS2)
    After installation, add the *\mingw64\bin directory to Window's PATH or use the MSYS2 Mingw64 terminal.

Commandes :

    mingw32-make          compiler le code
    mingw32-make run      compiler et executer
    mingw32-make clean    Effacer les fichier .o et .exe existant

## Organisation du projet

    include/        en-tetes (header files / fichiers .h)
    files/          Fichiers .txt enregistrant les données
    src/main.c      point d'entree GTK
    src/core/       logique metier, sans GTK
    src/ui/         interface GTK 

## Modules obligatoires

Les modules obligatoires implémenté sont: 
- Gestion de types de déchets: l'ajout, la suppression et la mise à jour d'un type de déchet. Les types de déchets sont enregistrés dans une liste chainée de strcuture Wastetype, la structure de données liste chainée a été choisit puisque le nombre de type de déchets est inconnue et il n'y a pas d'ordre d'entré/sortie qu'on doit suivre pour ce type.
- Gestion des apports: Ajout et suppression des apport contenant un poids, une date d'apport et un type de déchets et un fournisseur déja existant. La structure données utilisé est une liste chainé puisque le nombre de type d'apport est inconnue et il n'y a pas d'ordre d'entré/sortie qu'on doit suivre pour ce type.
- Gestion de tri: Trier un apport en spécifiant la date et la quantité (poids) préservé et refusé aprés le tri. La structure données utilisé est une liste chainé puisque le nombre de type d'apport est inconnue et il n'y a pas d'ordre d'entré/sortie qu'on doit suivre pour ce type. Au cours de tri, on simule un environnement de travaille réel ou chaque opération de trie prends un temps réciproque à son poids. Il y'a ainsi un nombre de machines bien déterminer disponible et donc un nombre de tri simultanée qu'on ne peut pas dépasser. Les machines sont représenter par un tableaux de structure machine, chacune contenant les informations concernant l'opération de tri (id apport, % progress, poids, etc). Le progress de chaque opération de trie est repésenté par une barre de progression. Une opération de trie peut être arrêté/annulé avant qu'elle se termine.
- Gestion de la file des lots en attente de traitement: le traitement des lots triés en utilisant une structure file(utlisant des pointeur) puisque le nombre de lots est inconnue et le traitement des lots suit le principe de FIFO.
- Affichage des Statistique de centre: Affiche des différent statistique concernat le centre de recyclage comme le poids totale de déchets recue, poids refusé, poids en attente de traitement, taux de traitement, etc. Affiche aussi les statistique de chaque type de déchets en utilisant en tableau puisque le nombre de type de déchet à chaque instant est connues/calculable.    


## Modules complementaires 

### Gestion des fournisseur

Les modules obligatoires gèrent les apports et les quantités collectées, mais ne structurent pas de manière dédiée l'annuaire et le suivi des fournisseurs. Ce module permet la traçabilité et gestion des sources : identifier rapidement l'origine d'un apport en cas de lot contaminé, non conforme ou dangereux, et vérifier l'historique ou la fiabilité d'un fournisseur.  Ainsi que l'ajout, suppresion et modification d'un fournisseur.\
La structure de données utilisée pour ce module est un arbre binaire. Ce choix est justifié par le nombre inconnu des fournisseur ainsi que le grand et divers nombre de fournisseur dans un cas réel. Une BST permet des opération recherche, insertion, mise à jour et suppression efficaces.



### Pile de retour / Annulation (Undo Stack)

Dans un environnement opérationnel où des opérateurs saisissent des apports, valident des opérations de tri, font avancer des lots dans la file de traitement ou modifient des paramètres, une erreur de saisie ou de manipulation peut survenir à tout moment. Ce module est essentiel pour :

Sécuriser les opérations critiques : permettre d'annuler rapidement une action récente (par exemple, une modification erroné d'un type de déchets, un mauvais classement de lot ou une suppression accidentelle) sans corrompre l'état global du centre.\
La structure pile a été choisit pour ce module est une pile. l'annulation (Undo) consiste par définition à revenir sur la toute dernière action effectuée avant celles qui l'ont précédée. La pile modélise exactement ce comportement chronologique inversé grace à sont principe LIFO.

### Enregistrement / Chargement des données
Couramment, les données entrées sont volatiles et vivent dans la mémoire RAM. elles disparaissent à la fermeture du programme ou en cas de coupure de courant. Pour un centre de recyclage réel, ce module d'enregistrement et de chargement des données est indispensable pour assurer la continuité de l'activité et l'archivage des données.

