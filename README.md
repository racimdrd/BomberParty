# Bomberparty

[![Build and test](https://github.com/racimdrd/BomberParty/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/racimdrd/BomberParty/actions/workflows/ci.yml)

Bomberparty est un jeu d'arène local en C++17 et SDL2. Choisissez un thème et une carte, puis affrontez une à trois IA ou jouez en local à deux. Le jeu propose une vue graphique SDL et une version jouable dans le terminal.

## Captures

![Capture du jeu](doc/capture_jeu.png)


## Fonctionnalités

- Physique continue : déplacements sous-pasés, collisions et glissement le long des obstacles.
- Trois niveaux de difficulté pour l'IA.
- Trois cartes (`niveau1.txt` à `niveau3.txt`).
- Modes Classique et Avancé : choix de 1, 2 ou 3 IA, avec apparences et bombes distinctes.
- Matchs en une manche, Bo3 ou Bo5, avec score par combattant.
- Réactions en chaîne des bombes et mort subite avec blocs tombant en spirale.
- Statistiques de fin de match et records locaux persistants.
- Menu Paramètres : volume séparé de la musique et des effets sonores, ainsi que remappage des touches.
- Mode terminal, configuré par défaut avec la carte 1 et une manche.

## Prérequis

Il faut un compilateur C++17, GNU Make et SDL2 avec SDL2_image, SDL2_ttf et SDL2_mixer. La commande `sdl2-config` doit être disponible dans le `PATH`.

### macOS — Homebrew

```sh
brew install make sdl2 sdl2_image sdl2_ttf sdl2_mixer
export PATH="$(brew --prefix make)/libexec/gnubin:$PATH"
```

### Ubuntu / Debian

```sh
sudo apt update
sudo apt install build-essential make libsdl2-dev libsdl2-image-dev \
  libsdl2-ttf-dev libsdl2-mixer-dev
```

### Fedora

```sh
sudo dnf install gcc-c++ make SDL2-devel SDL2_image-devel \
  SDL2_ttf-devel SDL2_mixer-devel
```

## Compilation et tests

Depuis la racine du dépôt :

```sh
make clean
make
make test
```

Pour exécuter les tests avec AddressSanitizer et UndefinedBehaviorSanitizer :

```sh
make sanitize
```

Les exécutables sont générés dans `bin/` :

```sh
./bin/bomberparty       # Jeu graphique
./bin/bomberparty_txt   # Jeu terminal
```

Lancez les exécutables depuis la racine du dépôt : les cartes, sauvegardes et ressources sont chargées via des chemins relatifs à celle-ci.

## Contrôles par défaut

- **Joueur 1** : touches physiques `W/A/S/D` (affichées `Z/Q/S/D` sur un clavier AZERTY), `Espace` pour poser une bombe.
- **Joueur 2** : flèches directionnelles, `Entrée` pour poser une bombe.
- **Pause** : `Échap` ou `P`.
- **Quitter** : `X` ou fermeture de la fenêtre.
- **Terminal** : `Z/Q/S/D`, `Espace` pour poser une bombe, `X` pour quitter.
- **Menus** : souris. Les touches peuvent être remappées dans Paramètres.
