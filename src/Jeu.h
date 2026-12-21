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
#include "Records.h"
#include <array>
#include <cstddef>
#include <string>

struct ScoreMatch {
    int manchesRequises = 1;
    int victoiresJ1 = 0;
    int victoiresJ2 = 0;
    int manchesJouees = 0;
    int nombreParticipants = 2;
    std::array<int, 4> victoiresParticipants{};

    void reinitialiser(int nombreRequis, int participants = 2) {
        manchesRequises = nombreRequis >= 1 && nombreRequis <= 3 ? nombreRequis : 1;
        victoiresJ1 = 0;
        victoiresJ2 = 0;
        manchesJouees = 0;
        nombreParticipants = participants >= 2 && participants <= 4 ? participants : 2;
        victoiresParticipants.fill(0);
    }

    bool enregistrerManche(int gagnant) {
        ++manchesJouees;
        if (gagnant >= 1 && gagnant <= 4) {
            ++victoiresParticipants[static_cast<std::size_t>(gagnant - 1)];
            if (gagnant == 1) victoiresJ1 = victoiresParticipants[0];
            else if (gagnant == 2) victoiresJ2 = victoiresParticipants[1];
        }
        return estTermine();
    }

    bool estTermine() const {
        for (int i = 0; i < nombreParticipants; ++i) {
            if (victoiresParticipants[static_cast<std::size_t>(i)] >= manchesRequises) {
                return true;
            }
        }
        return false;
    }

    int getVictoiresParticipant(int idParticipant) const {
        return idParticipant >= 1 && idParticipant <= 4
            ? victoiresParticipants[static_cast<std::size_t>(idParticipant - 1)] : 0;
    }

    int getVainqueur() const {
        for (int i = 0; i < nombreParticipants; ++i) {
            if (victoiresParticipants[static_cast<std::size_t>(i)] >= manchesRequises) {
                return i + 1;
            }
        }
        return 0;
    }
};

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

    float timerFin;         ///< Temps d'affichage du résultat de manche.
    float compteAReboursDebut;
    float timerIndicateurGo;
    int resultatPartie;     ///< Résultat de manche (5 = égalité).
    int modeActuel;         ///< ID du mode de jeu en cours (ex: IA, 1v1, Local...).
    DifficulteIA difficulteIA;
    int niveauActuel;
    int nombreIAActives = 1;
    int manchesPourGagner;
    ScoreMatch scoreMatch;
    StatistiquesParticipant statistiquesJ1Match;
    StatistiquesParticipant statistiquesAdversaireMatch;
    std::array<StatistiquesParticipant, 4> statistiquesParticipantsMatch{};
    bool matchTermine;
    bool modeTerminal;
    ProfilJoueur profil;    ///< Données persistantes (Skins, inventaire, crédits).
    Configuration configuration;
    Records records;
    std::string cheminFichierRecords;
    int actionToucheEnAttente;
    int sliderEnCours;
    std::string messageParametres;

    void sauvegarderConfiguration();
    void sauvegarderRecordsMatch(int gagnant);
    void demarrerMatch();
    void demarrerManche();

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
    Jeu(int mode, DifficulteIA difficulteIA = DifficulteIA::NORMAL,
        const std::string& cheminRecords = Records::CHEMIN_PAR_DEFAUT,
        int nombreIAActives = 1);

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
    int getNiveauActuel() const { return niveauActuel; }
    int getManchesPourGagner() const { return manchesPourGagner; }
    int getNombreIAActives() const { return nombreIAActives; }
    int getNombreParticipants() const {
        return (modeActuel == 1 || modeActuel == 3)
            ? nombreIAActives + 1
            : (modeActuel == 2 || modeActuel == 4 ? 2 : 0);
    }
    const ScoreMatch& getScoreMatch() const { return scoreMatch; }
    const StatistiquesParticipant& getStatistiquesJ1Match() const {
        return statistiquesJ1Match;
    }
    const StatistiquesParticipant& getStatistiquesAdversaireMatch() const {
        return statistiquesAdversaireMatch;
    }
    const StatistiquesParticipant& getStatistiquesParticipantMatch(
        int idParticipant) const {
        static const StatistiquesParticipant statistiquesVides{};
        return idParticipant >= 1 && idParticipant <= 4
            ? statistiquesParticipantsMatch[static_cast<std::size_t>(idParticipant - 1)]
            : statistiquesVides;
    }
    bool estMatchTermine() const { return matchTermine; }
    const Records& getRecords() const { return records; }
    float getTempsCompteAReboursDebut() const { return compteAReboursDebut; }
    bool afficheIndicateurGo() const { return timerIndicateurGo > 0.0f; }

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