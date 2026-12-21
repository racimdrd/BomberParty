#include "MoteurJeu.h"
#include "Entite.h"
#include "Obstacle.h"
#include "Bonus.h"
#include "Bombe.h"
#include "IA.h"
#include "JoueurHumain.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <string>
#include <vector>

using namespace std;

namespace {
constexpr float TAILLE_CASE = 10.0f;
constexpr float VITESSE_PERSONNAGE = 45.0f;
constexpr float SEUIL_GLISSEMENT_COIN = 4.0f;
constexpr float PAS_MOUVEMENT_MAX = 1.0f / 60.0f;
constexpr float EPSILON_MOUVEMENT = 0.0001f;
}

MoteurJeu::MoteurJeu() {
    toutesLesEntites.viderEtDetruire();
    partieTerminee = false;
    niveauActuel = 1;
    difficulteIA = DifficulteIA::NORMAL;
    chronoManche = DUREE_MANCHE;
    mortSubiteActive = false;
    tempsDepuisDernierBloc = 0.0f;
    prochaineCaseSpirale = 0;
    blocsMortSubiteCrees = 0;
    statistiquesJ1 = {};
    statistiquesAdversaire = {};
    srand(time(NULL)); 
}

MoteurJeu::~MoteurJeu() {
    toutesLesEntites.viderEtDetruire(); 
}

void MoteurJeu::initialiserCarte(int mode, DifficulteIA difficulte, int niveau) {
    // Libération des ressources mémoire et réinitialisation
    toutesLesEntites.viderEtDetruire();
    joueurPrincipal = nullptr;
    joueurSecondaire = nullptr;
    
    modeActuel = mode;
    difficulteIA = difficulte;
    if (niveau < 1 || niveau > 3) {
        cerr << "Niveau invalide (" << niveau << "), chargement de niveau1.txt." << endl;
        niveau = 1;
    }
    niveauActuel = niveau;
    partieTerminee = false;
    chronoManche = DUREE_MANCHE;
    mortSubiteActive = false;
    tempsDepuisDernierBloc = 0.0f;
    prochaineCaseSpirale = 0;
    blocsMortSubiteCrees = 0;
    statistiquesJ1 = {};
    statistiquesAdversaire = {};
    initialiserSpiraleMortSubite();

    // Instanciation du nouvel environnement de jeu
    genererActeurs(modeActuel, difficulteIA);
    genererGrille();            
}

void MoteurJeu::update(const Evenement& ev) {
    if (partieTerminee) return;
    
    gererActionJoueur(joueurPrincipal, ev, ev.j1_Bombe, ev.j1_Haut || ev.j1_Bas || ev.j1_Gauche || ev.j1_Droite);
    gererActionJoueur(joueurSecondaire, ev, ev.j2_Bombe, ev.j2_Haut || ev.j2_Bas || ev.j2_Gauche || ev.j2_Droite);
    
    gererRamassageBonus();
    mettreAJourMobiles(ev.deltaTime);
    for (int i = 0; i < toutesLesEntites.getTaille(); i++) {
        if (IA* ia = dynamic_cast<IA*>(toutesLesEntites.getElement(i))) {
            if (!ia->estDetruit()) gererDeplacementIA(ia, ev.deltaTime);
        }
    }
    enregistrerTempsSurvie(ev.deltaTime);
    mettreAJourMortSubite(ev.deltaTime);
    nettoyerEntitesMortes();
}

void MoteurJeu::initialiserSpiraleMortSubite() {
    spiraleMortSubite.clear();
    int gauche = 1;
    int droite = 23;
    int haut = 1;
    int bas = 10;

    while (gauche <= droite && haut <= bas) {
        for (int x = gauche; x <= droite; ++x) spiraleMortSubite.emplace_back(x, haut);
        ++haut;
        for (int y = haut; y <= bas; ++y) spiraleMortSubite.emplace_back(droite, y);
        --droite;
        if (haut <= bas) {
            for (int x = droite; x >= gauche; --x) spiraleMortSubite.emplace_back(x, bas);
            --bas;
        }
        if (gauche <= droite) {
            for (int y = bas; y >= haut; --y) spiraleMortSubite.emplace_back(gauche, y);
            ++gauche;
        }
    }
}

