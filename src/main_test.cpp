#include <iostream>
#include <cassert>
#include <cmath>
#include <cstdlib>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <thread>
#include <vector>
#include "Bombe.h"
#include "Bonus.h"
#include "Configuration.h"
#include "Evenement.h"
#include "IA.h"
#include "Jeu.h"
#include "MoteurJeu.h"
#include "Personnage.h"
#include "Vecteur2D.h"
#include "Rectangle.h"
#include "ProfilJoueur.h"
#include "Obstacle.h"
#include "Records.h"

using namespace std;

const string CHEMIN_RECORDS_TEST = "/tmp/bomberparty_records_test.txt";
const string CHEMIN_RECORDS_REVANCHE_TEST =
    "/tmp/bomberparty_records_revanche_test.txt";
const string CHEMIN_RECORDS_REVANCHE_4J_TEST =
    "/tmp/bomberparty_records_revanche_4j_test.txt";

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
            if (bombe->getIdProprietaire() == joueur->getIdJoueur()) {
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

    Jeu jeuTerminal(1, DifficulteIA::NORMAL, CHEMIN_RECORDS_TEST);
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
    bool recordsPresent = false;
    bool boutonParametresCentral = false;
    for (const Bouton& bouton : menu.getBoutons()) {
        engrenagePresent = engrenagePresent
            || (bouton.id == 5 && bouton.x > 1500 && bouton.y < 100);
        recordsPresent = recordsPresent
            || (bouton.id == 6 && bouton.texte == "RECORDS");
        boutonParametresCentral = boutonParametresCentral
            || bouton.texte == "PARAMETRES";
    }
    assert(engrenagePresent && recordsPresent && !boutonParametresCentral);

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

    menu.chargerBoutonsChoixNombreIA(2);
    assert(menu.getEtatMenu() == 15);
    bool choixUneIA = false;
    bool choixDeuxIA = false;
    bool choixTroisIA = false;
    for (const Bouton& bouton : menu.getBoutons()) {
        choixUneIA = choixUneIA || bouton.id == 90;
        choixDeuxIA = choixDeuxIA
            || (bouton.id == 91 && bouton.texte == "[ 2 IA (3 COMBATTANTS) ]");
        choixTroisIA = choixTroisIA || bouton.id == 92;
    }
    assert(choixUneIA && choixDeuxIA && choixTroisIA);

    menu.chargerBoutonsChoixCarteFormat(2, 3);
    assert(menu.getEtatMenu() == 11);
    bool niveauSelectionne = false;
    bool formatSelectionne = false;
    bool boutonDemarrer = false;
    bool niveau3DansLeBlocCentre = false;
    bool actionPrincipaleEspacee = false;
    for (const Bouton& bouton : menu.getBoutons()) {
        niveauSelectionne = niveauSelectionne
            || (bouton.id == 61 && bouton.texte == "[ NIVEAU 2 ]");
        formatSelectionne = formatSelectionne
            || (bouton.id == 65 && bouton.texte == "[ BO5 ]");
        boutonDemarrer = boutonDemarrer || bouton.id == 66;
        niveau3DansLeBlocCentre = niveau3DansLeBlocCentre
            || (bouton.id == 62 && bouton.x + bouton.w < 1400);
        actionPrincipaleEspacee = actionPrincipaleEspacee
            || (bouton.id == 66 && bouton.y > 525);
    }
    assert(niveauSelectionne && formatSelectionne && boutonDemarrer);
    assert(niveau3DansLeBlocCentre && actionPrincipaleEspacee);

    menu.chargerBoutonsFin();
    assert(menu.getEtatMenu() == 12);
    bool boutonRevanche = false;
    for (const Bouton& bouton : menu.getBoutons()) {
        boutonRevanche = boutonRevanche
            || (bouton.id == 20 && bouton.texte == "REVANCHE");
    }
    assert(boutonRevanche);
    menu.chargerBoutonsRecords();
    assert(menu.getEtatMenu() == 14);
    menu.chargerBoutonsPause();
    assert(menu.getEtatMenu() == 13);
    menu.chargerBoutonsPrincipal();
    assert(menu.getEtatMenu() == 0);
    cout << "-> Engrenage, sliders et boutons espacés OK !" << endl;
}

void testChargementDesCartesEtZonesDeSpawn() {
    cout << "Test du chargement des trois cartes et des zones de spawn..." << endl;
    const int spawnPoints[4][2] = {{1, 1}, {23, 1}, {1, 10}, {23, 10}};

    for (int niveau = 1; niveau <= 3; niveau++) {
        std::string chemin = "data/cartes/niveau" + std::to_string(niveau) + ".txt";
        std::ifstream fichier(chemin);
        assert(fichier.is_open());

        std::vector<std::string> lignes;
        std::string ligne;
        while (std::getline(fichier, ligne)) lignes.push_back(ligne);
        assert(lignes.size() == 12);

        int nombreMursFixes = 0;
        int nombreDestructibles = 0;
        for (const std::string& ligneCarte : lignes) {
            assert(ligneCarte.size() == 25);
            for (char cellule : ligneCarte) {
                assert(cellule == '#' || cellule == '&' || cellule == '.');
                if (cellule == '#') ++nombreMursFixes;
                if (cellule == '&') ++nombreDestructibles;
            }
        }
        assert(nombreMursFixes == 114 && nombreDestructibles == 18);

        for (const auto& spawn : spawnPoints) {
            assert(lignes[spawn[1]][spawn[0]] == '.');
            int casesLibresAutour = 0;
            for (int dy = -1; dy <= 1; dy++) {
                for (int dx = -1; dx <= 1; dx++) {
                    if (dx == 0 && dy == 0) continue;
                    int x = spawn[0] + dx;
                    int y = spawn[1] + dy;
                    if (lignes[y][x] == '.') ++casesLibresAutour;
                }
            }
            assert(casesLibresAutour >= 2);
        }

        MoteurJeu moteur;
        moteur.initialiserCarte(1, DifficulteIA::NORMAL, niveau, 3);
        assert(moteur.getNiveauActuel() == niveau);
        assert(moteur.getNombreIAActives() == 3);
        assert(moteur.getNombreParticipantsVivants() == 4);
        bool identifiantsIA[5] = {};
        const TableauDynamique& combattants = moteur.getToutesLesEntites();
        for (int i = 0; i < combattants.getTaille(); ++i) {
            if (IA* ia = dynamic_cast<IA*>(combattants.getElement(i))) {
                assert(ia->getDifficulte() == DifficulteIA::NORMAL);
                assert(ia->getIdParticipant() >= 2 && ia->getIdParticipant() <= 4);
                identifiantsIA[ia->getIdParticipant()] = true;
            }
        }
        assert(identifiantsIA[2] && identifiantsIA[3] && identifiantsIA[4]);
        int obstaclesCharges = 0;
        const TableauDynamique& entites = moteur.getToutesLesEntites();
        for (int i = 0; i < entites.getTaille(); i++) {
            if (dynamic_cast<Obstacle*>(entites.getElement(i))) ++obstaclesCharges;
        }
        assert(obstaclesCharges == nombreMursFixes + nombreDestructibles);
    }

    cout << "-> Les trois cartes sont chargees avec des spawns degages !" << endl;
}

