#include "Jeu.h"
#include <algorithm>
#include <iostream>

namespace {
constexpr float DUREE_COMPTE_A_REBOURS_DEBUT = 3.0f;
constexpr float DUREE_INDICATEUR_GO = 0.45f;

const char* nomDifficulteIA(DifficulteIA difficulte) {
    switch (difficulte) {
        case DifficulteIA::FACILE: return "FACILE";
        case DifficulteIA::DIFFICILE: return "DIFFICILE";
        case DifficulteIA::NORMAL:
        default: return "NORMAL";
    }
}
}

// =========================================================
// CONSTRUCTEURS
// =========================================================

Jeu::Jeu() {
    etatJeu = 0; 
    timerFin = 0; 
    compteAReboursDebut = 0.0f;
    timerIndicateurGo = 0.0f;
    resultatPartie = 0; 
    modeActuel = 1;
    difficulteIA = DifficulteIA::NORMAL;
    niveauActuel = 1;
    nombreIAActives = 1;
    manchesPourGagner = 1;
    scoreMatch.reinitialiser(manchesPourGagner, 2);
    matchTermine = false;
    modeTerminal = false;
    actionToucheEnAttente = -1;
    sliderEnCours = -1;
    configuration.charger();
    cheminFichierRecords = Records::CHEMIN_PAR_DEFAUT;
    records.charger(cheminFichierRecords);
}

Jeu::Jeu(int mode, DifficulteIA difficulteIA,
         const std::string& cheminRecords, int nombreIAActives) {
    etatJeu = 1; 
    timerFin = 0; 
    compteAReboursDebut = 0.0f;
    timerIndicateurGo = 0.0f;
    resultatPartie = 0; 
    if (mode == 5) {
        mode = 1;
        nombreIAActives = 3;
    }
    modeActuel = mode;
    this->nombreIAActives = (modeActuel == 1 || modeActuel == 3)
        ? std::clamp(nombreIAActives, 1, 3) : 0;
    this->difficulteIA = difficulteIA;
    niveauActuel = 1;
    manchesPourGagner = 1;
    scoreMatch.reinitialiser(
        manchesPourGagner, modeActuel == 1 || modeActuel == 3
            ? this->nombreIAActives + 1 : 2);
    matchTermine = false;
    modeTerminal = true;
    actionToucheEnAttente = -1;
    sliderEnCours = -1;
    configuration.charger();
    cheminFichierRecords = cheminRecords;
    records.charger(cheminFichierRecords);
    demarrerManche();
}

void Jeu::sauvegarderConfiguration() {
    if (!configuration.sauvegarder()) {
        std::cerr << "Erreur : impossible d'enregistrer la configuration dans "
                  << Configuration::CHEMIN_PAR_DEFAUT << std::endl;
    }
}

void Jeu::sauvegarderRecordsMatch(int gagnant) {
    if (modeActuel != 1 && modeActuel != 3) return;
    if (!records.enregistrerFinMatch(
            modeActuel, difficulteIA, gagnant == 1 ? 1 : 2,
            statistiquesJ1Match.caissesDetruites,
            statistiquesJ1Match.bombesPosees)) {
        return;
    }
    if (!records.sauvegarder(cheminFichierRecords)) {
        std::cerr << "Erreur : impossible d'enregistrer les records dans "
                  << cheminFichierRecords << std::endl;
    }
}

void Jeu::demarrerManche() {
    timerFin = 0.0f;
    compteAReboursDebut = DUREE_COMPTE_A_REBOURS_DEBUT;
    timerIndicateurGo = 0.0f;
    resultatPartie = 0;
    etatJeu = 1;
    moteur.initialiserCarte(
        modeActuel, difficulteIA, niveauActuel, nombreIAActives);
    moteur.configurerVisuels(
        profil.getSkinEquipe(1), profil.getBombeEquipe(1),
        profil.getSkinEquipe(2), profil.getBombeEquipe(2));
}