void MoteurJeu::mettreAJourMortSubite(float deltaTime) {
    float dt = max(0.0f, deltaTime);
    chronoManche -= dt;

    if (!mortSubiteActive && chronoManche <= SEUIL_MORT_SUBITE) {
        mortSubiteActive = true;
        tempsDepuisDernierBloc = max(0.0f, SEUIL_MORT_SUBITE - chronoManche);
    } else if (mortSubiteActive) {
        tempsDepuisDernierBloc += dt;
    }

    if (!mortSubiteActive) return;
    while (tempsDepuisDernierBloc >= INTERVALLE_BLOC_MORT_SUBITE
           && prochaineCaseSpirale < spiraleMortSubite.size()) {
        tempsDepuisDernierBloc -= INTERVALLE_BLOC_MORT_SUBITE;
        const auto& position = spiraleMortSubite[prochaineCaseSpirale++];
        faireTomberBloc(position.first, position.second);
    }
}

int MoteurJeu::getSecondesChronoAffiche() const {
    if (chronoManche > 0.0f) return static_cast<int>(ceil(chronoManche));
    return -static_cast<int>(floor(-chronoManche));
}

void MoteurJeu::faireTomberBloc(int caseX, int caseY) {
    Rectangle zoneBloc(caseX * TAILLE_CASE, caseY * TAILLE_CASE,
                       TAILLE_CASE, TAILLE_CASE);

    for (int i = 0; i < toutesLesEntites.getTaille(); ++i) {
        Entite* entite = toutesLesEntites.getElement(i);
        Obstacle* obstacle = dynamic_cast<Obstacle*>(entite);
        if (entite && !entite->estDetruit() && obstacle
            && !obstacle->estDestructible()
            && zoneBloc.intersecte(obstacle->getHitbox())) {
            return;
        }
    }

    for (int i = 0; i < toutesLesEntites.getTaille(); ++i) {
        Entite* entite = toutesLesEntites.getElement(i);
        if (!entite || entite->estDetruit()
            || !zoneBloc.intersecte(entite->getHitbox())) continue;

        if (Obstacle* obstacle = dynamic_cast<Obstacle*>(entite)) {
            obstacle->detruireSansBonus();
        } else if (Bombe* bombe = dynamic_cast<Bombe*>(entite)) {
            bombe->detruireSansExplosion();
        } else {
            entite->detruire();
        }
    }

    ajouterEntite(new Obstacle(Vecteur2D(caseX * TAILLE_CASE, caseY * TAILLE_CASE),
                              Vecteur2D(TAILLE_CASE, TAILLE_CASE), false));
    ++blocsMortSubiteCrees;
}

StatistiquesParticipant& MoteurJeu::statistiquesPourParticipant(int idParticipant) {
    return idParticipant == 1 ? statistiquesJ1 : statistiquesAdversaire;
}

void MoteurJeu::enregistrerTempsSurvie(float deltaTime) {
    float dt = max(0.0f, deltaTime);
    for (int i = 0; i < toutesLesEntites.getTaille(); ++i) {
        Entite* entite = toutesLesEntites.getElement(i);
        Personnage* personnage = dynamic_cast<Personnage*>(entite);
        if (!personnage || personnage->estDetruit()) continue;

        int idParticipant = 0;
        if (JoueurHumain* joueur = dynamic_cast<JoueurHumain*>(personnage)) {
            idParticipant = joueur->getIdJoueur();
        }
        statistiquesPourParticipant(idParticipant).tempsSurvie += dt;
    }
}

