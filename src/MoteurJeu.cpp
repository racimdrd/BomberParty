#include "MoteurJeu.h"
#include "Entite.h"
#include "Obstacle.h"
#include "Bonus.h"
#include "Bombe.h"
#include "IA.h"
#include "JoueurHumain.h"
#include <iostream>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <string>

using namespace std;

MoteurJeu::MoteurJeu() {
    toutesLesEntites.viderEtDetruire();
    partieTerminee = false;
    srand(time(NULL)); 
}

MoteurJeu::~MoteurJeu() {
    toutesLesEntites.viderEtDetruire(); 
}

void MoteurJeu::initialiserCarte(int mode) {
    // Libération des ressources mémoire et réinitialisation
    toutesLesEntites.viderEtDetruire();
    joueurPrincipal = nullptr;
    joueurSecondaire = nullptr;
    
    modeActuel = mode;
    partieTerminee = false;

    // Instanciation du nouvel environnement de jeu
    genererActeurs(modeActuel); 
    genererGrille();            
}

void MoteurJeu::update(const Evenement& ev) {
    if (partieTerminee) return;
    
    gererActionJoueur(joueurPrincipal, ev, ev.j1_Bombe, ev.j1_Haut || ev.j1_Bas || ev.j1_Gauche || ev.j1_Droite);
    gererActionJoueur(joueurSecondaire, ev, ev.j2_Bombe, ev.j2_Haut || ev.j2_Bas || ev.j2_Gauche || ev.j2_Droite);
    
    gererRamassageBonus();
    mettreAJourMobiles();
    nettoyerEntitesMortes();
}

void MoteurJeu::genererGrille() {
    ifstream fichier("data/cartes/niveau1.txt"); 
    
    if (!fichier.is_open()) {
        cout << "Erreur d'E/S : Échec du chargement du fichier de niveau data/cartes/niveau1.txt" << endl;
        return; 
    }

    string ligne;
    int y = 0; 
    Vecteur2D tailleCase(10.0f, 10.0f);

    while (getline(fichier, ligne) && y < 12) {
        for (size_t x = 0; x < ligne.length() && x < 25; x++) {            
            char lettre = ligne[x];
            Vecteur2D positionBloc(x * 10.0f, y * 10.0f);
            
            if (lettre == '#') ajouterEntite(new Obstacle(positionBloc, tailleCase, false)); // Obstacle statique
            else if (lettre == '&') ajouterEntite(new Obstacle(positionBloc, tailleCase, true));  // Obstacle dynamique
        }
        y++; 
    }
    fichier.close(); 
}

void MoteurJeu::genererActeurs(int modeJeu) {
    joueurPrincipal = new JoueurHumain(Vecteur2D(10.0f, 10.0f), Vecteur2D(10.0f, 10.0f), 10.0f, 1);
    ajouterEntite(joueurPrincipal);
    
    if (modeJeu == 1 || modeJeu == 3) {
        ajouterEntite(new IA(Vecteur2D(230.0f, 100.0f), Vecteur2D(10.0f, 10.0f), 1.0f, 3, this)); 
    } 
    else if (modeJeu == 2 || modeJeu == 4) {
        joueurSecondaire = new JoueurHumain(Vecteur2D(230.0f, 100.0f), Vecteur2D(10.0f, 10.0f), 10.0f, 2);
        ajouterEntite(joueurSecondaire);
    }
}

void MoteurJeu::gererActionJoueur(JoueurHumain* joueur, const Evenement& ev, bool veutPoserBombe, bool seDeplace) {
    // Contrôle d'état de l'entité (Early return)
    if (!joueur || !joueur->getEstVivant()) return;

    joueur->gererTouches(ev); 
    if (veutPoserBombe) joueur->poserBombe(this);
    
    if (seDeplace) {
        Rectangle ancienneHitbox = joueur->getHitbox(); 
        joueur->deplacer(1.0f);                         
        
        // Résolution de collision : annulation du vecteur de déplacement
        if (testerCollisions(joueur->getHitbox(), joueur, &ancienneHitbox)) {
            joueur->deplacer(-1.0f); 
        }
    }
}

