/**
 * @file MoteurJeu.h
 * @brief Déclaration de la classe MoteurJeu, gérant la physique et les règles d'une partie.
 */

#ifndef MOTEURJEU_H
#define MOTEURJEU_H

#include "TableauDynamique.h"
#include "JoueurHumain.h"
#include "Evenement.h"
#include "Rectangle.h"
#include "IA.h"
#include <array>
#include <utility>
#include <vector>

struct StatistiquesParticipant {
    int caissesDetruites = 0;
    int bombesPosees = 0;
    int bonusMalusRamasses = 0;
    float tempsSurvie = 0.0f;

    void accumuler(const StatistiquesParticipant& autres) {
        caissesDetruites += autres.caissesDetruites;
        bombesPosees += autres.bombesPosees;
        bonusMalusRamasses += autres.bonusMalusRamasses;
        tempsSurvie += autres.tempsSurvie;
    }
};

/**
 * @class MoteurJeu
 * @brief Le cœur de la boucle de gameplay (La Physique et la Logique).
 * * Il possède TOUTES les entités de la carte via un TableauDynamique.
 * Il vérifie les collisions, déplace les joueurs, gère les explosions 
 * et nettoie la mémoire des entités détruites.
 */
class MoteurJeu {
public:
    static constexpr float DUREE_MANCHE = 90.0f;
    static constexpr float SEUIL_MORT_SUBITE = 35.0f;
    static constexpr float INTERVALLE_BLOC_MORT_SUBITE = 0.9f;

private:
    TableauDynamique toutesLesEntites; ///< L'unique conteneur mémoire possédant toutes les entités de la partie.

    JoueurHumain* joueurPrincipal = nullptr;  ///< Pointeur de commodité vers le Joueur 1.
    JoueurHumain* joueurSecondaire = nullptr; ///< Pointeur de commodité vers le Joueur 2.
    bool partieTerminee;            ///< Drapeau indiquant si le jeu est fini (victoire/défaite).
    int modeActuel;                 ///< Identifiant du mode de jeu en cours (ex: JcE, JcJ).
    int niveauActuel;
    DifficulteIA difficulteIA;
    float chronoManche = DUREE_MANCHE;
    bool mortSubiteActive = false;
    float tempsDepuisDernierBloc = 0.0f;
    std::vector<std::pair<int, int>> spiraleMortSubite;
    std::size_t prochaineCaseSpirale = 0;
    int blocsMortSubiteCrees = 0;
    StatistiquesParticipant statistiquesJ1;
    StatistiquesParticipant statistiquesAdversaire;
    std::array<StatistiquesParticipant, 3> statistiquesIA{};
    int nombreIAActives = 0;

    /**
     * @brief Lit le fichier texte du niveau et génère les murs correspondants.
     */
    void genererGrille();

    /**
     * @brief Instancie les joueurs ou l'IA en fonction du mode de jeu choisi.
     * @param modeJeu Identifiant du mode.
     */
    void genererActeurs(int modeJeu, DifficulteIA difficulte, int nombreIA);
    
    /**
     * @brief Applique les commandes physiques à un joueur spécifique.
     * @param joueur Pointeur vers le joueur à contrôler.
     * @param ev Les événements clavier.
     * @param veutPoserBombe true si le joueur a pressé sa touche d'action.
     * @param seDeplace true si le joueur presse une touche directionnelle.
     */
    void gererActionJoueur(JoueurHumain* joueur, const Evenement& ev, bool veutPoserBombe, bool seDeplace);
    void gererDeplacementIA(IA* ia, float dt);
    bool deplacerAvecGlissement(Personnage* personnage, float dt);
    bool collisionUniquementCoinObstacle(const Rectangle& ancienneHitbox,
                                         const Rectangle& hitboxCible,
                                         const Personnage* personnage,
                                         bool mouvementVertical) const;
    
    /**
     * @brief Vérifie si un joueur marche sur un bonus et déclenche son effet.
     */
    void gererRamassageBonus();

    /**
     * @brief Appelle la fonction mettreAJour() de toutes les entités vivantes.
     */
    void mettreAJourMobiles(float deltaTime);
    void initialiserSpiraleMortSubite();
    void mettreAJourMortSubite(float deltaTime);
    void faireTomberBloc(int caseX, int caseY);
    StatistiquesParticipant& statistiquesPourParticipant(int idParticipant);
    void enregistrerTempsSurvie(float deltaTime);
    void actualiserStatistique(int idParticipant, int StatistiquesParticipant::*membre,
                               int increment = 1);

