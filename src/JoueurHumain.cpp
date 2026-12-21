#include "JoueurHumain.h"
#include "Bombe.h"
#include "MoteurJeu.h"
#include <cmath>
#include <iostream>

using namespace std;

JoueurHumain::JoueurHumain(Vecteur2D position, Vecteur2D dimension, float vit, int id)
    : Personnage(position, dimension, vit) 
{
    idJoueur = id;
}

void JoueurHumain::gererTouches(const Evenement& ev) {
    if (!estVivant) return;
    setDirection(0.0f, 0.0f);

    // Lecture des commandes selon l'identifiant du joueur
    bool haut = (idJoueur == 1) ? ev.j1_Haut : ev.j2_Haut;
    bool bas = (idJoueur == 1) ? ev.j1_Bas : ev.j2_Bas;
    bool gauche = (idJoueur == 1) ? ev.j1_Gauche : ev.j2_Gauche;
    bool droite = (idJoueur == 1) ? ev.j1_Droite : ev.j2_Droite;

    // Application du modificateur d'état (Malus d'inversion)
    if (controlesInverses) {
        swap(haut, bas);
        swap(gauche, droite);
    }

    // Mise à jour du vecteur de direction et de l'orientation visuelle
    if (haut) { setDirection(0.0f, -1.0f); regard = 1; }
    else if (bas) { setDirection(0.0f, 1.0f); regard = 0; }
    else if (gauche) { setDirection(-1.0f, 0.0f); regard = 3; }
    else if (droite) { setDirection(1.0f, 0.0f); regard = 2; }
}

int JoueurHumain::compterBombesActives(MoteurJeu* moteur) const {
    int bombesActives = 0;
    
    const TableauDynamique& toutes = moteur->getToutesLesEntites();
    
    for (int i = 0; i < toutes.getTaille(); i++) {
        Bombe* b = dynamic_cast<Bombe*>(toutes.getElement(i));
        if (b != nullptr && !b->estDetruit()
            && b->getIdProprietaire() == idJoueur) {
            bombesActives++;
        }
    }
    return bombesActives;
}

void JoueurHumain::poserBombe(MoteurJeu* moteur) {
    if (!estVivant) return;

    if (compterBombesActives(moteur) < nbBombesMax) {
        Vecteur2D posBombe(
            floor((pos.x + dim.x / 2.0f) / 10.0f) * 10.0f,
            floor((pos.y + dim.y / 2.0f) / 10.0f) * 10.0f);
        Bombe* nouvelleBombe = new Bombe(posBombe, Vecteur2D(10.0f, 10.0f), getTempsExplosion(), porteeBombe, this);
        moteur->ajouterEntite(nouvelleBombe);
    }
}

void JoueurHumain::appliquerBonus(int type) {
    if (type == 1) { pointsDeVie++; cout << "+1 Vie !" << endl; }
    else if (type == 2) { nbBombesMax++; cout << "+1 Bombe Max ! (" << nbBombesMax << ")" << endl; }
    else if (type == 3) { porteeBombe = min(porteeBombe + 1, 6); cout << "Rayon augmente !" << endl; }
    else if (type == 4) { bouclier = true; cout << "Bouclier active !" << endl; }
    else if (type >= 5 && type <= 8) { // Application des altérations d'état négatives
        timerMalus = 5.0f;
        malusActif = true;
        if (type == 5) { tempsExplosion = 1.5f; cout << "MALUS : Rapide !" << endl; }
        else if (type == 6) { tempsExplosion = 6.0f; cout << "MALUS : Lent !" << endl; }
        else if (type == 7) { nbBombesMax = 1; cout << "MALUS : Perte bombes !" << endl; }
        else if (type == 8) { controlesInverses = true; cout << "MALUS : Inverses !" << endl; }
    }
}

void JoueurHumain::mettreAJour() {
    Personnage::mettreAJour(); 

    // Décrémentation du chronomètre des altérations d'état
    if (timerMalus > 0.0f) {
        timerMalus -= 0.016f; 

        if (timerMalus <= 0.0f) {
            timerMalus = 0.0f;
            controlesInverses = false;
            tempsExplosion = 3.0f; // Restauration de la valeur par défaut
            malusPerteBombes = false; // Réinitialisation de sécurité
            malusActif = false;
            cout << "Fini le malus !" << endl;
        }
    }
}

void JoueurHumain::reagirExplosion() {
    if (bouclier) {
        bouclier = false; // Absorption des dégâts par le bouclier
    } else {
        pointsDeVie--; // Décrémentation des points de vie
        
        if (pointsDeVie <= 0) {
            detruire(); // Destruction de l'entité si les points de vie sont épuisés
        } 
    }
}