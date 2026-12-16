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
    difficulteIA = DifficulteIA::NORMAL;
    srand(time(NULL)); 
}

MoteurJeu::~MoteurJeu() {
    toutesLesEntites.viderEtDetruire(); 
}

void MoteurJeu::initialiserCarte(int mode, DifficulteIA difficulte) {
    // Libération des ressources mémoire et réinitialisation
    toutesLesEntites.viderEtDetruire();
    joueurPrincipal = nullptr;
    joueurSecondaire = nullptr;
    
    modeActuel = mode;
    difficulteIA = difficulte;
    partieTerminee = false;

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
    nettoyerEntitesMortes();
}

void MoteurJeu::genererGrille() {
    ifstream fichier("data/cartes/niveau1.txt"); 
    
    if (!fichier.is_open()) {
        cout << "Erreur d'E/S : Échec du chargement du fichier de niveau data/cartes/niveau1.txt" << endl;
        return; 
    }

    string ligne;
    int y = 0; 
    Vecteur2D tailleCase(10.0f, 10.0f);

    while (getline(fichier, ligne) && y < 12) {
        for (size_t x = 0; x < ligne.length() && x < 25; x++) {            
            char lettre = ligne[x];
            Vecteur2D positionBloc(x * 10.0f, y * 10.0f);
            
            if (lettre == '#') ajouterEntite(new Obstacle(positionBloc, tailleCase, false)); // Obstacle statique
            else if (lettre == '&') ajouterEntite(new Obstacle(positionBloc, tailleCase, true));  // Obstacle dynamique
        }
        y++; 
    }
    fichier.close(); 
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
            
            JoueurHumain* joueurs[2] = {joueurPrincipal, joueurSecondaire};
            for (JoueurHumain* j : joueurs) {
                if (j && !j->estDetruit() && j->getHitbox().intersecte(b->getHitbox())) {
                    j->appliquerBonus(b->getType()); 
                    b->detruire();
                    break; 
                }
            }
            if (!b->estDetruit()) {
                if (b->getType() > 4) continue;
                for (int j = 0; j < toutesLesEntites.getTaille(); j++) {
                    if (IA* ia = dynamic_cast<IA*>(toutesLesEntites.getElement(j))) {
                        if (!ia->estDetruit() && ia->getHitbox().intersecte(b->getHitbox())) {
                            ia->appliquerBonus(b->getType());
                            b->detruire();
                            break;
                        }
                    }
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
    if (e) toutesLesEntites.ajouterElement(e);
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
                b->exploser(this); 
            } 
            
            // Génération d'entité Bonus post-destruction selon la probabilité
            if (Obstacle* o = dynamic_cast<Obstacle*>(e)) {
                if (o->estDestructible() && (modeActuel == 3 || modeActuel == 4) && (rand() % 100 < 80)) {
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
    bool iaV = false; 
    int nbJ = 0;
    
    for(int i = 0; i < toutesLesEntites.getTaille(); i++) {
        if(dynamic_cast<JoueurHumain*>(toutesLesEntites.getElement(i))) nbJ++;
        if(dynamic_cast<IA*>(toutesLesEntites.getElement(i))) iaV = true;
    }
    
    if (modeActuel == 1 || modeActuel == 3) { // Conditions de victoire (Mode PvE)
        if (nbJ == 0) return 2; 
        if (!iaV) return 1; 
    } 
    else { // Conditions de victoire (Mode PvP)
        if (nbJ <= 1) {
            if (nbJ == 0) return 2; // Résolution de l'égalité (Draw)
            
            if (joueurPrincipal && !joueurPrincipal->estDetruit()) return 1; // Condition de victoire Joueur 1 remplie
            if (joueurSecondaire && !joueurSecondaire->estDetruit()) return 3; // Condition de victoire Joueur 2 remplie
        }
    }
    return 0; // Maintien de la boucle de jeu
}