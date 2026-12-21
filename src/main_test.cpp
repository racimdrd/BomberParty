#include <iostream>
#include <cassert>
#include <cmath>
#include <cstdlib>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <thread>
#include "Bombe.h"
#include "Bonus.h"
#include "Configuration.h"
#include "Evenement.h"
#include "IA.h"
#include "Jeu.h"
#include "MoteurJeu.h"
#include "Vecteur2D.h"
#include "Rectangle.h"
#include "ProfilJoueur.h"
#include "Obstacle.h"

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

void testDifficultesIA() {
    cout << "Test des niveaux de difficulté de l'IA..." << endl;

    Jeu jeuTerminal(1);
    assert(jeuTerminal.getDifficulteIA() == DifficulteIA::NORMAL);
    assert(jeuTerminal.getMoteur().getDifficulteIA() == DifficulteIA::NORMAL);
    IA* iaTerminal = nullptr;
    const TableauDynamique& entitesTerminal = jeuTerminal.getMoteur().getToutesLesEntites();
    for (int i = 0; i < entitesTerminal.getTaille(); i++) {
        if (IA* candidate = dynamic_cast<IA*>(entitesTerminal.getElement(i))) {
            iaTerminal = candidate;
            break;
        }
    }
    assert(iaTerminal != nullptr && iaTerminal->getDifficulte() == DifficulteIA::NORMAL);
    assert(iaTerminal->getVitesse() == 45.0f);

    MoteurJeu moteur;
    auto trouverIA = [&moteur]() {
        const TableauDynamique& entites = moteur.getToutesLesEntites();
        for (int i = 0; i < entites.getTaille(); i++) {
            if (IA* ia = dynamic_cast<IA*>(entites.getElement(i))) return ia;
        }
        return static_cast<IA*>(nullptr);
    };

    moteur.initialiserCarte(1, DifficulteIA::FACILE);
    IA* facile = trouverIA();
    assert(facile != nullptr);
    assert(facile->getDifficulte() == DifficulteIA::FACILE);
    assert(facile->getParametres().intervalleDecision.count() == 600);
    assert(facile->getParametres().probabiliteDeplacementAleatoire == 25);
    assert(facile->getParametres().probabilitePoseBombeObstacle == 35);
    assert(facile->getParametres().margeDetectionDanger == 5.0f);
    assert(facile->getParametres().rayonDetectionBonus == 20.0f);
    assert(facile->getParametres().collecteBonus);
    assert(facile->getVitesse() == 45.0f);

    moteur.initialiserCarte(1, DifficulteIA::NORMAL);
    IA* normal = trouverIA();
    assert(normal != nullptr);
    assert(normal->getDifficulte() == DifficulteIA::NORMAL);
    assert(normal->getParametres().intervalleDecision.count() == 250);
    assert(normal->getParametres().probabiliteDeplacementAleatoire == 0);
    assert(normal->getParametres().rayonDetectionBonus == 40.0f);
    assert(normal->getParametres().collecteBonus);
    assert(normal->getVitesse() == 45.0f);
    float distancePoseBombeNormale = normal->getParametres().distancePoseBombe;

    moteur.initialiserCarte(1, DifficulteIA::DIFFICILE);
    IA* difficile = trouverIA();
    assert(difficile != nullptr);
    assert(difficile->getDifficulte() == DifficulteIA::DIFFICILE);
    assert(difficile->getParametres().intervalleDecision.count() == 80);
    assert(difficile->getParametres().anticipationExplosion);
    assert(difficile->getParametres().collecteBonus);
    assert(difficile->getParametres().rayonDetectionBonus == 70.0f);
    assert(difficile->getParametres().probabilitePoseBombeDistante == 0);
    assert(difficile->getVitesse() == 45.0f);
    assert(difficile->getParametres().distancePoseBombe
           > distancePoseBombeNormale);

    Evenement ev;
    ev.deltaTime = 0.1f;
    moteur.update(ev);
    int bombesAuSpawn = 0;
    const TableauDynamique& entitesSpawn = moteur.getToutesLesEntites();
    for (int i = 0; i < entitesSpawn.getTaille(); i++) {
        if (dynamic_cast<Bombe*>(entitesSpawn.getElement(i))) bombesAuSpawn++;
    }
    assert(bombesAuSpawn == 0);

    Menu menu;
    menu.setEtatMenu(9);
    menu.chargerBoutonsChoixDifficulteIA();
    assert(menu.getBoutons().size() == 4);
    assert(menu.getBoutons()[0].texte == "FACILE");
    assert(menu.getBoutons()[1].texte == "NORMAL");
    assert(menu.getBoutons()[2].texte == "DIFFICILE");
    menu.chargerBoutonsChoixTheme("DIFFICILE");
    assert(menu.getTitreActuel().find("DIFFICILE") != string::npos);

    cout << "-> Les trois difficultés et leurs paramètres sont distincts !" << endl;
}

