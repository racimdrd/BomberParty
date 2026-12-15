/**
 * @file Application.h
 * @brief Déclaration de la classe Application gérant la boucle principale du jeu.
 */

#ifndef APPLICATION_H
#define APPLICATION_H

#include <SDL2/SDL.h> // Nécessaire pour lire les événements SDL
#include "Jeu.h"
#include "JeuGraphique.h"
#include "Evenement.h"

/**
 * @class Application
 * @brief Classe principale qui orchestre le modèle (Jeu) et la vue (JeuGraphique).
 * * Cette classe contient la boucle de jeu principale, capte les événements 
 * matériels (clavier, souris) et gère le rythme d'exécution (framerate).
 */
class Application {
private:
    Jeu jeu;                 ///< L'instance du Modèle contenant les règles et la logique.
    JeuGraphique affichage;  ///< L'instance de la Vue gérant le rendu visuel et sonore.

    Uint32 timerDeplacementJ1; ///< Chronomètre pour réguler la vitesse de déplacement du Joueur 1.
    Uint32 timerDeplacementJ2; ///< Chronomètre pour réguler la vitesse de déplacement du Joueur 2.

    /**
     * @brief Lit les événements (clavier/souris) via SDL et remplit la structure Evenement.
     * @param ev Référence vers l'objet Evenement qui sera mis à jour avec les touches pressées.
     */
    void lireEntrees(Evenement& ev);

public:
    /**
     * @brief Constructeur par défaut de l'Application.
     */
    Application();

    /**
     * @brief Destructeur de l'Application.
     */
    ~Application();

    /**
     * @brief Lance la boucle de jeu principale (update, dessin, gestion du temps).
     * * Cette méthode tourne en continu jusqu'à ce que le joueur quitte le jeu.
     */
    void executer();
};

#endif