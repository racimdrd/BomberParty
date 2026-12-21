#include <iostream>

using namespace std;

#include "Application.h"

Application::Application() {
    sourisGaucheMaintenue = false;
    affichage.appliquerConfiguration(jeu.getConfiguration());
}

Application::~Application() {}

// Lecture des entrées utilisateur (Contrôleur)
void Application::lireEntrees(Evenement& ev) {
    SDL_Event event;

    // ==========================================
    // 1. Gestion des événements ponctuels
    // ==========================================
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) ev.quitter = true;
        
        else if (event.type == SDL_KEYDOWN) {
            if (event.key.repeat == 0) {
                if (!ev.nouvelleTouche) {
                    ev.nouvelleTouche = true;
                    ev.touchePressee = event.key.keysym.scancode;
                }

                if (!jeu.attendTouche()) {
                    const Configuration& configuration = jeu.getConfiguration();
                    if (event.key.keysym.sym == SDLK_x) ev.quitter = true;
                    if (event.key.keysym.sym == SDLK_RETURN
                        || event.key.keysym.sym == SDLK_KP_ENTER) {
                        ev.actionValider = true;
                    }
                    if (event.key.keysym.scancode
                        == configuration.getTouche(ActionTouche::J1_BOMBE)) {
                        ev.j1_Bombe = true;
                    }
                    if (event.key.keysym.scancode
                        == configuration.getTouche(ActionTouche::J2_BOMBE)
                        || event.key.keysym.scancode == SDL_SCANCODE_KP_ENTER) {
                        ev.j2_Bombe = true;
                    }
                    if (event.key.keysym.scancode == SDL_SCANCODE_ESCAPE
                        || event.key.keysym.scancode
                            == configuration.getTouche(ActionTouche::PAUSE)) {
                        ev.pause = true;
                    }
                }
            }
        }
        else if (event.type == SDL_MOUSEMOTION) { 
            ev.sourisX = event.motion.x; 
            ev.sourisY = event.motion.y; 
            sourisGaucheMaintenue = (event.motion.state & SDL_BUTTON_LMASK) != 0;
        }
        else if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) { 
            ev.clicSouris = true; 
            ev.sourisX = event.button.x;
            ev.sourisY = event.button.y;
            sourisGaucheMaintenue = true;
            // Déclenchement du son de clic dans les interfaces de menu
        if (jeu.getEtatJeu() == 0 || jeu.getEtatJeu() == 3 || jeu.getEtatJeu() == 4) {
        affichage.jouerSonClic(); 
    }
        }
        else if (event.type == SDL_MOUSEBUTTONUP && event.button.button == SDL_BUTTON_LEFT) {
            ev.sourisX = event.button.x;
            ev.sourisY = event.button.y;
            sourisGaucheMaintenue = false;
        }
    }
    ev.sourisGaucheMaintenue = sourisGaucheMaintenue;

    // ==========================================
    // 2. Lecture des déplacements maintenus
    // ==========================================
    const Uint8* state = SDL_GetKeyboardState(NULL);

    const Configuration& configuration = jeu.getConfiguration();
    ev.j1_Haut = state[configuration.getTouche(ActionTouche::J1_HAUT)];
    ev.j1_Bas = state[configuration.getTouche(ActionTouche::J1_BAS)];
    ev.j1_Gauche = state[configuration.getTouche(ActionTouche::J1_GAUCHE)];
    ev.j1_Droite = state[configuration.getTouche(ActionTouche::J1_DROITE)];
    ev.j2_Haut = state[configuration.getTouche(ActionTouche::J2_HAUT)];
    ev.j2_Bas = state[configuration.getTouche(ActionTouche::J2_BAS)];
    ev.j2_Gauche = state[configuration.getTouche(ActionTouche::J2_GAUCHE)];
    ev.j2_Droite = state[configuration.getTouche(ActionTouche::J2_DROITE)];
}


void Application::executer() {
    if (!affichage.estInitialise()) return;

    Evenement ev;
    ev.quitter = false;
    Uint32 dernierFrame = SDL_GetTicks();

    while (!ev.quitter && jeu.getEtatJeu() != -1) {
        Uint32 maintenant = SDL_GetTicks();
        ev.deltaTime = static_cast<float>(maintenant - dernierFrame) / 1000.0f;
        dernierFrame = maintenant;
        if (ev.deltaTime > 0.05f) ev.deltaTime = 0.05f;
        
        // 1. Réinitialisation de l'état des événements
        ev.clicSouris = false; 
        ev.actionValider = false;
        ev.pause = false;
        ev.j1_Haut = false; ev.j1_Bas = false; ev.j1_Gauche = false; ev.j1_Droite = false;
        ev.j2_Haut = false; ev.j2_Bas = false; ev.j2_Gauche = false; ev.j2_Droite = false;
        ev.j1_Bombe = false; ev.j2_Bombe = false;
        ev.nouvelleTouche = false;
        ev.touchePressee = SDL_SCANCODE_UNKNOWN;
        
        // 2. Capture et traduction des événements SDL
        lireEntrees(ev);

        // --- Suivi du solde de crédits (Pré-mise à jour) ---
        int creditsAvant = jeu.getProfil().getCreditsJ1() + jeu.getProfil().getCreditsJ2();

        // 3. Mise à jour de la logique métier (Modèle)
        jeu.update(ev);
        affichage.appliquerConfiguration(jeu.getConfiguration());

        // --- Suivi du solde de crédits (Post-mise à jour) ---
        int creditsApres = jeu.getProfil().getCreditsJ1() + jeu.getProfil().getCreditsJ2();
        
        // Déclenchement du retour audio en cas de transaction validée
        if (creditsApres < creditsAvant) {
            affichage.jouerSonAchat();
        }

        // 4. Rendu graphique de l'état courant (Vue)
        affichage.dessiner(jeu);

        SDL_Delay(16); 
    }
}