void Jeu::demarrerMatch() {
    scoreMatch.reinitialiser(
        manchesPourGagner, modeActuel == 1 || modeActuel == 3
            ? nombreIAActives + 1 : 2);
    statistiquesJ1Match = {};
    statistiquesAdversaireMatch = {};
    statistiquesParticipantsMatch = {};
    matchTermine = false;
    demarrerManche();
}

// =========================================================
// BOUCLE DE MISE À JOUR PRINCIPALE
// =========================================================

void Jeu::update(const Evenement& ev) {
    if (etatJeu == 0) { // Navigation dans les interfaces de menu
        if (menu.getEtatMenu() == 10 && actionToucheEnAttente < 0) {
            if (ev.clicSouris) {
                int slider = menu.sliderVolumeSousSouris(ev.sourisX, ev.sourisY);
                if (slider >= 0) sliderEnCours = slider;
            }
            if (sliderEnCours >= 0) {
                int volume = menu.volumeDepuisSouris(sliderEnCours, ev.sourisX);
                int& volumeActuel = sliderEnCours == Menu::SLIDER_MUSIQUE
                    ? configuration.volumeMusique : configuration.volumeEffets;
                volumeActuel = volume;
                if (!ev.sourisGaucheMaintenue) {
                    sauvegarderConfiguration();
                    sliderEnCours = -1;
                }
                menu.chargerBoutonsParametres(
                    configuration, actionToucheEnAttente, messageParametres);
                return;
            }
        }

        if (menu.getEtatMenu() == 10 && actionToucheEnAttente >= 0) {
            if (ev.nouvelleTouche) {
                if (ev.touchePressee == SDL_SCANCODE_ESCAPE) {
                    actionToucheEnAttente = -1;
                    messageParametres = "Remappage annule.";
                } else if (configuration.definirTouche(
                               static_cast<ActionTouche>(actionToucheEnAttente),
                               ev.touchePressee)) {
                    actionToucheEnAttente = -1;
                    messageParametres = "Touche enregistree.";
                    sauvegarderConfiguration();
                } else {
                    messageParametres = "Touche indisponible ou deja utilisee.";
                }
                menu.chargerBoutonsParametres(
                    configuration, actionToucheEnAttente, messageParametres);
            }
            return;
        }

        int action = menu.update(ev);
        int etatM = menu.getEtatMenu(); 

        if (action == 0) return; // Aucune interaction détectée
        if (action == -1) { etatJeu = -1; return; } // Requête de fermeture de l'application

        if (action == 99 && menu.getEtatMenu() == 11) {
            menu.setEtatMenu(4);
            menu.chargerBoutonsChoixTheme(
                (modeActuel == 1 || modeActuel == 3)
                    ? nomDifficulteIA(difficulteIA) : "");
            return;
        }

        // =====================================
        // 1. Gestion des états de sauvegarde
        // =====================================
        if (etatM == 5) { 
            if (action == 50) { menu.setEtatMenu(6); menu.chargerBoutonsNouvellePartie(profil); }
            if (action == 51) { menu.setEtatMenu(7); menu.chargerBoutonsChargerPartie(profil); }
        }
        else if (etatM == 6) { 
            if (action >= 61 && action <= 63) {
                profil.creerNouvelleSauvegarde(action - 60); 
                menu.setEtatMenu(0); 
                menu.chargerBoutonsPrincipal();
            }
            else if (action == 98) { menu.setEtatMenu(5); menu.chargerBoutonsDemarrage(); }
        }
        else if (etatM == 7) { 
            if (action >= 71 && action <= 73) {
                int slot = action - 70;
                if (profil.sauvegardeExiste(slot)) {
                    profil.chargerSauvegarde(slot);
                    menu.setEtatMenu(0); 
                    menu.chargerBoutonsPrincipal();
                }
            }
            else if (action == 98) { menu.setEtatMenu(5); menu.chargerBoutonsDemarrage(); }
        }
        
        // =====================================
        // 2. Navigation dans les menus principaux
        // =====================================
        else {
            if (action == 99 && etatM == 9) {
                menu.chargerBoutonsChoixNombreIA(nombreIAActives);
                return;
            }

            if (action == 99 && etatM == 15) {
                int menuModes = modeActuel == 3 ? 2 : 1;
                menu.setEtatMenu(menuModes);
                if (menuModes == 1) menu.chargerBoutonsClassique();
                else menu.chargerBoutonsAvance();
                return;
            }

            // Gestion des retours d'interface
            if (action == 99) { menu.setEtatMenu(0); menu.chargerBoutonsPrincipal(); return; }
            if (action == 98 && etatM == 0) { menu.setEtatMenu(5); menu.chargerBoutonsDemarrage(); return; }

            // Interface d'accueil
            if (etatM == 0) {
                if (action == 3) { // Interface Boutique
                    menu.setEtatMenu(3);
                    menu.setOnglet(0);
                    menu.chargerBoutonsBoutique(profil);
                }
                else if (action == 4) { // Interface Inventaire (Casier)
                    menu.setEtatMenu(8);
                    menu.setOnglet(0);
                    menu.chargerBoutonsCasier(profil); 
                }
                else if (action == 5) {
                    actionToucheEnAttente = -1;
                    messageParametres.clear();
                    menu.chargerBoutonsParametres(configuration);
                }
                else if (action == 6) {
                    menu.chargerBoutonsRecords();
                }
            }

            else if (etatM == 10) {
                bool configurationModifiee = true;
                switch (action) {
                    case 500: configuration.musiqueActive = !configuration.musiqueActive; break;
                    case 503: configuration.effetsActifs = !configuration.effetsActifs; break;
                    case 531:
                        configuration = Configuration();
                        messageParametres = "Configuration reinitialisee.";
                        break;
                    case 532:
                        sauvegarderConfiguration();
                        actionToucheEnAttente = -1;
                        messageParametres.clear();
                        menu.setEtatMenu(0);
                        menu.chargerBoutonsPrincipal();
                        return;
                    default:
                        if (action >= 520 && action < 520 + static_cast<int>(Configuration::NOMBRE_TOUCHES)) {
                            actionToucheEnAttente = action - 520;
                            messageParametres = "Appuyez sur une touche; Echap annule.";
                        } else {
                            configurationModifiee = false;
                        }
                        break;
                }
                if (configurationModifiee) sauvegarderConfiguration();
                menu.chargerBoutonsParametres(
                    configuration, actionToucheEnAttente, messageParametres);
            }

            // Sélection du mode de jeu
            else if (etatM == 1) {
                if (action == 10) {
                    modeActuel = 1;
                    nombreIAActives = std::max(1, nombreIAActives);
                    menu.chargerBoutonsChoixNombreIA(nombreIAActives);
                } else if (action == 11) {
                    modeActuel = 2;
                    nombreIAActives = 0;
                    menu.setEtatMenu(4);
                    menu.chargerBoutonsChoixTheme();
                }
            }

            else if (etatM == 2) {
                if (action == 12) {
                    modeActuel = 3;
                    nombreIAActives = std::max(1, nombreIAActives);
                    menu.chargerBoutonsChoixNombreIA(nombreIAActives);
                } else if (action == 13) {
                    modeActuel = 4;
                    nombreIAActives = 0;
                    menu.setEtatMenu(4);
                    menu.chargerBoutonsChoixTheme();
                }
            }

            else if (etatM == 15 && action >= 90 && action <= 92) {
                nombreIAActives = action - 89;
                menu.setEtatMenu(9);
                menu.chargerBoutonsChoixDifficulteIA();
            }

            else if (etatM == 9 && action >= 40 && action <= 42) {
                difficulteIA = static_cast<DifficulteIA>(action - 40);
                menu.setEtatMenu(4);
                menu.chargerBoutonsChoixTheme(nomDifficulteIA(difficulteIA));
            }

            // Sélection de l'environnement
            else if (etatM == 4 && action >= 50 && action <= 55) {
                const std::string themes[] = {"campagne", "desert", "neige", "medieval", "robot", "fantome"};
                menu.setThemeActuel(themes[action - 50]); 
                menu.chargerBoutonsChoixCarteFormat(
                    niveauActuel, manchesPourGagner);
            }

            else if (etatM == 11) {
                if (action >= 60 && action <= 62) {
                    niveauActuel = action - 59;
                } else if (action >= 63 && action <= 65) {
                    manchesPourGagner = action - 62;
                } else if (action == 66) {
                    demarrerMatch();
                    return;
                } else {
                    return;
                }
                menu.chargerBoutonsChoixCarteFormat(
                    niveauActuel, manchesPourGagner);
            }

            // Logique d'interaction : Boutique
            else if (etatM == 3) {
                if (action >= 70 && action <= 71) { menu.setOnglet(action - 70); menu.chargerBoutonsBoutique(profil); }
                else if (action >= 73 && action <= 74) { menu.setPageBombes(action - 73); menu.chargerBoutonsBoutique(profil); }
                
                else if ((action >= 100 && action <= 105) || (action >= 200 && action <= 205)) {
                    int joueur = (action >= 200) ? 2 : 1;
                    int id = (joueur == 2) ? action - 200 : action - 100;
                    if (profil.possedeSkin(joueur, id)) profil.setSkinEquipe(joueur, id);
                    else if (profil.depenserCredits(joueur, 100)) { 
                        profil.debloquerSkin(joueur, id); 
                        profil.setSkinEquipe(joueur, id); 
                    }
                    menu.chargerBoutonsBoutique(profil);
                }
                else if ((action >= 110 && action <= 121) || (action >= 210 && action <= 221)) {
                    int joueur = (action >= 200) ? 2 : 1;
                    int id = (joueur == 2) ? action - 210 : action - 110;
                    if (profil.possedeBombe(joueur, id)) {
                        profil.setBombeEquipe(joueur, id);
                        profil.setExploEquipe(joueur, id);
                    }
                    else if (profil.depenserCredits(joueur, 150)) { 
                        profil.debloquerBombe(joueur, id); 
                        profil.setBombeEquipe(joueur, id);
                        profil.debloquerExplo(joueur, id); 
                        profil.setExploEquipe(joueur, id); 
                    }
                    menu.chargerBoutonsBoutique(profil);
                }
            }

            // Logique d'interaction : Inventaire
            else if (etatM == 8) {
                if (action >= 80 && action <= 81) { menu.setOnglet(action - 80); menu.chargerBoutonsCasier(profil); }
                else if (action >= 83 && action <= 84) { menu.setPageBombes(action - 83); menu.chargerBoutonsCasier(profil); }
                
                else if ((action >= 300 && action <= 305) || (action >= 400 && action <= 405)) {
                    int joueur = (action >= 400) ? 2 : 1;
                    int id = (joueur == 2) ? action - 400 : action - 300;
                    if (profil.possedeSkin(joueur, id)) profil.setSkinEquipe(joueur, id);
                    menu.chargerBoutonsCasier(profil);
                }
                else if ((action >= 310 && action <= 321) || (action >= 410 && action <= 421)) {
                    int joueur = (action >= 400) ? 2 : 1;
                    int id = (joueur == 2) ? action - 410 : action - 310;
                    if (profil.possedeBombe(joueur, id)) {
                        profil.setBombeEquipe(joueur, id);
                        profil.setExploEquipe(joueur, id);
                    }
                    menu.chargerBoutonsCasier(profil);
                }
            }
        }
    }
    
    // ==========================================
    // BOUCLE LOGIQUE DE SESSION DE JEU
    // ==========================================
    else if (etatJeu == 1) { 
        if (ev.pause) { etatJeu = 4; menu.chargerBoutonsPause(); return; }

        Evenement evenementManche = ev;
        float deltaTempsJeu = std::max(0.0f, ev.deltaTime);
        if (compteAReboursDebut > 0.0f) {
            const float tempsCompte = std::min(deltaTempsJeu, compteAReboursDebut);
            compteAReboursDebut -= tempsCompte;
            deltaTempsJeu -= tempsCompte;
            if (compteAReboursDebut > 0.0f) return;
            timerIndicateurGo = std::max(
                0.0f, DUREE_INDICATEUR_GO - deltaTempsJeu);
        } else if (timerIndicateurGo > 0.0f) {
            timerIndicateurGo = std::max(0.0f, timerIndicateurGo - deltaTempsJeu);
        }

        evenementManche.deltaTime = deltaTempsJeu;
        moteur.update(evenementManche);
        int etatPartie = moteur.getEtatPartie();
        
        if (etatPartie != 0) {
            etatJeu = 2;
            timerFin = 0.0f;
            statistiquesJ1Match.accumuler(moteur.getStatistiquesJ1());
            statistiquesAdversaireMatch.accumuler(
                moteur.getStatistiquesAdversaire());
            for (int id = 1; id <= moteur.getNombreParticipants(); ++id) {
                statistiquesParticipantsMatch[
                    static_cast<std::size_t>(id - 1)].accumuler(
                        moteur.getStatistiquesParticipant(id));
            }

            if (modeActuel == 1 || modeActuel == 3) {
                if (etatPartie == 2) {
                    resultatPartie = 5;
                    scoreMatch.enregistrerManche(0);
                } else {
                    resultatPartie = moteur.getGagnantManche();
                    scoreMatch.enregistrerManche(resultatPartie);
                }
            } else {
                if (etatPartie == 1) {
                    resultatPartie = 3;
                    scoreMatch.enregistrerManche(1);
                } else if (etatPartie == 3) {
                    resultatPartie = 4;
                    scoreMatch.enregistrerManche(2);
                } else {
                    resultatPartie = 5;
                    scoreMatch.enregistrerManche(0);
                }
            }
            matchTermine = scoreMatch.estTermine();
            if (matchTermine) {
                const int gagnantMatch = scoreMatch.getVainqueur();
                sauvegarderRecordsMatch(gagnantMatch);
                if (gagnantMatch == 1) {
                    profil.ajouterCredits(1, 50);
                } else if (modeActuel == 1 || modeActuel == 3) {
                    profil.ajouterCredits(1, 10);
                } else {
                    profil.ajouterCredits(2, 50);
                }
            }
        }
    }
    else if (etatJeu == 2) { 
        timerFin += std::max(0.0f, ev.deltaTime);
        if (timerFin >= 3.0f) {
            if (matchTermine) {
                etatJeu = 3;
                menu.chargerBoutonsFin();
            } else {
                demarrerManche();
            }
        }
    }
    else if (etatJeu == 3) { 
        if (modeTerminal && ev.actionValider) {
            demarrerMatch();
            return;
        }
        int action = menu.update(ev);
        if (action == 20) demarrerMatch();
        else if (action == 21) { 
            etatJeu = 0; 
            menu.setEtatMenu(0); 
            menu.chargerBoutonsPrincipal(); 
        }
    }
    else if (etatJeu == 4) { 
        int action = menu.update(ev);
        if (action == 30) { etatJeu = 1; }
        else if (action == 31) { 
            etatJeu = 0; 
            menu.setEtatMenu(0); 
            menu.chargerBoutonsPrincipal(); 
        }
    }
}

// =========================================================
// ACCESSEURS
// =========================================================

MoteurJeu& Jeu::getMoteur() { return moteur; }
const MoteurJeu& Jeu::getMoteur() const { return moteur; }