/**
 * @file Jeu.h
 * @brief Déclaration de la classe Jeu, le cœur logique (Modèle) de l'application.
 */

#ifndef JEU_H
#define JEU_H

#include "MoteurJeu.h"
#include "Evenement.h"
#include "Menu.h" 
#include "ProfilJoueur.h"
#include "Configuration.h"
#include <string>

/**
 * @class Jeu
 * @brief Contrôleur principal gérant l'état global du programme.
 * * Cette classe fait le lien entre les menus, la partie en cours (le MoteurJeu) 
 * et le profil du joueur (sauvegardes et crédits). Elle décide si on affiche 
 * le menu, si on joue, ou si c'est l'écran de fin.
 */
class Jeu {
private:
    MoteurJeu moteur;       ///< Le moteur gérant la physique et les entités d'une partie.
    Menu menu;              ///< L'interface utilisateur pour la navigation hors-partie.
    int etatJeu;            ///< État global (0 = Menus, 1 = En jeu, 2 = Fin, -1 = Quitter).

    int timerFin;           ///< Compteur pour l'écran de victoire/défaite (ex: 3 secondes).
    int resultatPartie;     ///< Résultat (1 = Victoire J1, 2 = Game Over, 3 = Victoire J2).
    int modeActuel;         ///< ID du mode de jeu en cours (ex: IA, 1v1, Local...).
    DifficulteIA difficulteIA;
    ProfilJoueur profil;    ///< Données persistantes (Skins, inventaire, crédits).
    Configuration configuration;
    int actionToucheEnAttente;
    int sliderEnCours;
    std::string messageParametres;

    void sauvegarderConfiguration();

public:
    /**
     * @brief Constructeur par défaut. Démarre l'application dans le Menu principal.
     */
    Jeu();          

    /**
     * @brief Constructeur pour le mode console. Démarre directement une partie sans menu.
     * @param mode L'identifiant du mode de jeu à lancer.
     * @param difficulteIA Difficulté de l'IA (NORMAL par défaut).
     */
    Jeu(int mode, DifficulteIA difficulteIA = DifficulteIA::NORMAL);

    /**
     * @brief Destructeur par défaut.
     */
    ~Jeu() = default;

    /**
     * @brief Met à jour la logique globale en fonction des entrées du joueur.
     * * Transmet les événements au Menu ou au Moteur selon l'état du jeu.
     * @param ev La structure Evenement contenant l'état du clavier/souris.
     */
    void update(const Evenement& ev);
    
    // NOUVEAU : Accesseurs pour la Vue (JeuGraphique)

    /**
     * @brief Récupère l'état global actuel du jeu.
     * @return 0 pour Menu, 1 pour Partie, 2/3/4 pour Fin, -1 pour Quitter.
     */
    int getEtatJeu() const { return etatJeu; }
    DifficulteIA getDifficulteIA() const { return difficulteIA; }

    /**
     * @brief Récupère l'objet Menu en lecture seule.
     * @return Référence constante vers le Menu.
     */
    const Menu& getMenu() const { return menu; }

    /**
     * @brief Récupère le statut de fin de partie.
     * @return L'entier représentant le gagnant ou le Game Over.
     */
    int getResultatPartie() const { return resultatPartie; }

    /**
     * @brief Récupère le profil du joueur pour modification.
     * @return Référence vers le ProfilJoueur.
     */
    ProfilJoueur& getProfil() { return profil; }

    /**
     * @brief Récupère le profil du joueur en lecture seule.
     * @return Référence constante vers le ProfilJoueur.
     */
    const ProfilJoueur& getProfil() const { return profil; }
    Configuration& getConfiguration() { return configuration; }
    const Configuration& getConfiguration() const { return configuration; }
    bool attendTouche() const {
        return menu.getEtatMenu() == 10 && actionToucheEnAttente >= 0;
    }

    /**
     * @brief Récupère le Moteur de jeu pour modification (ex: ajouter une entité).
     * @return Référence vers le MoteurJeu.
     */
    MoteurJeu& getMoteur();

    /**
     * @brief Récupère le Moteur de jeu en lecture seule (pour l'affichage).
     * @return Référence constante vers le MoteurJeu.
     */
    const MoteurJeu& getMoteur() const;
};

#endif