void testFinDeMancheModeQuatreCombattants() {
    cout << "Test du dernier survivant et des egalites avec plusieurs IA..." << endl;
    for (int nombreIA = 2; nombreIA <= 3; ++nombreIA) {
        MoteurJeu moteur;
        moteur.initialiserCarte(1, DifficulteIA::DIFFICILE, 1, nombreIA);

        const TableauDynamique& entites = moteur.getToutesLesEntites();
        for (int i = 0; i < entites.getTaille(); ++i) {
            Personnage* personnage =
                dynamic_cast<Personnage*>(entites.getElement(i));
            if (!personnage) continue;
            int id = 0;
            if (JoueurHumain* joueur =
                    dynamic_cast<JoueurHumain*>(personnage)) {
                id = joueur->getIdJoueur();
            } else if (IA* ia = dynamic_cast<IA*>(personnage)) {
                id = ia->getIdParticipant();
            }
            if (id != 3) personnage->detruire();
        }
        assert(moteur.getNombreParticipants() == nombreIA + 1);
        assert(moteur.getEtatPartie() == 3);
        assert(moteur.getGagnantManche() == 3);

        moteur.initialiserCarte(3, DifficulteIA::DIFFICILE, 1, nombreIA);
        const TableauDynamique& entitesEgalite = moteur.getToutesLesEntites();
        for (int i = 0; i < entitesEgalite.getTaille(); ++i) {
            if (Personnage* personnage =
                    dynamic_cast<Personnage*>(entitesEgalite.getElement(i))) {
                personnage->detruire();
            }
        }
        assert(moteur.getNombreParticipantsVivants() == 0);
        assert(moteur.getEtatPartie() == 2);
        assert(moteur.getGagnantManche() == 0);
    }
    cout << "-> 3/4 combattants: dernier survivant et egalite verifies !" << endl;
}

void testNombreIAEtVisuelsUniques() {
    cout << "Test du selecteur d'IA et des identifiants visuels uniques..." << endl;
    MoteurJeu moteur;
    for (int mode : {1, 3}) {
        for (int nombreIA = 1; nombreIA <= 3; ++nombreIA) {
            moteur.initialiserCarte(mode, DifficulteIA::NORMAL, 1, nombreIA);
            assert(moteur.getModeActuel() == mode);
            assert(moteur.getNombreIAActives() == nombreIA);
            assert(moteur.getNombreParticipants() == nombreIA + 1);
            assert(moteur.getNombreParticipantsVivants() == nombreIA + 1);
            Jeu jeu(mode, DifficulteIA::NORMAL,
                    CHEMIN_RECORDS_TEST, nombreIA);
            assert(jeu.getMoteur().getModeActuel() == mode);
            assert(jeu.getMoteur().getNombreIAActives() == nombreIA);
            assert(jeu.getMoteur().getNombreParticipantsVivants()
                   == nombreIA + 1);

            const TableauDynamique& entites = moteur.getToutesLesEntites();
            bool idsIA[5] = {};
            int nombreTrouve = 0;
            for (int i = 0; i < entites.getTaille(); ++i) {
                if (IA* ia = dynamic_cast<IA*>(entites.getElement(i))) {
                    assert(ia->getIdParticipant() >= 2
                           && ia->getIdParticipant() <= nombreIA + 1);
                    assert(!idsIA[ia->getIdParticipant()]);
                    idsIA[ia->getIdParticipant()] = true;
                    ++nombreTrouve;
                    Bombe bombeTest(
                        Vecteur2D(0.0f, 0.0f), Vecteur2D(10.0f, 10.0f),
                        3.0f, 2, nullptr, ia->getIdParticipant(),
                        ia->getIdentifiantBombe());
                    assert(bombeTest.getIdProprietaire()
                           == ia->getIdParticipant());
                    assert(bombeTest.getIdSpriteBombe()
                           == ia->getIdentifiantBombe());
                }
            }
            assert(nombreTrouve == nombreIA);
        }
    }

    moteur.initialiserCarte(3, DifficulteIA::DIFFICILE, 1, 3);
    for (int skinJ1 = 0; skinJ1 < 6; ++skinJ1) {
        for (int bombeJ1 = 0; bombeJ1 < 12; ++bombeJ1) {
            moteur.configurerVisuels(skinJ1, bombeJ1);
            Bombe bombeJ1Test(
                Vecteur2D(0.0f, 0.0f), Vecteur2D(10.0f, 10.0f),
                3.0f, 2, moteur.getJoueurPrincipal());
            assert(bombeJ1Test.getIdProprietaire() == 1);
            assert(bombeJ1Test.getIdSpriteBombe() == bombeJ1);
            bool skins[6] = {};
            bool bombes[12] = {};
            const TableauDynamique& entites = moteur.getToutesLesEntites();
            for (int i = 0; i < entites.getTaille(); ++i) {
                Personnage* personnage =
                    dynamic_cast<Personnage*>(entites.getElement(i));
                if (!personnage) continue;
                assert(!skins[personnage->getIdentifiantSkin()]);
                assert(!bombes[personnage->getIdentifiantBombe()]);
                skins[personnage->getIdentifiantSkin()] = true;
                bombes[personnage->getIdentifiantBombe()] = true;
            }
        }
    }
    cout << "-> 1/2/3 IA en classique/avance et skins/bombes distincts verifies !" << endl;
}

