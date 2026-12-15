---
marp: true
theme: bomberparty
paginate: true
---

# Bomberparty 💣
## Projet LIFAPCD - Université Lyon 1

<br>

**Présenté par :** Racim DERRADJI & Abdurrahim AKSOY

---

# Concept et Gameplay 🎮

- **Objectif :** Survivre en arène et éliminer l'adversaire.
- **Modes :** Solo face à l'**IA** ou **Multijoueur local** à deux.
- **Joueur 1** : `Z, Q, S, D` et `Espace` (Bombe).
- **Joueur 2** : `Flèches` et `Entrée` (Bombe).
- **Système :** Gameplay tactique basé sur l'anticipation.

![bg right:48% 95%](capture_jeu.png)

---

# Économie & Atouts 🛒

- **Points :** **+50 pts** par élimination (les obstacles ne rapportent rien).
- **Boutique (100% visuelle) :** Personnalisation des **Skins** et effets d'**Explosions**.
- **Bonus :** Points de vie, portée des flammes, nombre de bombes max et bouclier.
- **Malus :** Inversion des touches, portée réduite et durée de mèche variable.
- **Logique de jeu :**
  - **Apparition :** Génération aléatoire d'objets sous les blocs détruits.
  - **Cumul :** Les effets de portée et de capacité de bombes sont cumulables.

---

# Gestion de Projet 📅

- **Durée :** 8 semaines (Mars - Avril).
- **Organisation :** Travail collaboratif régulier et branche unique GitLab.
- **Répartition :**
  - **Racim :** IA, Affichage SDL2 (images, audio, animations) et Menus.
  - **Abdurrahim :** Moteur de jeu, Collisions, Sauvegardes et Boutique.

<div style="text-align: center; margin-top: -10px;">

![w:850](diagramme_gantt.png)

</div>

---

# Architecture Logicielle (MVC) 🏗️

- **Modèle (`Jeu`, `MoteurJeu`) :** Logique interne et règles du jeu.
- **Vue (`JeuGraphique`) :** Gestion exclusive du rendu SDL2 et des sons.
- **Contrôleur (`Application`, `Evenement`) :** Gestion de la boucle et entrées.

---

# Modélisation Objet 🧩

- **Hiérarchie :** Structure basée sur une classe mère **Entite**.
- **Héritage :** Les classes `Joueur`, `Bombe` et `Bonus` en héritent.
- **Sécurité :** Encapsulation stricte des données vitales.
- **Modularité :** Facilité d'ajout de nouveaux éléments au plateau.

![bg right:60% 90%](diagramme_classes.png)

---

# Moteur Physique & Collisions 💥

- **Grille :** Déplacements rigoureux en **case par case**.
- **Collisions :** Validation de la case cible (Mur, Bombe, Libre) avant mouvement.
- **Précision :** Assure la stabilité de l'IA et l'alignement parfait des bombes.

---

# Système d'IA et Pathfinding 🧠

- **L'IA :** Implémentation de l'algorithme **A\*** (A-Star).
- **Calcul :** Recherche en temps réel du chemin optimal vers la cible.
- **Heuristique :** Utilisation de la distance de Manhattan.
- **Esquive :** Analyse prédictive des zones de danger des bombes.

---

# Défis Techniques & Solutions 🛠️

- **Simultanéité :** Passage à `SDL_GetKeyboardState` pour le multi-joueur.
- **Optimisation :** **Factorisation** du code de rendu pour les textures.
- **Rigueur MVC :** Isolation totale de la logique moteur de la Vue.

---

# Bilan & Améliorations 🚀

- **Défis :** Algorithme A* et stabilisation de la vitesse (DeltaTime).
- **Améliorations futures :**
  - **Technique :** Transition vers un déplacement fluide au pixel.
  - **Esthétique :** Graphismes **Pixel Art** animés et effets de particules.
  - **Fonctionnel :** Création d'un **Éditeur de cartes** (Level Design).

**Merci de votre attention ! Avez-vous des questions ?**
