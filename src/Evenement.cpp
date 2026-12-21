#include "Evenement.h"

// Initialisation de l'état des événements au démarrage
Evenement::Evenement() {
    reinitialiser();
    sourisX = sourisY = 0;
    sourisGaucheMaintenue = false;
    touchePressee = SDL_SCANCODE_UNKNOWN;

}

// Réinitialisation complète des états d'entrée utilisateur
void Evenement::reinitialiser() {
    deltaTime = 1.0f / 60.0f;
    quitter = pause = actionValider = clicSouris = sourisGaucheMaintenue = false;
    nouvelleTouche = false;
    touchePressee = SDL_SCANCODE_UNKNOWN;
    
    j1_Haut = j1_Bas = j1_Gauche = j1_Droite = j1_Bombe = false;
    j2_Haut = j2_Bas = j2_Gauche = j2_Droite = j2_Bombe = false;
}