void MoteurJeu::genererGrille() {
    string chemin = "data/cartes/niveau" + to_string(niveauActuel) + ".txt";
    ifstream fichier(chemin);
    
    if (!fichier.is_open()) {
        cerr << "Erreur d'E/S : échec du chargement du fichier de niveau "
             << chemin << endl;
        return; 
    }

    vector<string> lignes;
    string ligne;
    while (getline(fichier, ligne)) lignes.push_back(ligne);
    if (lignes.size() != 12) {
        cerr << "Carte invalide (" << chemin << ") : 12 lignes attendues." << endl;
        return;
    }

    for (const string& ligneCarte : lignes) {
        if (ligneCarte.size() != 25
            || ligneCarte.find_first_not_of("#&.") != string::npos) {
            cerr << "Carte invalide (" << chemin
                 << ") : 25 colonnes et les caractères #, & ou . attendus." << endl;
            return;
        }
    }

    Vecteur2D tailleCase(10.0f, 10.0f);

    for (size_t y = 0; y < lignes.size(); y++) {
        for (size_t x = 0; x < lignes[y].length(); x++) {
            char lettre = lignes[y][x];
            Vecteur2D positionBloc(x * 10.0f, y * 10.0f);
            
            if (lettre == '#') ajouterEntite(new Obstacle(positionBloc, tailleCase, false)); // Obstacle statique
            else if (lettre == '&') ajouterEntite(new Obstacle(positionBloc, tailleCase, true));  // Obstacle dynamique
        }
    }
}

void MoteurJeu::genererActeurs(int modeJeu, DifficulteIA difficulte) {
    joueurPrincipal = new JoueurHumain(Vecteur2D(10.0f, 10.0f), Vecteur2D(10.0f, 10.0f), VITESSE_PERSONNAGE, 1);
    ajouterEntite(joueurPrincipal);
    
    if (modeJeu == 1 || modeJeu == 3) {
        ajouterEntite(new IA(Vecteur2D(230.0f, 100.0f), Vecteur2D(10.0f, 10.0f),
                             VITESSE_PERSONNAGE, this, difficulte));
    } 
    else if (modeJeu == 2 || modeJeu == 4) {
        joueurSecondaire = new JoueurHumain(Vecteur2D(230.0f, 100.0f), Vecteur2D(10.0f, 10.0f), VITESSE_PERSONNAGE, 2);
        ajouterEntite(joueurSecondaire);
    }
}

void MoteurJeu::gererActionJoueur(JoueurHumain* joueur, const Evenement& ev, bool veutPoserBombe, bool seDeplace) {
    // Contrôle d'état de l'entité (Early return)
    if (!joueur || !joueur->getEstVivant()) return;

    joueur->gererTouches(ev); 
    if (veutPoserBombe) joueur->poserBombe(this);
    
    float tempsRestant = max(0.0f, ev.deltaTime);
    while (seDeplace && tempsRestant > EPSILON_MOUVEMENT) {
        float pas = min(tempsRestant, PAS_MOUVEMENT_MAX);
        deplacerAvecGlissement(joueur, pas);
        tempsRestant -= pas;
    }
}

void MoteurJeu::gererDeplacementIA(IA* ia, float dt) {
    float tempsRestant = max(0.0f, dt);
    while (ia->aUneDestination() && tempsRestant > EPSILON_MOUVEMENT) {
        Vecteur2D destination = ia->getDestination();
        float distanceX = destination.x - ia->getX();
        float distanceY = destination.y - ia->getY();
        if (fabs(distanceX) <= EPSILON_MOUVEMENT
            && fabs(distanceY) <= EPSILON_MOUVEMENT) {
            ia->memoriserPosition();
            ia->terminerDestination();
            break;
        }

        bool deplacerX;
        if (fabs(distanceX) <= EPSILON_MOUVEMENT) deplacerX = false;
        else if (fabs(distanceY) <= EPSILON_MOUVEMENT) deplacerX = true;
        else deplacerX = fabs(distanceX) < fabs(distanceY);

        float distanceAParcourir = deplacerX ? fabs(distanceX) : fabs(distanceY);
        float vitesse = ia->getVitesse();
        if (vitesse <= 0.0f) {
            ia->terminerDestination();
            break;
        }

        ia->setDirection(
            deplacerX ? (distanceX > 0.0f ? 1.0f : -1.0f) : 0.0f,
            deplacerX ? 0.0f : (distanceY > 0.0f ? 1.0f : -1.0f));

        float pas = min(tempsRestant, PAS_MOUVEMENT_MAX);
        pas = min(pas, distanceAParcourir / vitesse);
        if (pas <= EPSILON_MOUVEMENT) break;

        if (!deplacerAvecGlissement(ia, pas)) {
            ia->terminerDestination();
            break;
        }
        tempsRestant -= pas;

        if (fabs(destination.x - ia->getX()) <= EPSILON_MOUVEMENT
            && fabs(destination.y - ia->getY()) <= EPSILON_MOUVEMENT) {
            ia->memoriserPosition();
            ia->terminerDestination();
            break;
        }
    }
}

