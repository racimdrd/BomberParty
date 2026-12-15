/**
 * @file Rectangle.h
 * @brief Déclaration de la classe Rectangle pour la gestion des collisions.
 */
#ifndef _RECTANGLE_H
#define _RECTANGLE_H

#include "Vecteur2D.h"

/**
 * @class Rectangle
 * @brief Représente une zone de collision (Hitbox) rectangulaire.
 */
class Rectangle {
public:
    float x; ///< Coordonnée X du coin supérieur gauche.
    float y; ///< Coordonnée Y du coin supérieur gauche.
    float w; ///< Largeur du rectangle.
    float h; ///< Hauteur du rectangle.

    /**
     * @brief Constructeur par défaut (initialise à 0).
     */
    Rectangle();

    /**
     * @brief Constructeur avec paramètres.
     * @param x Coordonnée X.
     * @param y Coordonnée Y.
     * @param w Largeur.
     * @param h Hauteur.
     */
    Rectangle(float x, float y, float w, float h);

    /**
     * @brief Vérifie si un point précis se trouve à l'intérieur du rectangle.
     * @param p Le Vecteur2D représentant le point.
     * @return true si le point est dedans, false sinon.
     */
    bool contientPoint(const Vecteur2D &p) const;

    /**
     * @brief Vérifie si ce rectangle chevauche un autre rectangle (AABB).
     * @param r Le rectangle avec lequel tester la collision.
     * @return true s'il y a intersection (collision), false sinon.
     */
    bool intersecte(const Rectangle &r) const;
};

#endif