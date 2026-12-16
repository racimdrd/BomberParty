/**
 * @file Entite.h
 * @brief Déclaration de la classe abstraite Entite, classe de base de tous les objets du jeu.
 */

#ifndef ENTITE_H
#define ENTITE_H

#include "Rectangle.h"
#include "Vecteur2D.h"

class MoteurJeu; 

/**
 * @class Entite
 * @brief Classe abstraite représentant n'importe quel élément physique du jeu.
 * * Les joueurs, les murs, les bombes et les bonus héritent tous de cette classe.
 * Elle gère la position, les dimensions, la hitbox et l'état de destruction.
 */
class Entite {
protected:
    Vecteur2D pos;          ///< Position de l'entité sur la carte (en pixels).
    Vecteur2D dim;          ///< Dimensions (largeur, hauteur) de l'entité.
    bool estDetruitFlag;    ///< Drapeau indiquant si l'entité doit être supprimée de la mémoire.

public:
    /**
     * @brief Constructeur de base d'une Entite.
     * @param position Vecteur2D représentant les coordonnées (x, y).
     * @param dimension Vecteur2D représentant la taille (largeur, hauteur).
     */
    Entite(Vecteur2D position, Vecteur2D dimension);

    /**
     * @brief Destructeur virtuel de l'Entite.
     */
    virtual ~Entite();

    /**
     * @brief Méthode virtuelle pure pour mettre à jour la logique de l'entité.
     * * Doit obligatoirement être redéfinie par les classes filles.
     */
    virtual void mettreAJour() = 0;
    virtual void mettreAJour(float deltaTime);
    
    /**
     * @brief Indique si l'entité bloque les déplacements physiques.
     * @return true si l'entité est solide (par défaut false).
     */
    virtual bool estSolide() const;

    /**
     * @brief Indique si l'entité peut être détruite par une explosion.
     * @return true si l'entité est cassable (par défaut false).
     */
    virtual bool estDestructible() const;

    /**
     * @brief Indique si l'entité arrête la propagation des flammes d'une explosion.
     * @return true si l'entité bloque le souffle (par défaut false).
     */
    virtual bool bloqueExplosion() const;

    /**
     * @brief Déclenche l'effet subi par l'entité lorsqu'elle est touchée par une explosion.
     */
    virtual void reagirExplosion(); 

    /**
     * @brief Récupère la coordonnée X de l'entité.
     * @return La position X en float.
     */
    float getX() const;

    /**
     * @brief Récupère la coordonnée Y de l'entité.
     * @return La position Y en float.
     */
    float getY() const;

    /**
     * @brief Marque l'entité comme étant détruite (prête à être nettoyée par le Moteur).
     */
    void detruire();

    /**
     * @brief Vérifie l'état de destruction de l'entité.
     * @return true si l'entité est marquée pour destruction, false sinon.
     */
    bool estDetruit() const;

    /**
     * @brief Génère et retourne la boîte de collision (Hitbox) de l'entité.
     * @return Un objet Rectangle correspondant à la position et aux dimensions actuelles.
     */
    virtual Rectangle getHitbox() const;
};

#endif