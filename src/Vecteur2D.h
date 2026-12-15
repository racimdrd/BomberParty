/**
 * @file Vecteur2D.h
 * @brief Déclaration de la classe Vecteur2D pour la géométrie.
 */
#ifndef VECTEUR2D_H
#define VECTEUR2D_H

/**
 * @class Vecteur2D
 * @brief Gère les positions, directions et dimensions en 2 dimensions.
 */
class Vecteur2D {
public: 
    float x; ///< Composante X.
    float y; ///< Composante Y.

    /**
     * @brief Constructeur par défaut (x=0, y=0).
     */
    Vecteur2D();

    /**
     * @brief Constructeur avec coordonnées.
     * @param coordX Valeur de X.
     * @param coordY Valeur de Y.
     */
    Vecteur2D(float coordX, float coordY);

    /**
     * @brief Additionne un autre vecteur à celui-ci (modifie l'instance courante).
     * @param v Le vecteur à ajouter.
     */
    void ajouter(const Vecteur2D& v);

    /**
     * @brief Multiplie le vecteur par un scalaire (modifie l'instance courante).
     * @param s Le facteur multiplicateur.
     */
    void multiplier(float s);

    /**
     * @brief Calcule la distance euclidienne entre ce vecteur et un autre.
     * @param v Le vecteur cible.
     * @return La distance en float.
     */
    float distance(const Vecteur2D& v) const;
};

#endif