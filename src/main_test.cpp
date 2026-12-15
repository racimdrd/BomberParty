#include <iostream>
#include <cassert>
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
    testProfilJoueur();
    
    cout << "========================================" << endl;
    cout << " ✅ TOUS LES TESTS SONT PASSES ! ✅" << endl;
    cout << "========================================" << endl;
    
    return 0;
}