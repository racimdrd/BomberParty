/**
 * @file IA.h
 * @brief Déclaration de la classe IA, contrôlant les ennemis gérés par l'ordinateur.
 */

#ifndef IA_H
#define IA_H

#include "Personnage.h"
#include <vector>
#include <chrono>

class JoueurHumain;
class MoteurJeu;
class Bombe;

enum class DifficulteIA {
    FACILE,
    NORMAL,
    DIFFICILE
};

struct ParametresIA {
    std::chrono::milliseconds intervalleDecision;
    int probabiliteDeplacementAleatoire;
    int probabilitePoseBombeObstacle;
    int probabilitePoseBombeProche;
    int probabilitePoseBombeDistante;
    float distancePoseBombe;
    float distanceBombeDistante;
    float margeDetectionDanger;
    float rayonDetectionBonus;
    bool anticipationExplosion;
    bool collecteBonus;
};

/**
 * @class IA
 * @brief Personnage non-joueur doté d'une prise de décision autonome.
 *  * L'IA utilise l'algorithme A* (A-Star) pour naviguer sur la carte,
 * esquiver les bombes et poursuivre un adversaire vivant.
 */
class IA : public Personnage {
private:
    DifficulteIA difficulte;
    ParametresIA parametres;
    int idParticipant;
    MoteurJeu* leMoteur;        ///< Référence au moteur de jeu pour observer l'environnement.
    std::chrono::time_point<std::chrono::steady_clock> dernierTemps; ///< Mémorise la dernière fois que l'IA a pris une décision.
    bool decisionInitialisee;
    Vecteur2D destination;
    bool destinationActive;
    bool destinationEvitement;
    std::vector<Vecteur2D> historiquePositions; ///< Mémorise les 5 dernières positions pour éviter les allers-retours.

    /**
     * @brief Calcule le chemin optimal vers une cible en utilisant l'algorithme A*.
     * @param cibleX Colonne de la case cible.
     * @param cibleY Ligne de la case cible.
     * @param grille La grille mentale actuelle de la carte.
     * @return Le Vecteur2D représentant la prochaine case idéale où se déplacer.
     */
    Vecteur2D calculerCheminAStar(int cibleX, int cibleY, const std::vector<std::vector<int>>& grille);
    
    // Les 4 fonctions du cerveau de l'IA

    /**
     * @brief Génère une matrice 2D représentant les obstacles de la carte.
     * @return Un tableau 2D (0 = vide, 1 = destructible, 2 = bloquant, 3 = malus).
     */
    std::vector<std::vector<int>> construireGrilleMentale() const;

    /**
     * @brief Scanne l'environnement pour trouver une bombe menaçant l'IA.
     * @return Pointeur vers la bombe dangereuse, ou nullptr s'il n'y a pas de danger.
     */
    Bombe* detecterDangerImminent(const std::vector<std::vector<int>>& grille) const;
    bool caseMenaceeParBombe(const Bombe* bombe, int caseX, int caseY,
                             const std::vector<std::vector<int>>& grille) const;
    std::vector<std::vector<float>> construireCarteMenaces(
        const std::vector<std::vector<int>>& grille) const;
    bool hitboxMenacee(const std::vector<std::vector<float>>& delais) const;
    void ajouterExplosionALaCarte(std::vector<std::vector<float>>& delais,
                                  const std::vector<std::vector<int>>& grille,
                                  int bombeX, int bombeY, int portee,
                                  float tempsAvantExplosion) const;
    bool trouverCaseSure(const std::vector<std::vector<int>>& grille,
                         const std::vector<std::vector<float>>& delais,
                         Vecteur2D& prochaineCase, int& nombrePas,
                         float margeSecurite) const;
    bool calculerFuiteApresPose(int bombeX, int bombeY,
                                Vecteur2D& prochaineCase) const;

    /**
     * @brief Détermine la direction pour fuir une bombe repérée.
     * @param danger Pointeur vers la bombe à fuir.
     * @param grille La grille mentale de la carte.
     * @return true si l'IA a trouvé une échappatoire.
     */
    bool tenterSurvie(Bombe* danger, const std::vector<std::vector<int>>& grille);

    /**
     * @brief Dirige l'IA vers un adversaire et pose une bombe si elle est à portée.
     * @param cible Pointeur vers le personnage ciblé.
     * @param grille La grille mentale de la carte.
     */
    void chasserCible(Personnage* cible, const std::vector<std::vector<int>>& grille);
    bool aBombeActive() const;
    bool poserBombeEtFuir(const std::vector<std::vector<int>>& grille);
    bool tenterDeplacementAleatoire(const std::vector<std::vector<int>>& grille);
    bool tenterCollecteBonus();
    static bool estBonusBenefique(int type);
    static ParametresIA parametresPour(DifficulteIA difficulte);
    void fixerDestination(const Vecteur2D& cible, bool evasion = false);

    // Variables liées à l'animation graphique
    int directionAnimation; ///< Orientation de l'IA (0: Bas, 1: Gauche, 2: Droite, 3: Haut).
    int frameAnimation;     ///< Index de la colonne (frame) actuelle de l'animation.
    int timerAnimation;     ///< Compteur pour réguler la vitesse de défilement des frames.
    int maxFrames;          ///< Nombre total de frames dans la spritesheet pour une direction.

public:
    /**
     * @brief Constructeur de l'Intelligence Artificielle.
     * @param position Position de départ de l'IA.
     * @param dimension Taille de la hitbox de l'IA.
     * @param vit Vitesse de déplacement.
     * @param moteur Pointeur vers le moteur principal du jeu.
     * @param difficulte Profil décisionnel de l'IA.
     * @param idParticipant Identifiant distinct du combattant contrôlé par l'IA.
     */
    IA(Vecteur2D position, Vecteur2D dimension, float vit, MoteurJeu* moteur,
       DifficulteIA difficulte = DifficulteIA::NORMAL, int idParticipant = 2);

    /**
     * @brief Met à jour l'état de l'IA (animation, déplacement, cycle de réflexion).
     */
    void mettreAJour() override;

    /**
     * @brief Évalue la situation de la carte et décide du prochain état (Fuite ou Chasse).
     */
    void calculerDecision();

    bool aUneDestination() const { return destinationActive; }
    Vecteur2D getDestination() const { return destination; }
    void terminerDestination();
    void memoriserPosition();
    DifficulteIA getDifficulte() const { return difficulte; }
    int getIdParticipant() const { return idParticipant; }
    const ParametresIA& getParametres() const { return parametres; }

    /**
     * @brief Récupère l'orientation actuelle de l'IA pour l'affichage graphique.
     * @return L'entier correspondant à la direction.
     */
    int getDirectionAnimation() const { return directionAnimation; }

    /**
     * @brief Récupère l'image exacte (frame) de l'animation en cours.
     * @return L'index de la frame d'animation.
     */
    int getFrameAnimation() const { return frameAnimation; }
};

#endif