void testScoresBo3EtBo5() {
    cout << "Test du score et des egalites en Bo3 et Bo5..." << endl;
    ScoreMatch uneManche;
    uneManche.reinitialiser(1);
    assert(uneManche.enregistrerManche(1));

    ScoreMatch bo3;
    bo3.reinitialiser(2);
    assert(!bo3.enregistrerManche(0));
    assert(bo3.victoiresJ1 == 0 && bo3.victoiresJ2 == 0);
    assert(!bo3.enregistrerManche(1));
    assert(bo3.victoiresJ1 == 1 && bo3.victoiresJ2 == 0);
    assert(!bo3.enregistrerManche(0));
    assert(bo3.victoiresJ1 == 1 && bo3.victoiresJ2 == 0);
    assert(bo3.enregistrerManche(1));
    assert(bo3.victoiresJ1 == 2 && bo3.manchesJouees == 4);

    ScoreMatch bo5;
    bo5.reinitialiser(3);
    assert(!bo5.enregistrerManche(2));
    assert(!bo5.enregistrerManche(1));
    assert(!bo5.enregistrerManche(0));
    assert(!bo5.enregistrerManche(2));
    assert(bo5.victoiresJ1 == 1 && bo5.victoiresJ2 == 2);
    assert(bo5.enregistrerManche(2));
    assert(bo5.victoiresJ1 == 1 && bo5.victoiresJ2 == 3);

    ScoreMatch quatreCombattants;
    quatreCombattants.reinitialiser(2, 4);
    assert(!quatreCombattants.enregistrerManche(0));
    assert(!quatreCombattants.enregistrerManche(4));
    assert(quatreCombattants.getVictoiresParticipant(4) == 1);
    assert(quatreCombattants.enregistrerManche(4));
    assert(quatreCombattants.getVainqueur() == 4);

    Jeu jeuTerminal(1, DifficulteIA::NORMAL, CHEMIN_RECORDS_TEST);
    assert(jeuTerminal.getNiveauActuel() == 1);
    assert(jeuTerminal.getManchesPourGagner() == 1);
    cout << "-> Les victoires sont comptees, les egalites ne marquent pas !" << endl;
}

void testRecordsPersistants() {
    cout << "Test de sauvegarde, fallback et series des records..." << endl;
    const string chemin = "/tmp/bomberparty_records_roundtrip.txt";
    const string cheminInvalide = "/tmp/bomberparty_records_invalid.txt";
    std::remove(chemin.c_str());
    std::remove(cheminInvalide.c_str());

    Records records;
    assert(!records.charger(chemin));
    assert(records.getMeilleureSerie() == 0);
    assert(records.getTotalCaissesDetruites() == 0);

    assert(records.enregistrerFinMatch(
        1, DifficulteIA::FACILE, 1, 2, 3));
    assert(records.enregistrerFinMatch(
        1, DifficulteIA::NORMAL, 1, 1, 1));
    assert(records.enregistrerFinMatch(
        3, DifficulteIA::FACILE, 2, 4, 2));
    assert(records.enregistrerFinMatch(
        1, DifficulteIA::DIFFICILE, 1, 3, 5));
    assert(!records.enregistrerFinMatch(
        1, DifficulteIA::FACILE, 0, 100, 100));

    assert(records.getBilan(DifficulteIA::FACILE).victoires == 1);
    assert(records.getBilan(DifficulteIA::FACILE).defaites == 1);
    assert(records.getBilan(DifficulteIA::NORMAL).victoires == 1);
    assert(records.getBilan(DifficulteIA::DIFFICILE).victoires == 1);
    assert(records.getMeilleureSerie() == 2);
    assert(records.getSerieActuelle() == 1);
    assert(records.getTotalCaissesDetruites() == 10);
    assert(records.getTotalBombesPosees() == 11);
    assert(records.sauvegarder(chemin));

    Records recharge;
    assert(recharge.charger(chemin));
    assert(recharge.getBilan(DifficulteIA::FACILE).victoires == 1);
    assert(recharge.getBilan(DifficulteIA::FACILE).defaites == 1);
    assert(recharge.getBilan(DifficulteIA::NORMAL).victoires == 1);
    assert(recharge.getBilan(DifficulteIA::DIFFICILE).victoires == 1);
    assert(recharge.getMeilleureSerie() == 2);
    assert(recharge.getSerieActuelle() == 1);
    assert(recharge.getTotalCaissesDetruites() == 10);
    assert(recharge.getTotalBombesPosees() == 11);

    {
        std::ofstream fichier(cheminInvalide);
        fichier << "version 1\nfacile 0 -1\n";
    }
    Records fallback;
    assert(!fallback.charger(cheminInvalide));
    assert(fallback.getBilan(DifficulteIA::FACILE).victoires == 0);
    assert(fallback.getMeilleureSerie() == 0);
    assert(fallback.getSerieActuelle() == 0);
    assert(fallback.getTotalCaissesDetruites() == 0);
    assert(fallback.getTotalBombesPosees() == 0);

    std::remove(chemin.c_str());
    std::remove(cheminInvalide.c_str());
    cout << "-> Records persistants, fallback zero et series verifies !" << endl;
}

