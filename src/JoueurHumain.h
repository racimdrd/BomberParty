/**
 * @file JoueurHumain.h
 * @brief Déclaration de la classe JoueurHumain, représentant un personnage contrôlé par un utilisateur.
 */

#ifndef JOUEURHUMAIN_H
#define JOUEURHUMAIN_H

#include "Personnage.h"
#include "Evenement.h"

class MoteurJeu; 

/**
 * @class JoueurHumain
 * @brief Classe gérant un joueur physique (Humain).
 * * Cette classe écoute les touches du clavier (via Evenement), applique 
 * les bonus/malus ramassés, et gère la pose des bombes.
 */
class JoueurHumain : public Personnage {
private:
    int idJoueur;               ///< Identifiant du joueur (1 pour J1, 2 pour J2).
    float timerMalus = 0.0f;    ///< Chronomètre gérant la durée d'un malus temporaire.

    /**
     * @brief Compte le nombre de bombes actuellement posées par ce joueur sur la carte.
     * @param moteur Pointeur vers le moteur de jeu pour scruter les entités.
     * @return Le nombre de bombes actives appartenant à ce joueur.
     */
    int compterBombesActives(MoteurJeu* moteur) const;

public:
    /**
     * @brief Constructeur du JoueurHumain.
     * @param position Vecteur2D de la position de départ.
     * @param dimension Vecteur2D de la taille de la hitbox.
     * @param vit Vitesse de déplacement.
     * @param id L'identifiant (1 ou 2) pour mapper les bonnes touches du clavier.
     */
    JoueurHumain(Vecteur2D position, Vecteur2D dimension, float vit, int id);
    
    /**
     * @brief Récupère l'identifiant du joueur.
     * @return 1 ou 2.
     */
    int getIdJoueur() const { return idJoueur; };
    
    /**
     * @brief Applique l'effet d'un bonus ou d'un malus au joueur.
     * @param type L'identifiant entier du bonus ramassé (ex: 1=Vie, 5=Rapide...).
     */
    void appliquerBonus(int type) override;

    /**
     * @brief Met à jour le joueur (physique de base + décompte du temps des malus).
     */
    void mettreAJour() override; 
    
    /**
     * @brief Lit les entrées du clavier et définit la direction du joueur.
     * @param ev La structure Evenement contenant l'état des touches.
     */
    void gererTouches(const Evenement& ev); 

    /**
     * @brief Tente de poser une bombe à l'emplacement actuel du joueur.
     * * Vérifie si le joueur n'a pas dépassé son quota de bombes simultanées.
     * @param moteur Pointeur vers le moteur de jeu pour y injecter la nouvelle bombe.
     */
    void poserBombe(MoteurJeu* moteur);

    /**
     * @brief Réaction du joueur lorsqu'il est touché par les flammes d'une bombe.
     * * Si le bouclier est actif, il se brise. Sinon, le joueur perd une vie.
     */
    void reagirExplosion() override;
};

#endif