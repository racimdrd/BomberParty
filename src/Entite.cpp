#include "Entite.h"

Entite::Entite(Vecteur2D position, Vecteur2D dimension) : pos(position), dim(dimension), estDetruitFlag(false) {}

Entite::~Entite() {}

void Entite::mettreAJour(float) { mettreAJour(); }

// Définition des propriétés physiques par défaut (non-solide et perméable)
bool Entite::estSolide() const { return false; }
bool Entite::estDestructible() const { return false; }
bool Entite::bloqueExplosion() const { return false; }

// Réaction par défaut aux dégâts d'explosion
void Entite::reagirExplosion() { detruire(); }

float Entite::getX() const { return pos.x; }
float Entite::getY() const { return pos.y; }
void Entite::detruire() { estDetruitFlag = true; }
bool Entite::estDetruit() const { return estDetruitFlag; }
Rectangle Entite::getHitbox() const { return Rectangle(pos.x, pos.y, dim.x, dim.y); }