void testEgaliteEtVictoireDeLIA() {
    cout << "Test du double KO en mode contre l'IA..." << endl;
    MoteurJeu moteur;
    moteur.initialiserCarte(1);
    IA* ia = nullptr;
    const TableauDynamique& entites = moteur.getToutesLesEntites();
    for (int i = 0; i < entites.getTaille(); i++) {
        if (IA* candidate = dynamic_cast<IA*>(entites.getElement(i))) ia = candidate;
    }
    assert(ia);
    moteur.getJoueurPrincipal()->detruire();
    ia->detruire();
    assert(moteur.getEtatPartie() == 2);

    moteur.initialiserCarte(1);
    moteur.getJoueurPrincipal()->detruire();
    IA* iaVivante = nullptr;
    const TableauDynamique& nouvellesEntites = moteur.getToutesLesEntites();
    for (int i = 0; i < nouvellesEntites.getTaille(); i++) {
        if (IA* candidate = dynamic_cast<IA*>(nouvellesEntites.getElement(i))) {
            iaVivante = candidate;
        }
    }
    assert(iaVivante && moteur.getEtatPartie() == 3);

    cout << "-> Le double KO est une egalite, l'IA vivante gagne la manche !" << endl;
}

void testBombeApresMortDuPoseur() {
    cout << "Test de la bombe apres suppression de son poseur..." << endl;
    MoteurJeu moteur;
    moteur.initialiserCarte(2);
    JoueurHumain* poseur = moteur.getJoueurPrincipal();
    Bombe* bombe = new Bombe(
        Vecteur2D(100.0f, 50.0f), Vecteur2D(10.0f, 10.0f), 5.0f, 2, poseur);
    moteur.ajouterEntite(bombe);

    poseur->detruire();
    Evenement ev;
    ev.deltaTime = 0.0f;
    moteur.update(ev);

    assert(moteur.getJoueurPrincipal() == nullptr);
    assert(bombe->getIdProprietaire() == 1);

    ev.reinitialiser();
    ev.deltaTime = 0.0f;
    ev.j2_Bombe = true;
    moteur.update(ev);
    bool joueur2PoseSaBombe = false;
    const TableauDynamique& entites = moteur.getToutesLesEntites();
    for (int i = 0; i < entites.getTaille(); i++) {
        if (Bombe* bombeJoueur = dynamic_cast<Bombe*>(entites.getElement(i))) {
            if (bombeJoueur->getIdProprietaire() == 2) joueur2PoseSaBombe = true;
        }
    }
    assert(joueur2PoseSaBombe);
}

void testReactionEnChaineDesBombes() {
    cout << "Test des reactions en chaine des bombes..." << endl;
    MoteurJeu moteur;
    moteur.initialiserCarte(2);
    Bombe* premiere = new Bombe(
        Vecteur2D(50.0f, 10.0f), Vecteur2D(10.0f, 10.0f), 0.01f, 2, nullptr);
    Bombe* seconde = new Bombe(
        Vecteur2D(60.0f, 10.0f), Vecteur2D(10.0f, 10.0f), 5.0f, 2, nullptr);
    moteur.ajouterEntite(premiere);
    moteur.ajouterEntite(seconde);

    Evenement ev;
    ev.deltaTime = 0.02f;
    moteur.update(ev);
    assert(seconde->getTimer() > 0.049f && seconde->getTimer() <= 0.05f);
    assert(!seconde->estDetruit());

    ev.deltaTime = 0.05f;
    moteur.update(ev);
    int bombesRestantes = 0;
    const TableauDynamique& entites = moteur.getToutesLesEntites();
    for (int i = 0; i < entites.getTaille(); ++i) {
        if (dynamic_cast<Bombe*>(entites.getElement(i))) ++bombesRestantes;
    }
    assert(bombesRestantes == 0);
    cout << "-> La bombe voisine explose apres le court delai, sans boucle !" << endl;
}

void testMortSubiteEtReinitialisation() {
    cout << "Test de la mort subite, de la spirale et de son reset..." << endl;
    MoteurJeu moteur;
    moteur.initialiserCarte(2);
    moteur.getJoueurPrincipal()->ajusterPosition(60.0f, 70.0f);

    Evenement ev;
    ev.deltaTime = 56.0f;
    moteur.update(ev);
    assert(moteur.estMortSubiteActive());
    assert(std::fabs(moteur.getChronoManche() - 34.0f) < 0.01f);
    assert(moteur.getNombreBlocsMortSubite() == 1);

    auto blocPresent = [&](float x, float y) {
        const TableauDynamique& entites = moteur.getToutesLesEntites();
        for (int i = 0; i < entites.getTaille(); ++i) {
            Obstacle* obstacle = dynamic_cast<Obstacle*>(entites.getElement(i));
            if (obstacle && !obstacle->estDestructible()
                && obstacle->getX() == x && obstacle->getY() == y) return true;
        }
        return false;
    };
    assert(blocPresent(10.0f, 10.0f));

    ev.deltaTime = 0.81f;
    moteur.update(ev);
    assert(moteur.getNombreBlocsMortSubite() == 2);
    assert(blocPresent(20.0f, 10.0f));

    moteur.initialiserCarte(2);
    assert(std::fabs(moteur.getChronoManche() - MoteurJeu::DUREE_MANCHE) < 0.01f);
    assert(!moteur.estMortSubiteActive());
    assert(moteur.getNombreBlocsMortSubite() == 0);

    MoteurJeu ecrasement;
    ecrasement.initialiserCarte(2);
    JoueurHumain* joueur2 = nullptr;
    const TableauDynamique& entitesInitiales = ecrasement.getToutesLesEntites();
    for (int i = 0; i < entitesInitiales.getTaille(); ++i) {
        if (JoueurHumain* joueur = dynamic_cast<JoueurHumain*>(entitesInitiales.getElement(i))) {
            if (joueur->getIdJoueur() == 2) joueur2 = joueur;
        }
    }
    assert(joueur2);
    joueur2->ajusterPosition(-50.0f, -20.0f);
    ecrasement.ajouterEntite(new Bombe(
        Vecteur2D(10.0f, 10.0f), Vecteur2D(10.0f, 10.0f), 100.0f, 2, nullptr));
    ecrasement.ajouterEntite(new Bonus(
        Vecteur2D(30.0f, 10.0f), Vecteur2D(10.0f, 10.0f), 1));
    ev.deltaTime = 57.8f;
    ecrasement.update(ev);
    assert(ecrasement.getJoueurPrincipal() == nullptr);
    assert(!joueur2->estDetruit());
    assert(ecrasement.getEtatPartie() == 3);

    int bombesOuBonusRestants = 0;
    const TableauDynamique& entitesApresChute = ecrasement.getToutesLesEntites();
    for (int i = 0; i < entitesApresChute.getTaille(); ++i) {
        Entite* entite = entitesApresChute.getElement(i);
        if (dynamic_cast<Bombe*>(entite) || dynamic_cast<Bonus*>(entite)) {
            ++bombesOuBonusRestants;
        }
    }
    assert(bombesOuBonusRestants == 0);
    cout << "-> Les blocs suivent la spirale, ecrasent et nettoient; le reset est propre !" << endl;
}