void MoteurJeu::gererRamassageBonus() {
    for (int i = 0; i < toutesLesEntites.getTaille(); i++) {
        if (Bonus* b = dynamic_cast<Bonus*>(toutesLesEntites.getElement(i))) {
            if (b->estDetruit()) continue;
            
            JoueurHumain* joueurs[2] = {joueurPrincipal, joueurSecondaire};
            for (JoueurHumain* j : joueurs) {
                if (j && !j->estDetruit() && j->getHitbox().intersecte(b->getHitbox())) {
                    j->appliquerBonus(b->getType()); 
                    b->detruire();
                    break; 
                }
            }
        }
    }
}


void MoteurJeu::mettreAJourMobiles() {
    for (int i = 0; i < toutesLesEntites.getTaille(); i++) {
        Entite* e = toutesLesEntites.getElement(i);
        if (e && !e->estDetruit()) {
            e->mettreAJour(); 
        }
    }
}

void MoteurJeu::ajouterEntite(Entite* e) {
    if (e) toutesLesEntites.ajouterElement(e);
}

bool MoteurJeu::testerCollisions(const Rectangle& rectA_Tester, const Entite* entiteIgnoree, const Rectangle* ancienneHitbox) const {
    // Vérification des limites (Bounding Box)
    if (rectA_Tester.x < 0 || rectA_Tester.y < 0 || rectA_Tester.x >= 250 || rectA_Tester.y >= 120) return true; 
    
    for (int i = 0; i < toutesLesEntites.getTaille(); i++) {
        Entite* e = toutesLesEntites.getElement(i);
        
        if (e && !e->estDetruit() && e != entiteIgnoree && e->estSolide()) {
            if (rectA_Tester.intersecte(e->getHitbox())) {
                
                // Tolérance d'intersection initiale post-instanciation (Bombe/Joueur)
                if (dynamic_cast<Bombe*>(e) && ancienneHitbox) {
                    if (ancienneHitbox->intersecte(e->getHitbox())) {
                        continue; 
                    }
                }
                return true; // Interférence de hitbox avérée
            }
        }
    }
    return false;
}

void MoteurJeu::nettoyerEntitesMortes() {
    for (int i = toutesLesEntites.getTaille() - 1; i >= 0; i--) {
        Entite* e = toutesLesEntites.getElement(i);
        if (e && e->estDetruit()) {
            
            if (Bombe* b = dynamic_cast<Bombe*>(e)) {
                b->exploser(this); 
            } 
            
            // Génération d'entité Bonus post-destruction selon la probabilité
            if (Obstacle* o = dynamic_cast<Obstacle*>(e)) {
                if (o->estDestructible() && (modeActuel == 3 || modeActuel == 4) && (rand() % 100 < 80)) {
                    ajouterEntite(new Bonus(Vecteur2D(e->getX(), e->getY()), Vecteur2D(10, 10), (rand() % 8) + 1));
                }
            }
            
            if (e == joueurPrincipal) joueurPrincipal = nullptr;
            if (e == joueurSecondaire) joueurSecondaire = nullptr;
            
            delete e; 
            toutesLesEntites.supprimerElement(i); 
        }
    }
}

int MoteurJeu::getEtatPartie() const {
    bool iaV = false; 
    int nbJ = 0;
    
    for(int i = 0; i < toutesLesEntites.getTaille(); i++) {
        if(dynamic_cast<JoueurHumain*>(toutesLesEntites.getElement(i))) nbJ++;
        if(dynamic_cast<IA*>(toutesLesEntites.getElement(i))) iaV = true;
    }
    
    if (modeActuel == 1 || modeActuel == 3) { // Conditions de victoire (Mode PvE)
        if (nbJ == 0) return 2; 
        if (!iaV) return 1; 
    } 
    else { // Conditions de victoire (Mode PvP)
        if (nbJ <= 1) {
            if (nbJ == 0) return 2; // Résolution de l'égalité (Draw)
            
            if (joueurPrincipal && !joueurPrincipal->estDetruit()) return 1; // Condition de victoire Joueur 1 remplie
            if (joueurSecondaire && !joueurSecondaire->estDetruit()) return 3; // Condition de victoire Joueur 2 remplie
        }
    }
    return 0; // Maintien de la boucle de jeu
}