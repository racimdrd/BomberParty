#include <iostream>
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif // WIN32

#include "winTxt.h"
#include "Jeu.h"
#include "MoteurJeu.h"
#include "Evenement.h"
#include "Entite.h" 

#include "Obstacle.h"
#include "Bonus.h"
#include "IA.h"
#include "Bombe.h"
#include "JoueurHumain.h"

void txtAff(WinTXT& win, const Jeu& jeu) {
    const MoteurJeu& moteur = jeu.getMoteur();
    win.clear();

    // On récupère l'unique liste de toutes les entités
    const TableauDynamique& toutes = moteur.getToutesLesEntites();

    for (int i = 0; i < toutes.getTaille(); i++) {
        Entite* e = toutes.getElement(i);
        
        if (e != nullptr && !e->estDetruit()) {
            // On divise par 10 pour passer des coordonnées "pixels" aux cases du terminal
            int x = e->getX() / 10.0f;
            int y = e->getY() / 10.0f;

            // On affiche le bon caractère selon le type d'entité
            if (Obstacle* o = dynamic_cast<Obstacle*>(e)) {
                win.print(x, y, o->estDestructible() ? 'X' : '#');
            } 
            else if (dynamic_cast<Bonus*>(e)) {
                win.print(x, y, '?');
            } 
            else if (dynamic_cast<IA*>(e)) {
                win.print(x, y, 'E');
            } 
            else if (dynamic_cast<Bombe*>(e)) {
                win.print(x, y, 'O');
            } 
            else if (JoueurHumain* jh = dynamic_cast<JoueurHumain*>(e)) {
                win.print(x, y, jh->getIdJoueur() == 1 ? '1' : '2');
            }
        }
    }

    win.draw();
}

void txtBoucle(Jeu & jeu) {
    // Création de la fenêtre texte (on fixe à 40x20 par défaut)
    WinTXT win(40, 20); 

    bool ok = true;
    int c;

    do {
        txtAff(win, jeu);

        #ifdef _WIN32
        Sleep(100);
        #else
        usleep(100000); // 100 ms
        #endif // WIN32

        Evenement ev;
        ev.reinitialiser();
        ev.deltaTime = 0.1f;

        c = win.getCh();
        
        switch (c) {
            case 'x': // Touche 'x' pour quitter la partie proprement
                ok = false;
                ev.quitter = true;
                break;
            case 'z': // Haut
                ev.j1_Haut = true; 
                break;
            case 's': // Bas
                ev.j1_Bas = true; 
                break;
            case 'q': // Gauche 
                ev.j1_Gauche = true; 
                break;
            case 'd': // Droite
                ev.j1_Droite = true; 
                break;
            case ' ': // Poser bombe (Espace)
                ev.j1_Bombe = true; 
                break;
            case '\n': // Touche Entrée
                ev.actionValider = true;
                break;
        }

        // On envoie l'événement au jeu, qui va mettre à jour le moteur
        jeu.update(ev);

    } while (ok);
}