void testChronoAffichePendantMortSubite() {
    cout << "Test de synchronisation du chrono et de la mort subite..." << endl;
    MoteurJeu moteur;
    moteur.initialiserCarte(2);
    moteur.getJoueurPrincipal()->ajusterPosition(60.0f, 70.0f);

    Evenement ev;
    ev.deltaTime = 56.0f;
    moteur.update(ev);
    assert(moteur.estMortSubiteActive());
    assert(moteur.getSecondesChronoAffiche() == 34);

    ev.deltaTime = 34.0f;
    moteur.update(ev);
    assert(moteur.estMortSubiteActive());
    assert(std::fabs(moteur.getChronoManche()) < 0.01f);
    assert(moteur.getSecondesChronoAffiche() == 0);
    int blocsAZero = moteur.getNombreBlocsMortSubite();

    ev.deltaTime = 5.2f;
    moteur.update(ev);
    assert(moteur.estMortSubiteActive());
    assert(moteur.getChronoManche() < 0.0f);
    assert(moteur.getSecondesChronoAffiche() == -5);
    assert(moteur.getNombreBlocsMortSubite() > blocsAZero);
    cout << "-> Le chrono affiche le temps supplementaire pendant la spirale !" << endl;
}

void testStatistiquesParticipantEtMatch() {
    cout << "Test des statistiques de match et de leur reinitialisation..." << endl;
    std::remove(CHEMIN_RECORDS_TEST.c_str());
    MoteurJeu moteur;
    moteur.initialiserCarte(2);
    JoueurHumain* joueur1 = moteur.getJoueurPrincipal();
    moteur.ajouterEntite(new Obstacle(
        Vecteur2D(110.0f, 50.0f), Vecteur2D(10.0f, 10.0f), true));
    moteur.ajouterEntite(new Bombe(
        Vecteur2D(100.0f, 50.0f), Vecteur2D(10.0f, 10.0f), 0.01f, 2, joueur1));
    moteur.ajouterEntite(new Bonus(
        Vecteur2D(joueur1->getX(), joueur1->getY()),
        Vecteur2D(10.0f, 10.0f), 1));

    Evenement ev;
    ev.deltaTime = 0.02f;
    moteur.update(ev);
    const StatistiquesParticipant& statistiques = moteur.getStatistiquesJ1();
    assert(statistiques.bombesPosees == 1);
    assert(statistiques.caissesDetruites >= 1);
    assert(statistiques.bonusMalusRamasses == 1);
    assert(statistiques.tempsSurvie >= ev.deltaTime);

    moteur.initialiserCarte(2);
    assert(moteur.getStatistiquesJ1().caissesDetruites == 0);
    assert(moteur.getStatistiquesJ1().bombesPosees == 0);
    assert(moteur.getStatistiquesJ1().bonusMalusRamasses == 0);
    assert(moteur.getStatistiquesJ1().tempsSurvie == 0.0f);

    Jeu jeu(2, DifficulteIA::NORMAL, CHEMIN_RECORDS_TEST);
    ev.reinitialiser();
    ev.deltaTime = 3.0f;
    jeu.update(ev);

    JoueurHumain* joueur2 = nullptr;
    const TableauDynamique& entites = jeu.getMoteur().getToutesLesEntites();
    for (int i = 0; i < entites.getTaille(); ++i) {
        if (JoueurHumain* joueur =
                dynamic_cast<JoueurHumain*>(entites.getElement(i))) {
            if (joueur->getIdJoueur() == 2) joueur2 = joueur;
        }
    }
    assert(joueur2);
    jeu.getMoteur().ajouterEntite(new Bombe(
        Vecteur2D(100.0f, 50.0f), Vecteur2D(10.0f, 10.0f), 100.0f, 2, joueur2));
    jeu.getMoteur().ajouterEntite(new Bonus(
        Vecteur2D(jeu.getMoteur().getJoueurPrincipal()->getX(),
                  jeu.getMoteur().getJoueurPrincipal()->getY()),
        Vecteur2D(10.0f, 10.0f), 1));
    ev.deltaTime = 0.2f;
    jeu.update(ev);
    joueur2->detruire();
    ev.deltaTime = 0.1f;
    jeu.update(ev);
    assert(jeu.getEtatJeu() == 2);
    assert(jeu.getStatistiquesJ1Match().bonusMalusRamasses == 1);
    assert(jeu.getStatistiquesJ1Match().tempsSurvie > 0.0f);
    assert(jeu.getStatistiquesAdversaireMatch().bombesPosees == 1);

    ev.deltaTime = 3.0f;
    jeu.update(ev);
    assert(jeu.getEtatJeu() == 3);
    ev.reinitialiser();
    ev.actionValider = true;
    jeu.update(ev);
    assert(jeu.getEtatJeu() == 1);
    assert(jeu.getStatistiquesJ1Match().bonusMalusRamasses == 0);
    assert(jeu.getStatistiquesJ1Match().tempsSurvie == 0.0f);
    assert(jeu.getStatistiquesAdversaireMatch().bombesPosees == 0);
    std::remove(CHEMIN_RECORDS_TEST.c_str());
    cout << "-> Compteurs, cumul du match et reset vérifiés !" << endl;
}

