# Bomberparty 💣

**Projet LIFAPCD - Université Lyon 1**

![Aperçu du jeu Bomberparty](doc/capture_jeu.png)

## 👥 Informations Factuelles
- **Étudiant 1** : Racim DERRADJI - n° 12300632
- **Étudiant 2** : Abdurrahim AKSOY - n° 2311960

---

## 📂 Organisation de l'archive

L'archive du projet est structurée de la manière suivante :

- **`/src`** : Contient l'intégralité du code source (`.cpp` et `.h`).
- **`/data`** : Contient tous les assets (images, musiques, sons, polices TTF, thèmes).
- **`/doc`** : Contient la documentation et les visuels :
  - `capture_jeu.png` : Capture d'écran du jeu.
  - `diagramme_classes.png` : Le diagramme UML.
  - `diagramme_gantt.png` : Le planning du projet.
  - `presentation.pptx` : Le support de soutenance.
- **`Doxyfile`** : Configuration permettant de générer la documentation Doxygen (`doxygen`).
- **`/bin`** : Répertoire de destination de l'exécutable.
- **`Makefile`** : Règles de compilation.
- **`README.md`** : Ce manuel d'utilisation.

---

## 🚀 Manuel d'utilisation

### 1. Dépendances et Prérequis
Les bibliothèques SDL2 doivent être installées.

**Sous Fedora (Système de développement) :**
```
sudo dnf install SDL2-devel SDL2_image-devel SDL2_ttf-devel SDL2_mixer-devel

```
**Sous Ubuntu/Debian :**
```
sudo apt-get install libsdl2-dev libsdl2-image-dev libsdl2-ttf-dev libsdl2-mixer-dev
```
**Sous macOS (via Homebrew) :**
```bash
brew install sdl2 sdl2_image sdl2_ttf sdl2_mixer
```
### Commandes de Compilation et d'Exécution
Placez-vous à la racine du projet dans un terminal :

* Pour compiler le projet :
```
make
```
* Pour compiler et exécuter les tests :
```
make test
```
* Pour lancer le jeu (Mode graphique SDL2) :
```
./bin/bomberparty
```
* Pour nettoyer les fichiers objets (.o) et l'exécutable :
```
make clean
```

---

## 🎮 Règles du Jeu et Contrôles
Le but est de survivre en posant des bombes pour détruire les obstacles et éliminer les adversaires.

### Contrôles
* **Joueur 1** : Déplacement `Z, Q, S, D` | Bombe `Espace`.
* **Joueur 2** : Déplacement `Flèches` | Bombe `Entrée`.
* **Souris** : Utilisée pour naviguer dans les menus.
* **Pause** : Touche `Échap` ou `P`.
* **Quitter** : Touche `X` ou fermeture de la fenêtre.
* **Paramètres** : Le menu principal permet de régler séparément musique et effets sonores, leur volume, et les touches de chaque joueur. La configuration est enregistrée dans `data/sauvegardes/config.txt`.
* **Cartes et formats** : Après le choix du thème, sélectionnez un niveau (`niveau1.txt` à `niveau3.txt`) et un format (`1 manche`, `Bo3` ou `Bo5`). Une égalité relance la manche sans modifier le score. Le mode terminal utilise le niveau 1 et une manche par défaut.
* **Nombre d'IA** : En modes classique et avancé, choisissez `1 IA` (duel), `2 IA` (3 combattants) ou `3 IA` (4 combattants). Toutes les IA utilisent la difficulté sélectionnée; le dernier survivant gagne la manche et une élimination simultanée la fait rejouer.

---

## ✨ Liste des Fonctionnalités Implémentées

* **Architecture MVC** : Séparation stricte entre la logique (`MoteurJeu`), les données (`Entite`) et l'affichage (`JeuGraphique`).
* **Moteur Physique** : Gestion des collisions rectangulaires (Hitboxes) et des déplacements fluides entre les obstacles.
* **Système d'IA (A*)** : Intelligence Artificielle capable de traquer un adversaire via le chemin le plus court et d'esquiver les explosions de bombes.
* **Menus Interactifs** : Navigation complète à la souris entre le menu principal, la boutique et l'écran de fin.
* **Boutique & Persistance** : Achat de cosmétiques avec des crédits gagnés en jeu. Sauvegarde et chargement automatique du profil via des fichiers textes.
* **Gestion Audio (SDL_mixer)** : Musiques d'ambiance et bruitages réactifs aux actions du joueur (explosions, clics, achats).
* **Animations** : Utilisation de Sprite Sheets pour animer la marche des personnages et la pulsation des bombes.
