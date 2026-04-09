# Mini-projet C Desktop - Snake

Application desktop en C (C11) avec Raylib.

## Objectifs pedagogiques

- Utiliser le langage C de maniere structuree
- Manipuler la memoire manuellement (allocation/liberation)
- Implementer la logique de jeu en temps reel
- Produire un rendu graphique interactif desktop

## Fonctionnalites

- Deplacement du serpent au clavier (fleches ou WASD)
- Nourriture aleatoire sur la grille
- Collision mur/corps avec game over
- Score + meilleur score de la session
- Pause/reprise et reset rapide
- Vitesse ajustable avec + et -

## Structure du projet

- src/main.c: boucle principale
- src/app.c, src/app.h: etat du jeu et logique Snake
- src/grid.c, src/grid.h: utilitaires de grille
- src/algorithms.c, src/algorithms.h: gestion des directions
- src/input.c, src/input.h: controles clavier
- src/render.c, src/render.h: rendu Raylib
- src/timer.c, src/timer.h: utilitaire temps

## Prerequis

- GCC (MinGW-w64)
- Raylib compilee dans C:\raylib\src

## Compilation (Windows / PowerShell)

1. Aller dans le dossier du projet:

   cd "C:\Users\HP\Downloads\prog C\mini-projet-c"

2. Compiler:

   .\build.ps1

3. Executer:

   .\snake.exe

## Compilation manuelle

gcc -std=c11 -O2 -Wall -Wextra src/main.c src/app.c src/grid.c src/algorithms.c src/input.c src/render.c src/timer.c -o snake.exe -I"C:\raylib\src" -L"C:\raylib\src" -lraylib -lopengl32 -lgdi32 -lwinmm

## Commandes dans l'application

- Fleches ou WASD: deplacer le serpent
- Espace: pause/reprise
- R: recommencer la partie
- + / -: ajuster la vitesse

## Conformite TP

- Langage: C uniquement (C11)
- Type: application desktop
- Bibliotheque graphique: Raylib
- Code structure en modules
- Gestion memoire explicite (malloc/free)
- README present avec compilation/execution