void testStatistiquesIndividuellesDesIA() {
    cout << "Test des statistiques individuelles des IA..." << endl;
    MoteurJeu moteur;
    moteur.initialiserCarte(1, DifficulteIA::NORMAL, 1, 2);
    IA* iaCible = nullptr;
    for (int i = 0; i < moteur.getToutesLesEntites().getTaille(); ++i) {
        IA* ia = dynamic_cast<IA*>(
            moteur.getToutesLesEntites().getElement(i));
        if (ia && ia->getIdParticipant() == 3) iaCible = ia;
    }
    assert(iaCible);

    moteur.ajouterEntite(new Bonus(
        Vecteur2D(iaCible->getX(), iaCible->getY()),
        Vecteur2D(10.0f, 10.0f), 1));
    moteur.ajouterEntite(new Bombe(
        Vecteur2D(100.0f, 50.0f), Vecteur2D(10.0f, 10.0f),
        100.0f, 2, nullptr, 3, iaCible->getIdentifiantBombe()));
    moteur.enregistrerCaisseDetruite(3);

    Evenement ev;
    ev.deltaTime = 0.5f;
    moteur.update(ev);
    const StatistiquesParticipant& stats = moteur.getStatistiquesParticipant(3);
    assert(stats.caissesDetruites == 1);
    assert(stats.bombesPosees == 1);
    assert(stats.bonusMalusRamasses == 1);
    assert(stats.tempsSurvie >= 0.49f);
    assert(moteur.getStatistiquesAdversaire().caissesDetruites == 1);
    assert(moteur.getStatistiquesAdversaire().bombesPosees == 1);
    assert(moteur.getStatistiquesAdversaire().bonusMalusRamasses == 1);
    cout << "-> Caisse, bombe, ramassage et survie sont attribues a la bonne IA !" << endl;
}

void testCompteAReboursDebutManche() {
    cout << "Test du compte a rebours de debut de manche..." << endl;
    Jeu jeu(2, DifficulteIA::NORMAL, CHEMIN_RECORDS_TEST);
    MoteurJeu& moteur = jeu.getMoteur();
    JoueurHumain* joueur = moteur.getJoueurPrincipal();
    assert(joueur);
    const float positionInitiale = joueur->getX();

    Evenement ev;
    ev.deltaTime = 1.0f;
    ev.j1_Droite = true;
    ev.j1_Bombe = true;
    jeu.update(ev);
    assert(std::fabs(joueur->getX() - positionInitiale) < 0.01f);
    assert(std::fabs(moteur.getChronoManche() - MoteurJeu::DUREE_MANCHE)
           < 0.01f);
    assert(jeu.getTempsCompteAReboursDebut() > 1.99f);
    int bombesPendantCompte = 0;
    const TableauDynamique& entitesPendantCompte = moteur.getToutesLesEntites();
    for (int i = 0; i < entitesPendantCompte.getTaille(); ++i) {
        if (dynamic_cast<Bombe*>(entitesPendantCompte.getElement(i))) {
            ++bombesPendantCompte;
        }
    }
    assert(bombesPendantCompte == 0);

    ev.deltaTime = 1.0f;
    jeu.update(ev);
    assert(std::fabs(joueur->getX() - positionInitiale) < 0.01f);
    assert(std::fabs(moteur.getChronoManche() - MoteurJeu::DUREE_MANCHE)
           < 0.01f);
    assert(jeu.getTempsCompteAReboursDebut() > 0.99f);

    ev.reinitialiser();
    ev.deltaTime = 1.0f;
    ev.j1_Bombe = true;
    jeu.update(ev);
    assert(jeu.getTempsCompteAReboursDebut() == 0.0f);
    assert(jeu.afficheIndicateurGo());
    assert(std::fabs(moteur.getChronoManche() - MoteurJeu::DUREE_MANCHE)
           < 0.01f);
    int bombesApresCompte = 0;
    const TableauDynamique& entitesApresCompte = moteur.getToutesLesEntites();
    for (int i = 0; i < entitesApresCompte.getTaille(); ++i) {
        if (Bombe* bombe = dynamic_cast<Bombe*>(entitesApresCompte.getElement(i))) {
            if (bombe->getIdProprietaire() == 1) ++bombesApresCompte;
        }
    }
    assert(bombesApresCompte == 1);

    ev.reinitialiser();
    ev.deltaTime = 0.25f;
    jeu.update(ev);
    assert(jeu.afficheIndicateurGo());
    assert(std::fabs(moteur.getChronoManche()
                     - (MoteurJeu::DUREE_MANCHE - 0.25f)) < 0.01f);
    cout << "-> Mouvement, bombe et chrono bloques jusqu'a la fin du compte !" << endl;
}

