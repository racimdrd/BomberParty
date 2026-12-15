#include <iostream>

using namespace std;

#include "Application.h"

Application::Application() {
    timerDeplacementJ1 = 0;
    timerDeplacementJ2 = 0;
}

Application::~Application() {}

// Lecture des entrées utilisateur (Contrôleur)
void Application::lireEntrees(Evenement& ev) {
    SDL_Event event;
    Uint32 tempsActuel = SDL_GetTicks(); 

    // ==========================================
    // 1. Gestion des événements ponctuels
    // ==========================================
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) ev.quitter = true;
        
        else if (event.type == SDL_KEYDOWN) {
            if (event.key.keysym.sym == SDLK_x) ev.quitter = true;
            if (event.key.keysym.sym == SDLK_RETURN || event.key.keysym.sym == SDLK_KP_ENTER) ev.actionValider = true;
            
            if (event.key.repeat == 0) {
                if (event.key.keysym.sym == SDLK_SPACE) ev.j1_Bombe = true; 
                if (event.key.keysym.sym == SDLK_RETURN || event.key.keysym.sym == SDLK_KP_ENTER) ev.j2_Bombe = true; 
                if (event.key.keysym.sym == SDLK_ESCAPE || event.key.keysym.sym == SDLK_p) ev.pause = true;
            }
        }
        else if (event.type == SDL_MOUSEMOTION) { 
            ev.sourisX = event.motion.x; 
            ev.sourisY = event.motion.y; 
        }
        else if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) { 
            ev.clicSouris = true; 
            // Déclenchement du son de clic dans les interfaces de menu
        if (jeu.getEtatJeu() == 0 || jeu.getEtatJeu() == 3 || jeu.getEtatJeu() == 4) {
        affichage.jouerSonClic(); 
    }
        }
    }

    // ==========================================
    // 2. Traitement des déplacements continus
    // ==========================================
    const Uint8* state = SDL_GetKeyboardState(NULL);
    Uint32 delai = 150; // Délai d'échantillonnage pour le mouvement

    // --- Définition du mapping des touches ---
    SDL_Scancode ctrl_J1_Haut   = SDL_SCANCODE_W; // Mappage directionnel (Ajusté pour disposition AZERTY)
    SDL_Scancode ctrl_J1_Bas    = SDL_SCANCODE_S;
    SDL_Scancode ctrl_J1_Gauche = SDL_SCANCODE_A; 
    SDL_Scancode ctrl_J1_Droite = SDL_SCANCODE_D;

    SDL_Scancode ctrl_J2_Haut   = SDL_SCANCODE_UP;
    SDL_Scancode ctrl_J2_Bas    = SDL_SCANCODE_DOWN;
    SDL_Scancode ctrl_J2_Gauche = SDL_SCANCODE_LEFT;
    SDL_Scancode ctrl_J2_Droite = SDL_SCANCODE_RIGHT;

    // --- Traitement des inputs - Joueur 1 ---
    if (state[ctrl_J1_Haut] || state[ctrl_J1_Bas] || state[ctrl_J1_Gauche] || state[ctrl_J1_Droite]) {
        if (tempsActuel - timerDeplacementJ1 > delai) {
            
            if (state[ctrl_J1_Haut]) ev.j1_Haut = true;
            else if (state[ctrl_J1_Bas]) ev.j1_Bas = true;
            else if (state[ctrl_J1_Gauche]) ev.j1_Gauche = true;
            else if (state[ctrl_J1_Droite]) ev.j1_Droite = true;
            
            timerDeplacementJ1 = tempsActuel; 
        }
    }

    // --- Traitement des inputs - Joueur 2 ---
    if (state[ctrl_J2_Haut] || state[ctrl_J2_Bas] || state[ctrl_J2_Gauche] || state[ctrl_J2_Droite]) {
        if (tempsActuel - timerDeplacementJ2 > delai) {
            
            if (state[ctrl_J2_Haut]) ev.j2_Haut = true;
            else if (state[ctrl_J2_Bas]) ev.j2_Bas = true;
            else if (state[ctrl_J2_Gauche]) ev.j2_Gauche = true;
            else if (state[ctrl_J2_Droite]) ev.j2_Droite = true;
            
            timerDeplacementJ2 = tempsActuel; 
        }
    }
}


void Application::executer() {
    Evenement ev;
    ev.quitter = false;

    while (!ev.quitter && jeu.getEtatJeu() != -1) {
        
        // 1. Réinitialisation de l'état des événements
        ev.clicSouris = false; 
        ev.actionValider = false;
        ev.pause = false;
        ev.j1_Haut = false; ev.j1_Bas = false; ev.j1_Gauche = false; ev.j1_Droite = false;
        ev.j2_Haut = false; ev.j2_Bas = false; ev.j2_Gauche = false; ev.j2_Droite = false;
        ev.j1_Bombe = false; ev.j2_Bombe = false;
        
        // 2. Capture et traduction des événements SDL
        lireEntrees(ev);

        // --- Suivi du solde de crédits (Pré-mise à jour) ---
        int creditsAvant = jeu.getProfil().getCreditsJ1() + jeu.getProfil().getCreditsJ2();

        // 3. Mise à jour de la logique métier (Modèle)
        jeu.update(ev);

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