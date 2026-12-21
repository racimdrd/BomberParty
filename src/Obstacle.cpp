#include "Obstacle.h"

Obstacle::Obstacle(Vecteur2D pos, Vecteur2D dim, bool dest) : Entite(pos, dim), destructible(dest) {}

void Obstacle::mettreAJour() {} 

bool Obstacle::estSolide() const { return true; }
bool Obstacle::bloqueExplosion() const { return true; }
bool Obstacle::estDestructible() const { return destructible; }

void Obstacle::reagirExplosion() { 
    if (destructible) {
        detruire(); 
    }
}

void Obstacle::detruireSansBonus() {
    bonusPossible = false;
    detruire();
}