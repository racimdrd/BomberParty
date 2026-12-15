/**
 * @file JeuModeTexte.h
 * @brief Déclaration de la classe JeuModeTexte pour l'affichage en console (Debug).
 */

#ifndef JEU_MODE_TEXTE_H
#define JEU_MODE_TEXTE_H

class MoteurJeu;
class Evenement; 

/**
 * @class JeuModeTexte
 * @brief Vue alternative permettant de jouer et de déboguer le jeu dans un terminal.
 * * Affiche la grille sous forme de caractères ASCII et capte les entrées standards (cin).
 */
class JeuModeTexte {
private:
    const MoteurJeu* moteur; ///< Pointeur constant vers le moteur contenant la logique du jeu.

public:
    /**
     * @brief Constructeur de la Vue console.
     * @param m Pointeur vers le MoteurJeu existant.
     */
    JeuModeTexte(const MoteurJeu* m);

    /**
     * @brief Dessine la grille actuelle du jeu avec des caractères dans la console.
     */
    void afficherConsole();

    /**
     * @brief Demande au joueur de taper une lettre (Z, Q, S, D, Espace) et met à jour l'événement.
     * @param ev La structure Evenement qui sera modifiée par l'entrée clavier.
     */
    void lireEntreesClavier(Evenement& ev); 
};

#endif