/**
 * @file Bonus.h
 * @brief Déclaration de la classe Bonus représentant un objet ramassable.
 */

#ifndef BONUS_H
#define BONUS_H

#include "Entite.h"

/**
 * @class Bonus
 * @brief Entité représentant un bonus ou malus sur la carte.
 * * Les bonus apparaissent souvent après la destruction d'un mur. 
 * Les joueurs peuvent marcher dessus pour déclencher des effets.
 */
class Bonus : public Entite {
private:
    int typeBonus; ///< Identifiant de l'effet (ex: 1 = Vie, 2 = Bombe++, etc.).

public:
    /**
     * @brief Constructeur d'un Bonus.
     * @param position Vecteur2D représentant la position d'apparition.
     * @param dimension Vecteur2D représentant la taille de la hitbox.
     * @param type L'identifiant entier déterminant l'effet du bonus.
     */
    Bonus(Vecteur2D position, Vecteur2D dimension, int type);
    
    /**
     * @brief Récupère l'identifiant du type de ce bonus.
     * @return L'entier représentant le type.
     */
    int getType() const;
    
    /**
     * @brief Met à jour l'entité bonus.
     */
    void mettreAJour() override;
};

#endif