bool MoteurJeu::collisionUniquementCoinObstacle(const Rectangle& ancienneHitbox,
                                                const Rectangle& hitboxCible,
                                                const Personnage* personnage,
                                                bool mouvementVertical) const {
    bool obstacleEnCoin = false;

    for (int i = 0; i < toutesLesEntites.getTaille(); i++) {
        Entite* e = toutesLesEntites.getElement(i);
        if (!e || e->estDetruit() || e == personnage || !e->estSolide()) continue;

        Rectangle hitboxObstacle = e->getHitbox();
        if (!hitboxCible.intersecte(hitboxObstacle)) continue;

        if (dynamic_cast<Bombe*>(e) && ancienneHitbox.intersecte(hitboxObstacle)) continue;

        if (!dynamic_cast<Obstacle*>(e)) return false;

        float chevauchement = mouvementVertical
            ? min(hitboxCible.x + hitboxCible.w, hitboxObstacle.x + hitboxObstacle.w)
                - max(hitboxCible.x, hitboxObstacle.x)
            : min(hitboxCible.y + hitboxCible.h, hitboxObstacle.y + hitboxObstacle.h)
                - max(hitboxCible.y, hitboxObstacle.y);

        if (chevauchement <= 0.0f || chevauchement >= SEUIL_GLISSEMENT_COIN) return false;
        obstacleEnCoin = true;
    }

    return obstacleEnCoin;
}

bool MoteurJeu::deplacerAvecGlissement(Personnage* personnage, float dt) {
    Rectangle ancienneHitbox = personnage->getHitbox();
    float directionX = personnage->getDirectionX();
    float directionY = personnage->getDirectionY();

    personnage->deplacer(dt);
    Rectangle hitboxCible = personnage->getHitbox();
    if (!testerCollisions(hitboxCible, personnage, &ancienneHitbox)) return true;

    personnage->deplacer(-dt);

    bool mouvementVertical = directionY != 0.0f && directionX == 0.0f;
    bool mouvementHorizontal = directionX != 0.0f && directionY == 0.0f;
    if ((!mouvementVertical && !mouvementHorizontal)
        || !collisionUniquementCoinObstacle(ancienneHitbox, hitboxCible, personnage, mouvementVertical)) {
        return false;
    }

    float coordonnee = mouvementVertical ? personnage->getX() : personnage->getY();
    float coordonneeAlignee = round(coordonnee / TAILLE_CASE) * TAILLE_CASE;
    float correction = coordonneeAlignee - coordonnee;
    if (fabs(correction) <= EPSILON_MOUVEMENT || fabs(correction) > SEUIL_GLISSEMENT_COIN) return false;

    float correctionX = mouvementVertical ? correction : 0.0f;
    float correctionY = mouvementHorizontal ? correction : 0.0f;
    personnage->ajusterPosition(correctionX, correctionY);

    if (testerCollisions(personnage->getHitbox(), personnage, &ancienneHitbox)) {
        personnage->ajusterPosition(-correctionX, -correctionY);
        return false;
    }

    personnage->deplacer(dt);
    if (testerCollisions(personnage->getHitbox(), personnage, &ancienneHitbox)) {
        personnage->deplacer(-dt);
        personnage->ajusterPosition(-correctionX, -correctionY);
        return false;
    }

    return true;
}

void MoteurJeu::gererRamassageBonus() {
    for (int i = 0; i < toutesLesEntites.getTaille(); i++) {
        if (Bonus* b = dynamic_cast<Bonus*>(toutesLesEntites.getElement(i))) {
            if (b->estDetruit()) continue;

            for (int j = 0; j < toutesLesEntites.getTaille(); j++) {
                Entite* entite = toutesLesEntites.getElement(j);
                Personnage* personnage = dynamic_cast<Personnage*>(entite);
                if (personnage && !personnage->estDetruit()
                    && personnage->getHitbox().intersecte(b->getHitbox())) {
                    int idParticipant = 0;
                    if (JoueurHumain* joueur = dynamic_cast<JoueurHumain*>(personnage)) {
                        idParticipant = joueur->getIdJoueur();
                    }
                    ++statistiquesPourParticipant(idParticipant).bonusMalusRamasses;
                    personnage->appliquerBonus(b->getType());
                    b->detruire();
                    break;
                }
            }
        }
    }
}