void testIADifficileCollecteBonus() {
    cout << "Test de la collecte de bonus par l'IA difficile..." << endl;
    MoteurJeu moteur;
    moteur.initialiserCarte(3, DifficulteIA::DIFFICILE);

    IA* ia = nullptr;
    const TableauDynamique& entites = moteur.getToutesLesEntites();
    for (int i = 0; i < entites.getTaille(); i++) {
        if (IA* candidate = dynamic_cast<IA*>(entites.getElement(i))) {
            ia = candidate;
            break;
        }
    }
    assert(ia != nullptr);

    int viesInitiales = ia->getPointsDeVie();
    moteur.ajouterEntite(new Bonus(
        Vecteur2D(220.0f, 100.0f), Vecteur2D(10.0f, 10.0f), 1));

    Evenement ev;
    ev.deltaTime = 0.1f;
    moteur.update(ev);
    assert(ia->getX() < 230.0f);

    ev.deltaTime = 0.0f;
    moteur.update(ev);
    assert(ia->getPointsDeVie() == viesInitiales + 1);
    cout << "-> L'IA difficile rejoint et ramasse un bonus sûr !" << endl;
}

void testIARamasseTousLesBonusEtMalus() {
    cout << "Test du ramassage de tous les effets par l'IA..." << endl;
    MoteurJeu moteur;
    moteur.initialiserCarte(2);
    IA* ia = new IA(Vecteur2D(200.0f, 100.0f), Vecteur2D(10.0f, 10.0f),
                    45.0f, &moteur, DifficulteIA::FACILE);
    moteur.ajouterEntite(ia);

    Evenement ev;
    ev.deltaTime = 0.0f;
    for (int type = 1; type <= 8; type++) {
        moteur.ajouterEntite(new Bonus(
            Vecteur2D(200.0f, 100.0f), Vecteur2D(10.0f, 10.0f), type));
        moteur.update(ev);

        switch (type) {
            case 1: assert(ia->getPointsDeVie() == 2); break;
            case 2: assert(ia->getNbBombesMax() == 2); break;
            case 3: assert(ia->getPorteeBombe() == 3); break;
            case 4: assert(ia->aBouclier()); break;
            case 5: assert(ia->getTempsExplosion() == 1.0f); break;
            case 6: assert(ia->getTempsExplosion() == 8.0f); break;
            case 7: assert(ia->getNbBombesMax() == 1); break;
            case 8: assert(ia->aControlesInverses()); break;
        }
    }

    assert(ia->getPointsDeVie() == 2);
    assert(ia->getNbBombesMax() == 1);
    assert(ia->getPorteeBombe() == 3);
    assert(ia->aBouclier());
    assert(ia->getTempsExplosion() == 8.0f);
    assert(ia->aControlesInverses());
    cout << "-> Bonus et malus appliqués à l'IA !" << endl;
}

void testIADetourneUnMalus() {
    cout << "Test d'évitement des malus par l'IA..." << endl;
    MoteurJeu moteur;
    moteur.initialiserCarte(2, DifficulteIA::DIFFICILE);
    IA* ia = new IA(Vecteur2D(50.0f, 10.0f), Vecteur2D(10.0f, 10.0f),
                    45.0f, &moteur, DifficulteIA::DIFFICILE);
    moteur.ajouterEntite(ia);
    moteur.ajouterEntite(new Bonus(
        Vecteur2D(30.0f, 10.0f), Vecteur2D(10.0f, 10.0f), 5));

    Evenement ev;
    ev.deltaTime = 0.0f;
    moteur.update(ev);

    assert(ia->aUneDestination());
    assert(std::fabs(ia->getDestination().y - 10.0f) > 0.01f);
    cout << "-> L'IA choisit un détour plutôt qu'un malus !" << endl;
}

