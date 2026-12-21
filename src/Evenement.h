/**
 * @file Evenement.h
 * @brief Déclaration de la structure Evenement gérant les entrées matérielles.
 */

#ifndef EVENEMENT_H
#define EVENEMENT_H

#include <SDL2/SDL.h>

/**
 * @struct Evenement
 * @brief Structure de données contenant l'état instantané des contrôles du jeu.
 * * Elle est mise à jour par l'Application via SDL, puis lue par le MoteurJeu 
 * pour déplacer les joueurs et interagir avec les menus.
 */
struct Evenement {
    float deltaTime;        ///< Temps écoulé depuis la mise à jour précédente, en secondes.
    bool quitter;           ///< true si le joueur a demandé à fermer la fenêtre (croix rouge ou X).
    bool pause;             ///< true si le joueur a appuyé sur la touche Pause.
    bool actionValider;     ///< true si la touche de validation (ex: Entrée) est pressée.
    int sourisX;            ///< Position X actuelle du curseur de la souris.
    int sourisY;            ///< Position Y actuelle du curseur de la souris.
    bool clicSouris;        ///< true si un clic gauche a été effectué.
    bool sourisGaucheMaintenue; ///< true tant que le bouton gauche est maintenu.
    bool nouvelleTouche;    ///< true si une touche a été pressée sans répétition.
    SDL_Scancode touchePressee; ///< Touche pressée, utilisée notamment pour le remappage.

    // Joueur 1
    bool j1_Haut;           ///< true si la touche Haut du Joueur 1 (ex: Z) est maintenue.
    bool j1_Bas;            ///< true si la touche Bas du Joueur 1 (ex: S) est maintenue.
    bool j1_Gauche;         ///< true si la touche Gauche du Joueur 1 (ex: Q) est maintenue.
    bool j1_Droite;         ///< true si la touche Droite du Joueur 1 (ex: D) est maintenue.
    bool j1_Bombe;          ///< true si la touche d'action du Joueur 1 (ex: Espace) a été pressée.

    // Joueur 2
    bool j2_Haut;           ///< true si la touche Haut du Joueur 2 (ex: Flèche Haut) est maintenue.
    bool j2_Bas;            ///< true si la touche Bas du Joueur 2 (ex: Flèche Bas) est maintenue.
    bool j2_Gauche;         ///< true si la touche Gauche du Joueur 2 (ex: Flèche Gauche) est maintenue.
    bool j2_Droite;         ///< true si la touche Droite du Joueur 2 (ex: Flèche Droite) est maintenue.
    bool j2_Bombe;          ///< true si la touche d'action du Joueur 2 (ex: Entrée) a été pressée.

    /**
     * @brief Constructeur par défaut initialisant les entrées et le pas de temps.
     */
    Evenement(); 

    /**
     * @brief Remet à zéro toutes les touches et états de la souris.
     */
    void reinitialiser(); 
};

#endif