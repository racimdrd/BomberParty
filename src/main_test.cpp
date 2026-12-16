#include <iostream>
#include <cassert>
#include <cmath>
#include <cstdlib>
#include "Bombe.h"
#include "Bonus.h"
#include "Evenement.h"
#include "IA.h"
#include "MoteurJeu.h"
#include "Vecteur2D.h"
#include "Rectangle.h"
#include "ProfilJoueur.h"

using namespace std;

void testVecteur2D() {
    cout << "Test de la classe Vecteur2D..." << endl;
    Vecteur2D v1(10.0f, 20.0f);
    Vecteur2D v2(5.0f, 5.0f);
    
    v1.ajouter(v2);
    assert(v1.x == 15.0f && v1.y == 25.0f); // Échec de l'assertion en cas d'erreur arithmétique
    
    v1.multiplier(2.0f);
    assert(v1.x == 30.0f && v1.y == 50.0f);
    cout << "-> Vecteur2D OK !" << endl;
}

void testRectangle() {
    cout << "Test de la classe Rectangle (Collisions)..." << endl;
    Rectangle r1(0.0f, 0.0f, 10.0f, 10.0f); // Boîte de collision de l'entité principale
    Rectangle r2(5.0f, 5.0f, 10.0f, 10.0f); // Boîte de collision en intersection
    Rectangle r3(20.0f, 20.0f, 10.0f, 10.0f); // Boîte de collision disjointe
    
    assert(r1.intersecte(r2) == true);  // Vérification de l'intersection positive
    assert(r1.intersecte(r3) == false); // Vérification de l'intersection négative
    cout << "-> Rectangle OK !" << endl;
}

void testDeplacementFluideEtGlissementCoin() {
    cout << "Test du déplacement fluide et du glissement de coin..." << endl;
    MoteurJeu moteur;
    moteur.initialiserCarte(2);
    JoueurHumain* joueur = moteur.getJoueurPrincipal();
    Evenement ev;

    float xInitial = joueur->getX();
    ev.j1_Droite = true;
    ev.deltaTime = 1.0f / 60.0f;
    moteur.update(ev);
    assert(joueur->getX() > xInitial);
    assert(joueur->getX() - xInitial < 1.0f);
    assert(joueur->getHitbox().w == 8.0f);

    ev.reinitialiser();
    ev.j1_Bas = true;
    ev.deltaTime = 0.38f;
    moteur.update(ev);
    assert(joueur->getY() > 27.0f && joueur->getY() < 28.0f);

    ev.reinitialiser();
    ev.j1_Droite = true;
    ev.deltaTime = 0.1f;
    moteur.update(ev);
    assert(std::fabs(joueur->getY() - 30.0f) < 0.01f);
    assert(joueur->getX() > 12.0f);

    int viesAvantBonus = joueur->getPointsDeVie();
    moteur.ajouterEntite(new Bonus(
        Vecteur2D(joueur->getX() + 2.0f, joueur->getY() + 2.0f),
        Vecteur2D(10.0f, 10.0f), 1));
    ev.reinitialiser();
    ev.deltaTime = 0.0f;
    moteur.update(ev);
    assert(joueur->getPointsDeVie() == viesAvantBonus + 1);

    ev.j1_Bombe = true;
    moteur.update(ev);
    bool bombeAlignee = false;
    const TableauDynamique& entites = moteur.getToutesLesEntites();
    for (int i = 0; i < entites.getTaille(); i++) {
        if (Bombe* bombe = dynamic_cast<Bombe*>(entites.getElement(i))) {
            if (bombe->getProprietaire() == joueur) {
                bombeAlignee = bombe->getX() == 20.0f && bombe->getY() == 30.0f;
            }
        }
    }
    assert(bombeAlignee);

    ev.reinitialiser();
    ev.j1_Droite = true;
    ev.deltaTime = 0.5f;
    moteur.update(ev);
    assert(joueur->getX() > 20.0f && joueur->getX() < 22.0f);
    cout << "-> Déplacement, glissement, bonus et bombe OK !" << endl;
}

void testIADeplacementContinu() {
    cout << "Test du déplacement continu de l'IA..." << endl;
    MoteurJeu moteur;
    moteur.initialiserCarte(1);
    JoueurHumain* joueur = moteur.getJoueurPrincipal();
    IA* ia = nullptr;
    const TableauDynamique& entites = moteur.getToutesLesEntites();
    for (int i = 0; i < entites.getTaille(); i++) {
        if (IA* candidate = dynamic_cast<IA*>(entites.getElement(i))) {
            ia = candidate;
            break;
        }
    }
    assert(joueur != nullptr && ia != nullptr);

    srand(1);
    Evenement ev;
    ev.j1_Droite = true;
    ev.deltaTime = 0.1f;
    float joueurXInitial = joueur->getX();
    float iaXInitial = ia->getX();
    float iaYInitial = ia->getY();

    moteur.update(ev);

    float deplacementJoueur = joueur->getX() - joueurXInitial;
    float deplacementIA = std::hypot(ia->getX() - iaXInitial, ia->getY() - iaYInitial);
    assert(joueur->getVitesse() == 45.0f);
    assert(ia->getVitesse() == joueur->getVitesse());
    assert(joueur->getHitbox().w == ia->getHitbox().w);
    assert(std::fabs(deplacementJoueur - 4.5f) < 0.01f);
    assert(std::fabs(deplacementIA - deplacementJoueur) < 0.01f);
    cout << "-> L'IA se déplace au même rythme que le joueur !" << endl;
}

void testProfilJoueur() {
    cout << "Test de la classe ProfilJoueur (Economie)..." << endl;
    ProfilJoueur profil;
    profil.ajouterCredits(1, 100);
    assert(profil.getCreditsJ1() == 100);
    
    bool achatReussi = profil.depenserCredits(1, 50);
    assert(achatReussi == true);
    assert(profil.getCreditsJ1() == 50);
    
    bool achatEchoue = profil.depenserCredits(1, 200); // Tentative de transaction avec fonds insuffisants
    assert(achatEchoue == false);
    assert(profil.getCreditsJ1() == 50); // Vérification du maintien du solde initial
    cout << "-> ProfilJoueur OK !" << endl;
}

int main() {
    cout << "========================================" << endl;
    cout << "   LANCEMENT DES TESTS DE REGRESSION    " << endl;
    cout << "========================================" << endl;
    
    testVecteur2D();
    testRectangle();
    testDeplacementFluideEtGlissementCoin();
    testIADeplacementContinu();
    testProfilJoueur();
    
    cout << "========================================" << endl;
    cout << " ✅ TOUS LES TESTS SONT PASSES ! ✅" << endl;
    cout << "========================================" << endl;
    
    return 0;
}