void testIATraverseMalusPourFuirUneBombe() {
    cout << "Test de priorité à la survie face à un malus..." << endl;
    MoteurJeu moteur;
    moteur.initialiserCarte(2, DifficulteIA::DIFFICILE);
    IA* ia = new IA(Vecteur2D(50.0f, 10.0f), Vecteur2D(10.0f, 10.0f),
                    45.0f, &moteur, DifficulteIA::DIFFICILE);
    moteur.ajouterEntite(ia);
    moteur.ajouterEntite(new Obstacle(
        Vecteur2D(40.0f, 10.0f), Vecteur2D(10.0f, 10.0f), false));
    moteur.ajouterEntite(new Obstacle(
        Vecteur2D(60.0f, 10.0f), Vecteur2D(10.0f, 10.0f), false));
    moteur.ajouterEntite(new Bonus(
        Vecteur2D(50.0f, 20.0f), Vecteur2D(10.0f, 10.0f), 5));
    moteur.ajouterEntite(new Bombe(
        Vecteur2D(50.0f, 10.0f), Vecteur2D(10.0f, 10.0f), 2.0f, 1, nullptr));

    Evenement ev;
    ev.deltaTime = 0.1f;
    moteur.update(ev);

    assert(ia->aUneDestination());
    assert(std::fabs(ia->getDestination().x - 50.0f) < 0.01f);
    assert(std::fabs(ia->getDestination().y - 20.0f) < 0.01f);
    assert(ia->getY() > 10.0f);
    ev.deltaTime = 0.0f;
    moteur.update(ev);
    assert(ia->getTempsExplosion() == 1.0f);
    cout << "-> L'IA traverse le malus pour rejoindre une case sûre !" << endl;
}

void testIADifficileRefuseBombeSuicidaire() {
    cout << "Test anti-suicide dans un cul-de-sac..." << endl;
    MoteurJeu moteur;
    moteur.initialiserCarte(2);

    moteur.ajouterEntite(new Obstacle(Vecteur2D(30.0f, 10.0f), Vecteur2D(10.0f, 10.0f), false));
    moteur.ajouterEntite(new IA(
        Vecteur2D(20.0f, 10.0f), Vecteur2D(10.0f, 10.0f), 45.0f,
        &moteur, DifficulteIA::DIFFICILE));

    Evenement ev;
    ev.deltaTime = 0.1f;
    moteur.update(ev);

    int bombes = 0;
    const TableauDynamique& entites = moteur.getToutesLesEntites();
    for (int i = 0; i < entites.getTaille(); i++) {
        if (dynamic_cast<Bombe*>(entites.getElement(i))) bombes++;
    }
    assert(bombes == 0);
    cout << "-> Aucune bombe n'est posée sans sortie sûre !" << endl;
}

