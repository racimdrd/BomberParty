#include "Jeu.h"
#include "txtJeu.h" 

int main() {
    Jeu jeu(1); // Initialisation du moteur logique (Mode par défaut: 1)
    txtBoucle(jeu);
    return 0;
}