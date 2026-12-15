#include "Bonus.h"
#include "Personnage.h"

// Initialisation de l'entité bonus avec son type spécifique
Bonus::Bonus(Vecteur2D position, Vecteur2D dimension, int type)
    : Entite(position, dimension) 
{
    typeBonus = type;
}

int Bonus::getType() const {
    return typeBonus;
}

void Bonus::mettreAJour() {
    // Entité statique : aucune mise à jour de position requise
}