void testRevancheReinitialiseMatch() {
    cout << "Test de la revanche et de la reinitialisation complete..." << endl;
    std::remove(CHEMIN_RECORDS_REVANCHE_TEST.c_str());
    {
        Jeu jeu(1, DifficulteIA::DIFFICILE, CHEMIN_RECORDS_REVANCHE_TEST);
        assert(jeu.getNiveauActuel() == 1);
        assert(jeu.getManchesPourGagner() == 1);
        assert(jeu.getDifficulteIA() == DifficulteIA::DIFFICILE);

        JoueurHumain* joueur = jeu.getMoteur().getJoueurPrincipal();
        assert(joueur);
        Evenement ev;
        ev.deltaTime = 3.0f;
        jeu.update(ev);

        jeu.getMoteur().ajouterEntite(new Bonus(
            Vecteur2D(joueur->getX(), joueur->getY()),
            Vecteur2D(10.0f, 10.0f), 1));
        ev.reinitialiser();
        ev.deltaTime = 0.1f;
        jeu.update(ev);
        assert(jeu.getMoteur().getStatistiquesJ1().bonusMalusRamasses == 1);

        joueur->detruire();
        ev.deltaTime = 0.1f;
        jeu.update(ev);
        assert(jeu.getEtatJeu() == 2);
        assert(jeu.estMatchTermine());
        assert(jeu.getStatistiquesJ1Match().bonusMalusRamasses == 1);
        assert(jeu.getRecords().getBilan(
            DifficulteIA::DIFFICILE).defaites == 1);

        ev.reinitialiser();
        ev.deltaTime = 3.0f;
        jeu.update(ev);
        assert(jeu.getEtatJeu() == 3);
        bool revanchePresente = false;
        for (const Bouton& bouton : jeu.getMenu().getBoutons()) {
            revanchePresente = revanchePresente
                || (bouton.id == 20 && bouton.texte == "REVANCHE");
        }
        assert(revanchePresente);

        ev.reinitialiser();
        ev.clicSouris = true;
        ev.sourisX = 750;
        ev.sourisY = 325;
        jeu.update(ev);
        assert(jeu.getEtatJeu() == 1);
        assert(jeu.getNiveauActuel() == 1);
        assert(jeu.getManchesPourGagner() == 1);
        assert(jeu.getDifficulteIA() == DifficulteIA::DIFFICILE);
        assert(jeu.getScoreMatch().victoiresJ1 == 0);
        assert(jeu.getScoreMatch().victoiresJ2 == 0);
        assert(jeu.getScoreMatch().manchesJouees == 0);
        assert(!jeu.estMatchTermine());
        assert(jeu.getTempsCompteAReboursDebut() == 3.0f);
        assert(std::fabs(jeu.getMoteur().getChronoManche()
                         - MoteurJeu::DUREE_MANCHE) < 0.01f);
        assert(!jeu.getMoteur().estMortSubiteActive());
        assert(jeu.getMoteur().getNombreBlocsMortSubite() == 0);
        assert(jeu.getStatistiquesJ1Match().bonusMalusRamasses == 0);
        assert(jeu.getMoteur().getStatistiquesJ1().bonusMalusRamasses == 0);
        assert(jeu.getRecords().getBilan(
            DifficulteIA::DIFFICILE).defaites == 1);
    }
    std::remove(CHEMIN_RECORDS_REVANCHE_TEST.c_str());
    cout << "-> Revanche conserve la configuration et reinitialise le match !" << endl;
}

void testRevancheModeQuatreCombattants() {
    cout << "Test de la revanche en mode avance avec trois IA..." << endl;
    std::remove(CHEMIN_RECORDS_REVANCHE_4J_TEST.c_str());
    {
        Jeu jeu(3, DifficulteIA::DIFFICILE,
                CHEMIN_RECORDS_REVANCHE_4J_TEST, 3);
        MoteurJeu& moteur = jeu.getMoteur();
        assert(moteur.getModeActuel() == 3);
        assert(moteur.getNombreIAActives() == 3);
        assert(moteur.getNombreParticipantsVivants() == 4);

        Evenement ev;
        ev.deltaTime = 3.0f;
        jeu.update(ev);

        const TableauDynamique& entites = moteur.getToutesLesEntites();
        bool iaQuatrePresente = false;
        for (int i = 0; i < entites.getTaille(); ++i) {
            Entite* entite = entites.getElement(i);
            if (JoueurHumain* joueur = dynamic_cast<JoueurHumain*>(entite)) {
                joueur->detruire();
            } else if (IA* ia = dynamic_cast<IA*>(entite)) {
                if (ia->getIdParticipant() == 4) iaQuatrePresente = true;
                else ia->detruire();
            }
        }
        assert(iaQuatrePresente);

        ev.reinitialiser();
        ev.deltaTime = 0.1f;
        jeu.update(ev);
        assert(jeu.getEtatJeu() == 2);
        assert(jeu.getResultatPartie() == 4);
        assert(jeu.getScoreMatch().getVictoiresParticipant(4) == 1);
        assert(jeu.estMatchTermine());
        assert(jeu.getRecords().getBilan(
            DifficulteIA::DIFFICILE).defaites == 1);

        ev.reinitialiser();
        ev.deltaTime = 3.0f;
        jeu.update(ev);
        assert(jeu.getEtatJeu() == 3);

        ev.reinitialiser();
        ev.clicSouris = true;
        ev.sourisX = 750;
        ev.sourisY = 325;
        jeu.update(ev);
        assert(jeu.getEtatJeu() == 1);
        assert(moteur.getModeActuel() == 3);
        assert(moteur.getNombreIAActives() == 3);
        assert(jeu.getNombreParticipants() == 4);
        assert(moteur.getDifficulteIA() == DifficulteIA::DIFFICILE);
        assert(moteur.getNombreParticipantsVivants() == 4);
        assert(jeu.getScoreMatch().getVictoiresParticipant(1) == 0);
        assert(jeu.getScoreMatch().getVictoiresParticipant(2) == 0);
        assert(jeu.getScoreMatch().getVictoiresParticipant(3) == 0);
        assert(jeu.getScoreMatch().getVictoiresParticipant(4) == 0);
        assert(jeu.getTempsCompteAReboursDebut() == 3.0f);
        assert(std::fabs(moteur.getChronoManche()
                         - MoteurJeu::DUREE_MANCHE) < 0.01f);
        assert(!moteur.estMortSubiteActive());
        assert(moteur.getNombreBlocsMortSubite() == 0);
        assert(moteur.getStatistiquesJ1().bombesPosees == 0);

        int nombreIA = 0;
        const TableauDynamique& nouvellesEntites = moteur.getToutesLesEntites();
        for (int i = 0; i < nouvellesEntites.getTaille(); ++i) {
            if (dynamic_cast<IA*>(nouvellesEntites.getElement(i))) ++nombreIA;
        }
        assert(nombreIA == 3);
    }
    std::remove(CHEMIN_RECORDS_REVANCHE_4J_TEST.c_str());
    cout << "-> La revanche conserve mode avance et nombre d'IA, puis remet le match a zero !" << endl;
}

