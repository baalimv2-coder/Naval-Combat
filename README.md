# Naval Combat

Jeu de combat naval en arène pour jusqu'à quatre joueurs, avec une simulation déterministe et un rendu PC en C++20/OpenGL.

## État du projet

Le dépôt contient le socle initial. Le prototype navale reprendra les principes du moteur beach-volley fourni dans la conversation : pas de simulation fixe, mathématiques déterministes, vent et traînée, rollback et rendu de l'eau.

## Compilation

Prérequis pour l'application PC : CMake 3.20 ou supérieur, un compilateur C++20, OpenGL 3.3 et GLFW3.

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

## Organisation prévue

- `include/naval/` et `src/` : simulation déterministe, environnement marin, navires, projectiles et débris.
- `pc/` : application OpenGL et interface de jeu.
- `tests/` : tests unitaires, déterminisme et rollback.

La branche `main` contient le socle d'initialisation. Le développement du prototype se fait sur une branche de travail dédiée.
