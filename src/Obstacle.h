/**
 * @file Obstacle.h
 * @brief Déclaration de la classe Obstacle, représentant les murs (destructibles ou non).
 */

#ifndef OBSTACLE_H
#define OBSTACLE_H
#include "Entite.h"

/**
 * @class Obstacle
 * @brief Entité physique fixe bloquant le passage.
 * * Un obstacle peut être incassable (bordure de carte, blocs durs) 
 * ou destructible (caisses en bois pouvant libérer des bonus).
 */
class Obstacle : public Entite {
private:
    bool destructible; ///< true si l'obstacle peut être détruit par une bombe, false sinon.
    bool bonusPossible = true;

public:
    /**
     * @brief Constructeur d'un Obstacle.
     * @param pos Position X/Y sur la carte.
     * @param dim Dimensions de la hitbox.
     * @param dest Booléen définissant si le mur est cassable (true) ou incassable (false).
     */
    Obstacle(Vecteur2D pos, Vecteur2D dim, bool dest);

    /**
     * @brief Mise à jour de l'obstacle (généralement inactif car c'est un objet fixe).
     */
    void mettreAJour() override; 
    
    /**
     * @brief Indique si l'obstacle bloque les déplacements.
     * @return Toujours true pour un obstacle.
     */
    bool estSolide() const override;

    /**
     * @brief Indique si l'obstacle bloque la propagation des flammes d'une bombe.
     * @return Toujours true (même destructible, un mur arrête le souffle de l'explosion).
     */
    bool bloqueExplosion() const override;

    /**
     * @brief Indique la nature de l'obstacle.
     * @return true si c'est une caisse en bois, false si c'est un bloc de métal/pierre.
     */
    bool estDestructible() const override;
    
    /**
     * @brief Réaction de l'obstacle face à une explosion.
     * * S'il est destructible, il se marque comme `estDetruitFlag = true`.
     */
    void reagirExplosion() override;
    void detruireSansBonus();
    bool peutGenererBonus() const { return bonusPossible; }
};

#endif