    /**
     * @brief Supprime définitivement de la mémoire toutes les entités marquées "estDetruitFlag = true".
     */
    void nettoyerEntitesMortes();

public:
    /**
     * @brief Constructeur par défaut.
     */
    MoteurJeu();

    /**
     * @brief Destructeur. Vide et détruit proprement toutes les entités.
     */
    ~MoteurJeu();

    /**
     * @brief Nettoie la mémoire et génère une toute nouvelle carte prête à jouer.
     * @param modeJeu Le mode de jeu choisi pour la nouvelle partie.
     * @param difficulte Profil de décision pour l'IA (NORMAL par défaut).
     * @param niveau Numéro du fichier de carte à charger, de 1 à 3.
     */
    void initialiserCarte(int modeJeu, DifficulteIA difficulte = DifficulteIA::NORMAL,
                          int niveau = 1, int nombreIA = 1);
    void configurerVisuels(int skinJ1, int bombeJ1,
                           int skinJ2 = 1, int bombeJ2 = 1);

    /**
     * @brief Fonction maître exécutée à chaque frame pour faire avancer la physique du jeu.
     * @param ev Les événements matériels (clavier).
     */
    void update(const Evenement& ev);

    /**
     * @brief Évalue si les conditions de victoire/défaite sont remplies.
     * @return En modes avec IA, 0 en cours, 1 si J1 gagne, 3 si une IA gagne,
     *         et 2 si tous les combattants sont éliminés.
     */
    int getEtatPartie() const;
    /** @brief Renvoie l'identifiant du dernier survivant dans un mode avec IA, ou 0. */
    int getGagnantManche() const;
    /** @brief Compte les personnages encore en vie sur la carte. */
    int getNombreParticipantsVivants() const;
    /** @brief Vérifie si le combattant identifié est vivant. */
    bool estParticipantVivant(int idParticipant) const;
    int getNombreIAActives() const {
        return modeActuel == 1 || modeActuel == 3 ? nombreIAActives : 0;
    }
    int getNombreParticipants() const {
        return (modeActuel == 1 || modeActuel == 3)
            ? nombreIAActives + 1
            : (modeActuel == 2 || modeActuel == 4 ? 2 : 0);
    }

    /**
     * @brief Injecte une nouvelle entité allouée dynamiquement (new) dans la partie.
     * @param nouvelleEntite Pointeur vers l'entité à ajouter.
     */
    void ajouterEntite(Entite* nouvelleEntite);
    void enregistrerCaisseDetruite(int idParticipant);
    
    /**
     * @brief Vérifie si un rectangle entre en collision avec un élément solide de la carte.
     * @param rectA_Tester La hitbox que l'on souhaite vérifier.
     * @param entiteIgnoree Entité à ignorer (pour éviter qu'elle n'entre en collision avec elle-même).
     * @param ancienneHitbox La position précédente, permettant la gestion spéciale de la sortie d'une bombe posée.
     * @return true si une collision bloquante est détectée, false sinon.
     */
    bool testerCollisions(const Rectangle& rectA_Tester, const Entite* entiteIgnoree = nullptr, const Rectangle* ancienneHitbox = nullptr) const;    
    
    /**
     * @brief Récupère le mode de jeu actuel.
     * @return Le mode de jeu en entier.
     */
    int getModeActuel() const { return modeActuel; }
    /** @brief Récupère le numéro de la carte chargée. */
    int getNiveauActuel() const { return niveauActuel; }
    /** @brief Récupère la difficulté configurée pour l'IA. */
    DifficulteIA getDifficulteIA() const { return difficulteIA; }
    float getChronoManche() const { return chronoManche; }
    /** @brief Secondes arrondies pour l'affichage, négatives en temps supplémentaire. */
    int getSecondesChronoAffiche() const;
    bool estMortSubiteActive() const { return mortSubiteActive; }
    int getNombreBlocsMortSubite() const { return blocsMortSubiteCrees; }
    const StatistiquesParticipant& getStatistiquesJ1() const { return statistiquesJ1; }
    const StatistiquesParticipant& getStatistiquesAdversaire() const {
        return statistiquesAdversaire;
    }
    const StatistiquesParticipant& getStatistiquesParticipant(int idParticipant) const;
    
    /**
     * @brief Récupère la liste complète des entités (pour l'affichage graphique par exemple).
     * @return Référence constante vers le TableauDynamique.
     */
    const TableauDynamique& getToutesLesEntites() const { return toutesLesEntites; }

    /**
     * @brief Récupère le joueur 1.
     * @return Pointeur vers le JoueurHumain.
     */
    JoueurHumain* getJoueurPrincipal() const { return joueurPrincipal; }

};

#endif