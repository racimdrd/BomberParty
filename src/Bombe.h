/**
 * @file Bombe.h
 * @brief Déclaration de la classe Bombe représentant un explosif posé par un joueur.
 */

#ifndef BOMBE_H
#define BOMBE_H

#include "Entite.h"

class MoteurJeu;
class JoueurHumain;

/**
 * @class Bombe
 * @brief Entité représentant une bombe qui explose après un certain délai.
 * * La bombe hérite d'Entite. Elle gère son propre chronomètre et propage 
 * une flamme en croix lors de son explosion, détruisant certains obstacles.
 */
class Bombe : public Entite {
private:
    float timer;            ///< Temps restant en secondes avant l'explosion.
    int rayon;              ///< Portée de l'explosion en nombre de cases.
    int idPoseur;           ///< Identifiant du joueur, stable après sa suppression.
    int idSpriteBombe;
    bool sonJoue = false;   ///< Sécurité pour garantir que le son d'explosion n'est joué qu'une fois.
    bool reactionChainee = false;
    bool explosionAnnulee = false;

    /**
     * @brief Traite l'explosion sur une case spécifique (détruit murs, blesse entités).
     * @param rectTest Le rectangle de collision de la case à analyser.
     * @param moteur Pointeur vers le moteur du jeu pour accéder aux autres entités.
     * @return true si l'explosion rencontre un obstacle bloquant la flamme, false sinon.
     */
    bool traiterCaseExplosion(Rectangle rectTest, MoteurJeu* moteur);

public:
    /**
     * @brief Constructeur d'une Bombe.
     * @param position Vecteur2D représentant la position (x, y) de la bombe.
     * @param dimension Vecteur2D représentant la taille de la hitbox de la bombe.
     * @param temps Temps initial avant explosion (en secondes).
     * @param r Rayon de l'explosion (en nombre de cases).
     * @param p Pointeur vers le JoueurHumain qui pose cette bombe.
     * @param idProprietaire Identifiant explicite du poseur, notamment pour une IA.
     * @param idSprite Identifiant du sprite de bombe conservé après suppression du poseur.
     */
    Bombe(Vecteur2D position, Vecteur2D dimension, float temps, int r,
          JoueurHumain* p, int idProprietaire = -1, int idSprite = -1);
    
    /**
     * @brief Met à jour le chronomètre de la bombe à 60 images/s.
     */
    void mettreAJour() override;
    void mettreAJour(float deltaTime) override;

    /**
     * @brief Déclenche l'explosion de la bombe et la propagation de ses flammes.
     * @param moteur Pointeur vers le moteur de jeu.
     */
    void exploser(MoteurJeu* moteur);
    void reagirExplosion() override;
    void detruireSansExplosion();
    bool doitExploser() const { return !explosionAnnulee; }
    
    /**
     * @brief Récupère le temps restant avant l'explosion.
     * @return Le temps restant en float.
     */
    float getTimer() const { return timer; }

    /**
     * @brief Calcule la distance parcourue par la flamme dans une direction donnée.
     * @param dirX Direction de la flamme sur l'axe X (-1, 0, 1).
     * @param dirY Direction de la flamme sur l'axe Y (-1, 0, 1).
     * @param moteur Référence constante au moteur de jeu.
     * @return Le nombre de cases traversées par la flamme avant d'être bloquée par un mur.
     */
    int getFlamme(int dirX, int dirY, const MoteurJeu& moteur) const;

    /**
     * @brief Récupère le rayon d'explosion de la bombe.
     * @return Le rayon en entier.
     */
    int getRayon() const { return rayon; }

    /**
     * @brief Récupère l'identifiant stable du combattant qui a posé cette bombe.
     */
    int getIdProprietaire() const { return idPoseur; }
    int getIdSpriteBombe() const { return idSpriteBombe; }

    /**
     * @brief Indique si la bombe bloque les déplacements (collision).
     * @return true, car la bombe est solide.
     */
    bool estSolide() const override { return true; }

    /**
     * @brief Vérifie si le son d'explosion a déjà été lancé pour cette bombe.
     * @return true si le son a été joué, false sinon.
     */
    bool getSonJoue() const { return sonJoue; }

    /**
     * @brief Verrouille la variable audio pour empêcher la répétition du son.
     */
    void marquerSonJoue() { sonJoue = true; }
};

#endif