void testTransitionApresMortEtFinDeManche() {
    cout << "Test des transitions apres mort, egalite et fin de manche..." << endl;
    std::remove(CHEMIN_RECORDS_TEST.c_str());
    Jeu egalite(2, DifficulteIA::NORMAL, CHEMIN_RECORDS_TEST);
    JoueurHumain* joueur1 = egalite.getMoteur().getJoueurPrincipal();
    JoueurHumain* joueur2 = nullptr;
    const TableauDynamique& entitesEgalite =
        egalite.getMoteur().getToutesLesEntites();
    for (int i = 0; i < entitesEgalite.getTaille(); i++) {
        if (JoueurHumain* joueur =
                dynamic_cast<JoueurHumain*>(entitesEgalite.getElement(i))) {
            if (joueur->getIdJoueur() == 2) joueur2 = joueur;
        }
    }
    assert(joueur1 && joueur2);
    joueur1->ajusterPosition(60.0f, 70.0f);
    joueur2->ajusterPosition(-50.0f, -20.0f);

    Evenement ev;
    ev.deltaTime = 56.0f;
    egalite.getMoteur().update(ev);
    assert(egalite.getMoteur().estMortSubiteActive());
    assert(egalite.getMoteur().getNombreBlocsMortSubite() == 1);

    ev.reinitialiser();
    ev.deltaTime = 3.0f;
    egalite.update(ev);
    joueur1->detruire();
    joueur2->detruire();
    ev.deltaTime = 0.1f;
    egalite.update(ev);
    assert(egalite.getEtatJeu() == 2);
    assert(egalite.getScoreMatch().victoiresJ1 == 0);
    assert(egalite.getScoreMatch().victoiresJ2 == 0);
    assert(egalite.getScoreMatch().manchesJouees == 1);

    ev.deltaTime = 3.0f;
    egalite.update(ev);
    assert(egalite.getEtatJeu() == 1);
    assert(std::fabs(egalite.getTempsCompteAReboursDebut() - 3.0f) < 0.01f);
    assert(egalite.getMoteur().getNiveauActuel() == 1);
    assert(egalite.getScoreMatch().manchesJouees == 1);
    assert(std::fabs(egalite.getMoteur().getChronoManche()
                     - MoteurJeu::DUREE_MANCHE) < 0.01f);
    assert(!egalite.getMoteur().estMortSubiteActive());
    assert(egalite.getMoteur().getNombreBlocsMortSubite() == 0);

    Jeu finDeMatch(2, DifficulteIA::NORMAL, CHEMIN_RECORDS_TEST);
    JoueurHumain* perdant = nullptr;
    const TableauDynamique& entitesFin =
        finDeMatch.getMoteur().getToutesLesEntites();
    for (int i = 0; i < entitesFin.getTaille(); i++) {
        if (JoueurHumain* joueur =
                dynamic_cast<JoueurHumain*>(entitesFin.getElement(i))) {
            if (joueur->getIdJoueur() == 2) perdant = joueur;
        }
    }
    assert(perdant);
    ev.reinitialiser();
    ev.deltaTime = 3.0f;
    finDeMatch.update(ev);
    perdant->detruire();
    ev.deltaTime = 0.1f;
    finDeMatch.update(ev);
    assert(finDeMatch.getEtatJeu() == 2 && finDeMatch.estMatchTermine());
    assert(finDeMatch.getScoreMatch().victoiresJ1 == 1);

    ev.deltaTime = 3.0f;
    finDeMatch.update(ev);
    assert(finDeMatch.getEtatJeu() == 3);
    assert(finDeMatch.getMenu().getEtatMenu() != 11);
    std::remove(CHEMIN_RECORDS_TEST.c_str());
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
    testChargementDesCartesEtZonesDeSpawn();
    testNombreIAEtVisuelsUniques();
    testFinDeMancheModeQuatreCombattants();
    testScoresBo3EtBo5();
    testRecordsPersistants();
    testEgaliteEtVictoireDeLIA();
    testBombeApresMortDuPoseur();
    testReactionEnChaineDesBombes();
    testMortSubiteEtReinitialisation();
    testChronoAffichePendantMortSubite();
    testStatistiquesParticipantEtMatch();
    testStatistiquesIndividuellesDesIA();
    testCompteAReboursDebutManche();
    testRevancheReinitialiseMatch();
    testRevancheModeQuatreCombattants();
    testTransitionApresMortEtFinDeManche();
    testProfilJoueur();
    
    cout << "========================================" << endl;
    cout << " ✅ TOUS LES TESTS SONT PASSES ! ✅" << endl;
    cout << "========================================" << endl;
    
    return 0;
}