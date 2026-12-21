/**
 * @file Personnage.h
 * @brief Déclaration de la classe de base Personnage (pour IA et Joueurs Humains).
 */

#ifndef PERSONNAGE_H
#define PERSONNAGE_H

#include "Entite.h"
#include "Vecteur2D.h"

/**
 * @class Personnage
 * @brief Entité mobile et vivante du jeu.
 * * Classe mère gérant la vie, l'inventaire (bombes, bouclier), 
 * l'orientation (regard) et les déplacements physiques.
 */
class Personnage : public Entite {
protected:
    Vecteur2D direction;        ///< Vecteur de mouvement actuel (ex: {1, 0} pour la droite).
    int regard;                 ///< Direction du regard pour l'animation (0=Bas, 1=Haut, 2=Droite, 3=Gauche).
    float vitesse;              ///< Vitesse de déplacement en unités logiques par seconde.
    bool estVivant;             ///< État de vie (true = vivant, false = mort).
    
    int nbBombesMax;            ///< Nombre maximum de bombes que le personnage peut poser simultanément.
    int porteeBombe;            ///< Rayon des flammes des bombes posées par ce personnage.
    int pointsDeVie;            ///< Nombre de cœurs (PV) restants.
    float tempsExplosion;       ///< Temps avant l'explosion des bombes posées.
    
    bool bouclier;              ///< true si le personnage est protégé contre la prochaine explosion.
    bool controlesInverses;     ///< true si le malus de confusion directionnelle est actif.
    bool malusPerteBombes;      ///< true si le malus empêchant de poser des bombes est actif.
    bool malusActif;            ///< Indique qu'un malus visuel est en cours.
    int identifiantSkin = 0;
    int identifiantBombe = 0;

public:
    /**
     * @brief Constructeur de base d'un Personnage.
     * @param position Position de départ.
     * @param dimension Taille de la hitbox.
     * @param vit Vitesse de base en unités logiques par seconde.
     */
    Personnage(Vecteur2D position, Vecteur2D dimension, float vit);
    virtual ~Personnage() = default;

    /**
     * @brief Change la direction de déplacement du personnage.
     * @param dx Valeur sur l'axe X (-1, 0, 1).
     * @param dy Valeur sur l'axe Y (-1, 0, 1).
     */
    void setDirection(float dx, float dy);

    /**
     * @brief Déplace le personnage selon sa vitesse et un pas de temps en secondes.
     * @param dt Temps écoulé, en secondes.
     */
    void deplacer(float dt);
    void ajusterPosition(float dx, float dy);
    Rectangle getHitbox() const override;
    float getVitesse() const { return vitesse; }

    int getRegard() const { return regard; }
    
    bool getEstVivant() const;
    void tuer();
    virtual void mettreAJour() override;

    virtual void appliquerBonus(int typeBonus);
    int getPointsDeVie() const;
    void prendreDegats(int degats);
    int getNbBombesMax() const;
    int getPorteeBombe() const;
    int getIdentifiantSkin() const { return identifiantSkin; }
    int getIdentifiantBombe() const { return identifiantBombe; }
    void definirIdentifiantsVisuels(int skin, int bombe) {
        identifiantSkin = skin;
        identifiantBombe = bombe;
    }
    void setBouclierActif(bool etat); 
    float getTempsExplosion() const;
    bool aBouclier() const;
    bool aMalusActif() const;
    bool aControlesInverses() const;
    bool aMalusPerteBombes() const;
    
    /**
     * @brief Indique que le personnage bloque le déplacement des autres.
     * @return Toujours true.
     */
    bool estSolide() const override { return true; }

    float getDirectionX() const { return direction.x; }
    float getDirectionY() const { return direction.y; }
};

#endif