void testIADifficileSurvitASaBombe() {
    cout << "Test de fuite après pose d'une bombe..." << endl;
    MoteurJeu moteur;
    moteur.initialiserCarte(2);
    moteur.ajouterEntite(new IA(
        Vecteur2D(20.0f, 10.0f), Vecteur2D(10.0f, 10.0f), 45.0f,
        &moteur, DifficulteIA::DIFFICILE));

    IA* ia = nullptr;
    const TableauDynamique& entites = moteur.getToutesLesEntites();
    for (int i = 0; i < entites.getTaille(); i++) {
        if (IA* candidate = dynamic_cast<IA*>(entites.getElement(i))) {
            ia = candidate;
            break;
        }
    }
    assert(ia != nullptr);

    Evenement ev;
    ev.deltaTime = 0.1f;
    moteur.update(ev);

    int bombes = 0;
    for (int i = 0; i < entites.getTaille(); i++) {
        if (dynamic_cast<Bombe*>(entites.getElement(i))) bombes++;
    }
    assert(bombes == 1);
    moteur.ajouterEntite(new Bonus(
        Vecteur2D(50.0f, 30.0f), Vecteur2D(10.0f, 10.0f), 1));

    for (int i = 0; i < 20 && ia->getX() < 50.0f; i++) {
        std::this_thread::sleep_for(std::chrono::milliseconds(90));
        moteur.update(ev);
    }
    assert(ia->getX() >= 50.0f);
    assert(std::fabs(ia->getY() - 10.0f) < 0.01f);

    ev.deltaTime = 0.05f;
    for (int i = 0; i < 65; i++) moteur.update(ev);

    bool iaToujoursEnVie = false;
    for (int i = 0; i < entites.getTaille(); i++) {
        if (dynamic_cast<IA*>(entites.getElement(i))) iaToujoursEnVie = true;
    }
    assert(iaToujoursEnVie);
    cout << "-> L'IA atteint une case sûre avant sa propre explosion !" << endl;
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

void testSauvegardeChargementConfiguration() {
    cout << "Test de sauvegarde et chargement de la configuration..." << endl;
    const string chemin = "data/sauvegardes/config_test.txt";
    std::remove(chemin.c_str());

    Configuration configuration;
    assert(!configuration.charger(chemin));
    assert(configuration.musiqueActive && configuration.effetsActifs);
    assert(configuration.volumeMusique == 80 && configuration.volumeEffets == 80);
    assert(configuration.getTouche(ActionTouche::J1_HAUT) == SDL_SCANCODE_W);
    assert(configuration.getTouche(ActionTouche::PAUSE) == SDL_SCANCODE_P);

    configuration.musiqueActive = false;
    configuration.effetsActifs = false;
    configuration.volumeMusique = 30;
    configuration.volumeEffets = 60;
    assert(configuration.definirTouche(ActionTouche::J1_HAUT, SDL_SCANCODE_I));
    assert(configuration.sauvegarder(chemin));

    Configuration rechargee;
    assert(rechargee.charger(chemin));
    assert(!rechargee.musiqueActive && !rechargee.effetsActifs);
    assert(rechargee.volumeMusique == 30 && rechargee.volumeEffets == 60);
    assert(rechargee.getTouche(ActionTouche::J1_HAUT) == SDL_SCANCODE_I);
    std::remove(chemin.c_str());
    cout << "-> Sauvegarde et chargement de la configuration OK !" << endl;
}

void testConfigurationCorrompueEtConflitTouches() {
    cout << "Test du fallback et des conflits de touches..." << endl;
    const string chemin = "data/sauvegardes/config_test.txt";
    {
        std::ofstream fichier(chemin);
        fichier << "version 1\nmusiqueActive 2\n";
    }

    Configuration configuration;
    assert(!configuration.charger(chemin));
    assert(configuration.musiqueActive && configuration.effetsActifs);
    assert(configuration.volumeMusique == 80 && configuration.volumeEffets == 80);
    assert(configuration.getTouche(ActionTouche::J1_HAUT) == SDL_SCANCODE_W);

    SDL_Scancode toucheInitiale = configuration.getTouche(ActionTouche::J1_GAUCHE);
    assert(!configuration.definirTouche(ActionTouche::J1_GAUCHE, SDL_SCANCODE_W));
    assert(configuration.getTouche(ActionTouche::J1_GAUCHE) == toucheInitiale);
    assert(configuration.definirTouche(ActionTouche::J1_GAUCHE, SDL_SCANCODE_Q));
    std::remove(chemin.c_str());
    cout << "-> Valeurs par défaut et détection de conflit OK !" << endl;
}

void testErgonomieMenuParametres() {
    cout << "Test des commandes du menu Paramètres..." << endl;
    Menu menu;
    menu.setEtatMenu(0);
    menu.chargerBoutonsPrincipal();
    bool engrenagePresent = false;
    bool boutonParametresCentral = false;
    for (const Bouton& bouton : menu.getBoutons()) {
        engrenagePresent = engrenagePresent
            || (bouton.id == 5 && bouton.x > 1500 && bouton.y < 100);
        boutonParametresCentral = boutonParametresCentral
            || bouton.texte == "PARAMETRES";
    }
    assert(engrenagePresent && !boutonParametresCentral);

    Configuration configuration;
    menu.chargerBoutonsParametres(configuration);
    assert(menu.sliderVolumeSousSouris(
        Menu::SLIDER_MUSIQUE_X, Menu::SLIDER_Y) == Menu::SLIDER_MUSIQUE);
    assert(menu.sliderVolumeSousSouris(
        Menu::SLIDER_EFFETS_X, Menu::SLIDER_Y) == Menu::SLIDER_EFFETS);
    assert(menu.volumeDepuisSouris(
        Menu::SLIDER_MUSIQUE, Menu::SLIDER_MUSIQUE_X) == 0);
    assert(menu.volumeDepuisSouris(
        Menu::SLIDER_MUSIQUE,
        Menu::SLIDER_MUSIQUE_X + Menu::SLIDER_LARGEUR) == 100);

    const Bouton* reinitialiser = nullptr;
    const Bouton* retour = nullptr;
    for (const Bouton& bouton : menu.getBoutons()) {
        if (bouton.id == 531) reinitialiser = &bouton;
        if (bouton.id == 532) retour = &bouton;
    }
    assert(reinitialiser && retour);
    assert(reinitialiser->x + reinitialiser->w < retour->x);
    assert(reinitialiser->texte == "REINITIALISER");
    cout << "-> Engrenage, sliders et boutons espacés OK !" << endl;
}

int main() {
    cout << "========================================" << endl;
    cout << "   LANCEMENT DES TESTS DE REGRESSION    " << endl;
    cout << "========================================" << endl;
    
    testVecteur2D();
    testRectangle();
    testDeplacementFluideEtGlissementCoin();
    testIADeplacementContinu();
    testDifficultesIA();
    testIADifficileCollecteBonus();
    testIARamasseTousLesBonusEtMalus();
    testIADetourneUnMalus();
    testIATraverseMalusPourFuirUneBombe();
    testIADifficileRefuseBombeSuicidaire();
    testIADifficileSurvitASaBombe();
    testSauvegardeChargementConfiguration();
    testConfigurationCorrompueEtConflitTouches();
    testErgonomieMenuParametres();
    testProfilJoueur();
    
    cout << "========================================" << endl;
    cout << " ✅ TOUS LES TESTS SONT PASSES ! ✅" << endl;
    cout << "========================================" << endl;
    
    return 0;
}