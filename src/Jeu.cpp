#include "Jeu.h"

namespace {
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
    resultatPartie = 0; 
    modeActuel = 1;
    difficulteIA = DifficulteIA::NORMAL;
}

Jeu::Jeu(int mode, DifficulteIA difficulteIA) {
    etatJeu = 1; 
    timerFin = 0; 
    resultatPartie = 0; 
    modeActuel = mode;
    this->difficulteIA = difficulteIA;
    moteur.initialiserCarte(mode, difficulteIA);
}

// =========================================================
// BOUCLE DE MISE À JOUR PRINCIPALE
// =========================================================

void Jeu::update(const Evenement& ev) {
    if (etatJeu == 0) { // Navigation dans les interfaces de menu
        int action = menu.update(ev);
        int etatM = menu.getEtatMenu(); 

        if (action == 0) return; // Aucune interaction détectée
        if (action == -1) { etatJeu = -1; return; } // Requête de fermeture de l'application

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
                int menuModes = modeActuel == 1 ? 1 : 2;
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
            }

            // Sélection du mode de jeu
            else if (etatM == 1 || etatM == 2) {
                if (action >= 10 && action <= 13) { 
                    modeActuel = action - 9; 
                    if (modeActuel == 1 || modeActuel == 3) {
                        menu.setEtatMenu(9);
                        menu.chargerBoutonsChoixDifficulteIA();
                    } else {
                        menu.setEtatMenu(4);
                        menu.chargerBoutonsChoixTheme();
                    }
                }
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
                etatJeu = 1; 
                moteur.initialiserCarte(modeActuel, difficulteIA);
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

        moteur.update(ev);
        int etatPartie = moteur.getEtatPartie();
        
        if (etatPartie != 0) {           
            etatJeu = 2;                 
            timerFin = 0;                
            
            if (modeActuel == 1 || modeActuel == 3) {
                if (etatPartie == 1) { resultatPartie = 1; profil.ajouterCredits(1, 50); } 
                else { resultatPartie = 2; profil.ajouterCredits(1, 10); }
            } else { 
                if (etatPartie == 1) { resultatPartie = 3; profil.ajouterCredits(1, 50); }
                else if (etatPartie == 3) { resultatPartie = 4; profil.ajouterCredits(2, 50); }
                else { resultatPartie = 2; }
            }
        }
    }
    else if (etatJeu == 2) { 
        timerFin++;
        if (timerFin >= 180) { etatJeu = 3; menu.chargerBoutonsFin(); }
    }
    else if (etatJeu == 3) { 
        int action = menu.update(ev);
        if (action == 20) { etatJeu = 1; moteur.initialiserCarte(modeActuel, difficulteIA); }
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