void MoteurJeu::mettreAJourMobiles(float deltaTime) {
    for (int i = 0; i < toutesLesEntites.getTaille(); i++) {
        Entite* e = toutesLesEntites.getElement(i);
        if (e && !e->estDetruit()) {
            e->mettreAJour(deltaTime);
        }
    }
}

void MoteurJeu::ajouterEntite(Entite* e) {
    if (!e) return;
    toutesLesEntites.ajouterElement(e);
    if (Bombe* bombe = dynamic_cast<Bombe*>(e)) {
        ++statistiquesPourParticipant(bombe->getIdProprietaire()).bombesPosees;
    }
}

void MoteurJeu::enregistrerCaisseDetruite(int idParticipant) {
    ++statistiquesPourParticipant(idParticipant).caissesDetruites;
}

bool MoteurJeu::testerCollisions(const Rectangle& rectA_Tester, const Entite* entiteIgnoree, const Rectangle* ancienneHitbox) const {
    // Vérification des limites (Bounding Box)
    if (rectA_Tester.x < 0 || rectA_Tester.y < 0 || rectA_Tester.x >= 250 || rectA_Tester.y >= 120) return true; 
    
    for (int i = 0; i < toutesLesEntites.getTaille(); i++) {
        Entite* e = toutesLesEntites.getElement(i);
        
        if (e && !e->estDetruit() && e != entiteIgnoree && e->estSolide()) {
            if (rectA_Tester.intersecte(e->getHitbox())) {
                
                // Tolérance d'intersection initiale post-instanciation (Bombe/Joueur)
                if (dynamic_cast<Bombe*>(e) && ancienneHitbox) {
                    if (ancienneHitbox->intersecte(e->getHitbox())) {
                        continue; 
                    }
                }
                return true; // Interférence de hitbox avérée
            }
        }
    }
    return false;
}

void MoteurJeu::nettoyerEntitesMortes() {
    for (int i = toutesLesEntites.getTaille() - 1; i >= 0; i--) {
        Entite* e = toutesLesEntites.getElement(i);
        if (e && e->estDetruit()) {
            
            if (Bombe* b = dynamic_cast<Bombe*>(e)) {
                if (b->doitExploser()) b->exploser(this);
            } 
            
            // Génération d'entité Bonus post-destruction selon la probabilité
            if (Obstacle* o = dynamic_cast<Obstacle*>(e)) {
                if (o->estDestructible() && o->peutGenererBonus()
                    && (modeActuel == 3 || modeActuel == 4) && (rand() % 100 < 80)) {
                    ajouterEntite(new Bonus(Vecteur2D(e->getX(), e->getY()), Vecteur2D(10, 10), (rand() % 8) + 1));
                }
            }
            
            if (e == joueurPrincipal) joueurPrincipal = nullptr;
            if (e == joueurSecondaire) joueurSecondaire = nullptr;
            
            delete e; 
            toutesLesEntites.supprimerElement(i); 
        }
    }
}

int MoteurJeu::getEtatPartie() const {
    bool iaVivante = false;
    for (int i = 0; i < toutesLesEntites.getTaille(); i++) {
        Entite* entite = toutesLesEntites.getElement(i);
        if (entite && !entite->estDetruit() && dynamic_cast<IA*>(entite)) {
            iaVivante = true;
        }
    }

    bool joueur1Vivant = joueurPrincipal && !joueurPrincipal->estDetruit();
    bool joueur2Vivant = joueurSecondaire && !joueurSecondaire->estDetruit();

    if (modeActuel == 1 || modeActuel == 3) {
        if (!joueur1Vivant && !iaVivante) return 2;
        if (!joueur1Vivant) return 3;
        if (!iaVivante) return 1;
    } 
    else {
        if (!joueur1Vivant && !joueur2Vivant) return 2;
        if (!joueur1Vivant) return 3;
        if (!joueur2Vivant) return 1;
    }
    return 0;
}