# Naval Combat

Prototype de jeu de combat naval en arène, écrit en C++20 avec un cœur de simulation indépendant du rendu PC OpenGL.

## Prototype actuel

- simulation à pas fixe de 240 Hz ;
- vent avec rafales, courants variables et houle procédurale ;
- quatre navires avec flottabilité, traînée hydrodynamique, roulis et recul des canons ;
- projectiles soumis à la gravité, au vent et à la traînée aérodynamique ;
- débris transportés par les courants et la houle ;
- événements de tir, impact et splash ;
- rendu OpenGL de la mer, des coques, des projectiles et des débris ;
- tests de rejeu déterministe et de physique.

La partie multijoueur en ligne et le rollback réseau ne sont pas encore implémentés. Le prototype PC contrôle un navire au clavier et trois autres navires sont pilotés par une IA simple. Le rejeu est vérifié sur une même build ; la certification du déterminisme entre compilateurs et systèmes reste à faire.

## Compilation

Prérequis pour l'application PC : CMake 3.20 ou supérieur, un compilateur C++20, OpenGL 2.1 et GLFW3.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Si OpenGL ou GLFW3 est absent, CMake compile le noyau et les tests sans l'application `naval_pc`.

Pour compiler uniquement le noyau et les tests :

```sh
cmake -S . -B build -DNAVAL_BUILD_PC=OFF
cmake --build build
ctest --test-dir build --output-on-failure
```

## Commandes PC

- `W` / `S` : avance ou marche arrière.
- `A` / `D` : barre de gouvernail.
- `Espace` : tir du canon.
- Flèches : orientation de la caméra.
- `+` / `-` : zoom.
- `Échap` : quitter.

## Organisation

- `include/naval/` et `src/` : mathématiques, environnement marin, simulation des navires, projectiles et débris.
- `pc/` : application OpenGL et commandes.
- `tests/` : test de fumée et tests de physique.

La branche `main` contient le socle d'initialisation. Le prototype est développé sur la branche `vibe/naval-combat-9d4915`.
