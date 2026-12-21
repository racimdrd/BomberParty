#include "Bombe.h"
#include "MoteurJeu.h"
#include "JoueurHumain.h"
#include "Obstacle.h"
#include <algorithm>
#include <iostream>
#include <cmath> 

using namespace std;

namespace {
constexpr float DELAI_REACTION_CHAINE = 0.05f;
}

Bombe::Bombe(Vecteur2D position, Vecteur2D dimension, float temps, int r,
             JoueurHumain* p, int idProprietaire, int idSprite)
    : Entite(position, dimension) 
{
    timer = temps;
    rayon = r;
    idPoseur = idProprietaire >= 0 ? idProprietaire
                                   : (p ? p->getIdJoueur() : 0);
    idSpriteBombe = idSprite >= 0 ? idSprite
        : (p ? p->getIdentifiantBombe() : 0);
    sonJoue = false;
}

void Bombe::reagirExplosion() {
    if (estDetruit() || reactionChainee) return;

    reactionChainee = true;
    timer = min(timer, DELAI_REACTION_CHAINE);
}

void Bombe::detruireSansExplosion() {
    explosionAnnulee = true;
    detruire();
}

void Bombe::mettreAJour() {
    mettreAJour(1.0f / 60.0f);
}

void Bombe::mettreAJour(float deltaTime) {
    timer -= max(0.0f, deltaTime);
    if (timer <= 0.0f) {
        detruire(); 
    }
}


void Bombe::exploser(MoteurJeu* moteur) {
    float tailleCase = 10.0f; 
    
    // 1. Traitement de l'épicentre de l'explosion
    Rectangle rectCentre(this->getX(), this->getY(), tailleCase, tailleCase);
    traiterCaseExplosion(rectCentre, moteur);

    // 2. Calcul de la propagation multidirectionnelle
    float directions[4][2] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};

    for (int d = 0; d < 4; d++) {
        for (int etape = 1; etape <= rayon; etape++) {
            
            float testX = this->getX() + (directions[d][0] * etape * tailleCase);
            float testY = this->getY() + (directions[d][1] * etape * tailleCase);
            Rectangle rectTest(testX, testY, tailleCase, tailleCase);

            // Interruption de la propagation si un obstacle bloquant est rencontré
            if (traiterCaseExplosion(rectTest, moteur)) {
                break; 
            }
        }
    }
}


bool Bombe::traiterCaseExplosion(Rectangle rectTest, MoteurJeu* moteur) {
    bool bloqueSouffle = false;
    const TableauDynamique& toutes = moteur->getToutesLesEntites();
    
    for (int i = 0; i < toutes.getTaille(); i++) {
        Entite* e = toutes.getElement(i);
        // Vérification des collisions avec les entités tierces
        if (e && !e->estDetruit() && e != this && rectTest.intersecte(e->getHitbox())) {
            
            if (Obstacle* obstacle = dynamic_cast<Obstacle*>(e)) {
                obstacle->reagirExplosion();
                if (obstacle->estDestructible() && obstacle->estDetruit()) {
                    moteur->enregistrerCaisseDetruite(idPoseur);
                }
            } else {
                e->reagirExplosion();
            }
            if (e->bloqueExplosion()) bloqueSouffle = true;
        }
    }
    return bloqueSouffle; 
}
int Bombe::getFlamme(int dirX, int dirY, const MoteurJeu& moteur) const {
    float tailleCase = 10.0f;
    int distance = 0;
    const TableauDynamique& toutes = moteur.getToutesLesEntites();

    for (int k = 1; k <= rayon; k++) {
        float testX = this->getX() + (dirX * k * tailleCase);
        float testY = this->getY() + (dirY * k * tailleCase);
        Rectangle rectTest(testX, testY, tailleCase, tailleCase);

        int etat = 0; // État de la case : 0 = Libre, 1 = Destructible, 2 = Indestructible
        
        for (int j = 0; j < toutes.getTaille(); j++) {
            Entite* e = toutes.getElement(j);
            if (e && !e->estDetruit() && e != this && rectTest.intersecte(e->getHitbox())) {
                if (e->estSolide()) {
                    etat = e->estDestructible() ? 1 : 2;
                }
            }
        }
        
        if (etat == 2) break; // Arrêt de la propagation (Obstacle indestructible)
        distance++;           // Incrémentation de la portée valide
        if (etat == 1) break; // Arrêt après destruction (Obstacle destructible)
    }
    
    return distance; // Retourne la distance maximale atteinte par la flamme
}