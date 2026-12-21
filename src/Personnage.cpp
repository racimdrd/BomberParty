#include "Personnage.h"
#include <algorithm>
#include <iostream>

using namespace std;

namespace {
constexpr float TAILLE_HITBOX_PERSONNAGE = 8.0f;
}

Personnage::Personnage(Vecteur2D position, Vecteur2D dimension, float vit) 
    : Entite(position, dimension) 
{
    vitesse = vit;
    direction = Vecteur2D(0.0f, 0.0f);
    regard = 0; // Initialisation de l'orientation spatiale (Sud)
    estVivant = true;
    nbBombesMax = 1; 
    porteeBombe = 2;
    pointsDeVie = 1; 
    tempsExplosion = 3.0f; // Délai d'amorçage par défaut
    bouclier = false;
    controlesInverses = false;
    malusPerteBombes = false;
    malusActif = false;
    direction = Vecteur2D(0.0f, 0.0f);
}

void Personnage::mettreAJour() {
    if (!estVivant) {
        detruire(); 
    }
}

void Personnage::setDirection(float dx, float dy) {
    direction.x = dx;
    direction.y = dy;
}

void Personnage::deplacer(float dt) {
    if (!estVivant) return;
    pos.x += direction.x * vitesse * dt;
    pos.y += direction.y * vitesse * dt;
}

void Personnage::ajusterPosition(float dx, float dy) {
    pos.x += dx;
    pos.y += dy;
}

Rectangle Personnage::getHitbox() const {
    float largeur = min(dim.x, TAILLE_HITBOX_PERSONNAGE);
    float hauteur = min(dim.y, TAILLE_HITBOX_PERSONNAGE);
    return Rectangle(pos.x + (dim.x - largeur) / 2.0f,
                     pos.y + (dim.y - hauteur) / 2.0f,
                     largeur, hauteur);
}

void Personnage::tuer() {
     estVivant = false; 
    
    cout << "[DEBUG] Coup fatal recu, mais le Mode Invincible vous sauve !" << endl;
}

bool Personnage::getEstVivant() const {
    return estVivant;
}

void Personnage::appliquerBonus(int typeBonus) {
    switch (typeBonus) {
        case 1: pointsDeVie++; cout << "Bonus : +1 Vie ! (Total: " << pointsDeVie << ")" << endl; break;
        case 2: nbBombesMax++; cout << "Bonus : +1 Bombe Max !" << endl; break;
        case 3: porteeBombe++; cout << "Bonus : Rayon Explosion +1 !" << endl; break;
        case 4: bouclier = true; cout << "Bonus : BOUCLIER ACTIVE !" << endl; break;
        
        case 5: tempsExplosion = 1.0f; malusActif = true; cout << "MALUS : Bombes ultra-rapides !" << endl; break;
        case 6: tempsExplosion = 8.0f; malusActif = true; cout << "MALUS : Bombes a retardement !" << endl; break;
        case 7: nbBombesMax = 1; malusActif = true; cout << "MALUS : Perte de toutes les bombes supplementaires !" << endl; break;
        case 8: controlesInverses = true; malusActif = true; cout << "MALUS : Controles Inverses !" << endl; break;
    }
}

void Personnage::prendreDegats(int degats) {
    // Phase d'absorption des dégâts par l'état "bouclier"
    if (bouclier) {
        bouclier = false;
        cout << "CLING ! Votre bouclier vous a protege de l'explosion !" << endl;
        return; 
    }

    pointsDeVie -= degats;
    cout << "Aie ! Vies restantes : " << pointsDeVie << endl;
    if (pointsDeVie <= 0) {
        tuer(); // Validation de la condition de destruction
    }
    
    cout << "BOUM ! (Mode invincible : degats ignores)" << endl;
}

// ==========================================
// ACCESSEURS ET MUTATEURS
// ==========================================
int Personnage::getPointsDeVie() const { return pointsDeVie; }
int Personnage::getNbBombesMax() const { return nbBombesMax; }
int Personnage::getPorteeBombe() const { return porteeBombe; }
float Personnage::getTempsExplosion() const { return tempsExplosion; }
bool Personnage::aBouclier() const { return bouclier; }
bool Personnage::aMalusActif() const { return malusActif; }
bool Personnage::aControlesInverses() const { return controlesInverses; }

void Personnage::setBouclierActif(bool etat) {
    bouclier = etat;
}

bool Personnage::aMalusPerteBombes() const { 
    return malusPerteBombes; 
}