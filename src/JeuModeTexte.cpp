#include "JeuModeTexte.h"
#include "Jeu.h"
#include "MoteurJeu.h"
#include "Obstacle.h"
#include "Bonus.h"
#include "IA.h"
#include "Bombe.h"
#include "JoueurHumain.h"
#include <iostream>
#include <cstdlib> 

using namespace std;

void JeuModeTexte::afficherConsole() {
    // 1. Initialisation du buffer d'affichage texte
    char grille[25][12];
    for (int y = 0; y < 12; y++) {
        for (int x = 0; x < 25; x++) {
            grille[x][y] = ' '; // Caractère par défaut (vide)
        }
    }

    // 2. Accès au registre des entités actives
    const TableauDynamique& toutes = moteur->getToutesLesEntites();

    // 3. Projection spatiale des entités sur la grille
    for (int i = 0; i < toutes.getTaille(); i++) {
        Entite* e = toutes.getElement(i);
        
        if (e != nullptr && !e->estDetruit()) {
            int x = e->getX() / 10.0f;
            int y = e->getY() / 10.0f;

            // Vérification des limites de l'espace de rendu
            if (x >= 0 && x < 25 && y >= 0 && y < 12) {
                if (Obstacle* o = dynamic_cast<Obstacle*>(e)) {
                    grille[x][y] = o->estDestructible() ? 'X' : '#';
                } 
                else if (dynamic_cast<Bonus*>(e)) {
                    grille[x][y] = '?';
                } 
                else if (dynamic_cast<IA*>(e)) {
                    grille[x][y] = 'E';
                } 
                else if (dynamic_cast<Bombe*>(e)) {
                    grille[x][y] = 'O';
                } 
                else if (JoueurHumain* jh = dynamic_cast<JoueurHumain*>(e)) {
                    grille[x][y] = jh->getIdJoueur() == 1 ? '1' : '2';
                }
            }
        }
    }

    // 4. Rafraîchissement de la sortie console
    system("clear"); // Effacement du tampon de la console
    
    // Rendu de la limite supérieure
    for (int x = 0; x < 27; x++) cout << "-";
    cout << endl;

    for (int y = 0; y < 12; y++) {
        cout << "|"; // Rendu des limites latérales et du contenu
        for (int x = 0; x < 25; x++) {
            cout << grille[x][y];
        }
        cout << "|" << endl; // Clôture de la ligne
    }

    // Rendu de la limite inférieure
    for (int x = 0; x < 27; x++) cout << "-";
    cout << endl;
}