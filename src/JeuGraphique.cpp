#include "JeuGraphique.h"
#include "JoueurHumain.h"
#include "IA.h"
#include "Bombe.h"
#include "Obstacle.h"
#include "Bonus.h"
#include <iostream>
#include <string>
#include <algorithm>
#include <cmath>
#include <cctype>

using namespace std;

// ================= CHARGEMENT DES RESSOURCES =================

namespace {
constexpr Uint32 DUREE_TREMBLEMENT_MS = 140;
constexpr float DUREE_VIE_PARTICULE_CAISSE = 0.35f;

string nomFormatMatch(int manchesPourGagner) {
    if (manchesPourGagner == 2) return "BO3";
    if (manchesPourGagner == 3) return "BO5";
    return "1 MANCHE";
}
}

SDL_Texture* JeuGraphique::chargerImage(const char* c) {
    SDL_Surface* s = IMG_Load(c);
    if (!s) {
        cout << "ERREUR CHARGEMENT (" << c << ") : " << IMG_GetError() << endl;
        return nullptr;
    }
    SDL_Texture* t = SDL_CreateTextureFromSurface(renderer, s);
    if (!t) cout << "ERREUR TEXTURE (" << c << ") : " << SDL_GetError() << endl;
    SDL_FreeSurface(s); 
    return t;
}

JeuGraphique::JeuGraphique() {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) < 0) {
        cout << "Erreur SDL : " << SDL_GetError() << endl;
        return;
    }
    sdlInitialise = true;

    window = SDL_CreateWindow("Bomberparty", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1700, 800, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (!window) {
        cout << "Erreur fenêtre SDL : " << SDL_GetError() << endl;
        return;
    }
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) {
        cout << "Erreur renderer SDL : " << SDL_GetError() << endl;
        return;
    }
    SDL_RenderSetLogicalSize(renderer, 1700, 800);

    imageInitialise = IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG) != 0;
    if (TTF_Init() == 0) {
        ttfInitialise = true;
        police = TTF_OpenFont("data/police.ttf", 30);
        policeCompteARebours = TTF_OpenFont("data/police.ttf", 96);
    } else {
        cout << "Erreur SDL_ttf : " << TTF_GetError() << endl;
    }

    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) {
        cout << "Erreur SDL_mixer : " << Mix_GetError() << endl;
    } else {
        audioInitialise = true;
    }

    if (audioInitialise) {
        musiqueMenu = Mix_LoadMUS("data/audio/menu.mp3");
        musiqueJeu = Mix_LoadMUS("data/audio/combat.mp3");
        sonVictoire = Mix_LoadWAV("data/audio/victoire.wav");
        sonDefaite = Mix_LoadWAV("data/audio/defaite.wav");
        sonClic = Mix_LoadWAV("data/audio/clic.wav");
        sonAchat = Mix_LoadWAV("data/audio/achat.wav");
        sonExplosion = Mix_LoadWAV("data/audio/BruitExplosionBombe.wav");
    }
   
    etatAudioActuel = -1;

    // 1. Chargement des spritesheets d'entités
    for (int i = 0; i < 6; i++) textures["joueur_" + to_string(i)] = chargerImage(("data/SpriteSheet/joueur_" + to_string(i) + ".png").c_str());
    
    for (int i = 0; i < 12; i++) {
        SDL_Texture* texB = chargerImage(("data/SpriteSheet/bombe_" + to_string(i) + ".png").c_str());
        if (texB) textures["bombe_" + to_string(i)] = texB;

        textures["explosion_" + to_string(i)] = chargerImage((i == 0 ? "data/jeu/explosion_0.png" : "data/Boutique/explosion_" + to_string(i) + ".png").c_str());
    }

    // ==========================================
    // 1.bis Chargement des textures contextuelles de l'IA
    // ==========================================
    const string themesIA[] = {"campagne", "desert", "fantome", "neige", "medieval", "robot"};
    for (int i = 0; i < 6; i++) {
        SDL_Texture* texIA = chargerImage(("data/SpriteSheet/IA" + themesIA[i] + "SS.png").c_str());
        if (texIA) textures["ia_" + themesIA[i]] = texIA;
    }

    // 2. Chargement des ressources d'interface utilisateur (UI)
    for (int i = 0; i < 6; i++) textures["icon_joueur_" + to_string(i)] = chargerImage(("data/jeu/joueur_" + to_string(i) + ".png").c_str());
    for (int i = 0; i < 12; i++) {
        string rep = (i == 0) ? "data/jeu/bombe_0.png" : "data/Boutique/bombe_" + to_string(i) + ".png";
        textures["icon_bombe_" + to_string(i)] = chargerImage(rep.c_str());
    }

    // --- Textures génériques et indicateurs ---
    textures["gameover"] = chargerImage("data/jeu/gameover.png"); 
    textures["victoire"] = chargerImage("data/jeu/victoire.png");
    textures["victoire_j1"] = chargerImage("data/jeu/victoireJ1.png"); 
    textures["victoire_j2"] = chargerImage("data/jeu/victoireJ2.png"); 
    textures["bonus_coeur"] = chargerImage("data/Inventaire/sante.png"); 
    textures["bonus_bombe"] = chargerImage("data/Inventaire/bombe_plus.png");
    textures["bonus_rayon"] = chargerImage("data/Inventaire/feu.png"); 
    textures["bonus_bouclier"] = chargerImage("data/Inventaire/shield.png");
    textures["malus_crane"] = chargerImage("data/Inventaire/tetedemort.png"); 
    
    // --- Éléments d'interface d'accueil --- 
    textures["fond_menu"] = chargerImage("data/Fond/pagedaccueil.png");
    textures["retour"] = chargerImage("data/retour.png");
}

JeuGraphique::~JeuGraphique() {
    for (auto const& [nom, tex] : textures) if (tex) SDL_DestroyTexture(tex);
    textures.clear();

    if (musiqueMenu) Mix_FreeMusic(musiqueMenu);
    if (musiqueJeu) Mix_FreeMusic(musiqueJeu);
    
    if (sonVictoire) Mix_FreeChunk(sonVictoire);
    if (sonDefaite) Mix_FreeChunk(sonDefaite);
    if (sonClic) Mix_FreeChunk(sonClic);
    if (sonAchat) Mix_FreeChunk(sonAchat);
    if (sonExplosion) Mix_FreeChunk(sonExplosion);
    
    if (audioInitialise) Mix_CloseAudio();

    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    if (policeCompteARebours) TTF_CloseFont(policeCompteARebours);
    if (police) TTF_CloseFont(police);
    if (ttfInitialise) TTF_Quit();
    if (imageInitialise) IMG_Quit();
    if (sdlInitialise) SDL_Quit();
}

// ================= UTILITAIRES DE RENDU =================

void JeuGraphique::dessinerTexte(const char* txt, int x, int y, SDL_Color c) {
    if (!police) return; 
    SDL_Surface* s = TTF_RenderText_Solid(police, txt, c);
    SDL_Texture* t = SDL_CreateTextureFromSurface(renderer, s);
    SDL_Rect r = { x, y, s->w, s->h };
    SDL_RenderCopy(renderer, t, NULL, &r);
    SDL_DestroyTexture(t); SDL_FreeSurface(s);
}

void JeuGraphique::dessinerTexteCompteCentre(
    const char* txt, int centreX, int centreY, SDL_Color couleur) {
    if (!policeCompteARebours) return;
    SDL_Surface* surface = TTF_RenderText_Blended(
        policeCompteARebours, txt, couleur);
    if (!surface) return;
    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
    if (texture) {
        SDL_Rect destination = {
            centreX - surface->w / 2,
            centreY - surface->h / 2,
            surface->w,
            surface->h
        };
        SDL_RenderCopy(renderer, texture, nullptr, &destination);
        SDL_DestroyTexture(texture);
    }
    SDL_FreeSurface(surface);
}

void JeuGraphique::dessinerSprite(SDL_Texture* tex, int x, int y, int w, int h, Uint8 r, Uint8 g, Uint8 b) {
    SDL_Rect rect = { x, y, w, h };
    if (tex) SDL_RenderCopy(renderer, tex, NULL, &rect);
    else { 
        SDL_SetRenderDrawColor(renderer, r, g, b, 255); 
        SDL_RenderFillRect(renderer, &rect); 
    }
}

int JeuGraphique::getAnimationFrame(int nbFrames, float vitesse) {
    return (int)(SDL_GetTicks() / (1000.0f / vitesse)) % nbFrames;
}

void JeuGraphique::dessinerSpriteAnime(SDL_Texture* tex, int x, int y, int w, int h, int colonnes, int lignes, int frameX, int frameY) {
    if (!tex) return;
    int texW, texH;
    SDL_QueryTexture(tex, NULL, NULL, &texW, &texH);
    
    int frameW = texW / colonnes;
    int frameH = texH / lignes;

    SDL_Rect src = { frameX * frameW, frameY * frameH, frameW, frameH }; 
    SDL_Rect dest = { x, y, w, h }; 
    SDL_RenderCopy(renderer, tex, &src, &dest);
}

void JeuGraphique::dessinerSpritePersonnageAnime(
    SDL_Texture* tex, const Personnage& personnage, int x, int y, int w, int h,
    int colonnes, int lignes, int frameX, int frameY) {
    if (!tex) return;

    if (personnage.aBouclier()) {
        SDL_SetTextureColorMod(tex, 150, 225, 255);
    } else if (personnage.aMalusActif()) {
        SDL_SetTextureColorMod(tex, 255, 155, 155);
    }

    dessinerSpriteAnime(tex, x, y, w, h, colonnes, lignes, frameX, frameY);
    SDL_SetTextureColorMod(tex, 255, 255, 255);
}

void JeuGraphique::declencherTremblement(int intensite) {
    Uint32 maintenant = SDL_GetTicks();
    debutTremblement = maintenant;
    finTremblement = maintenant + DUREE_TREMBLEMENT_MS;
    intensiteTremblement = std::max(intensiteTremblement,
                                    std::clamp(intensite, 1, 5));
}

void JeuGraphique::actualiserTremblement(int etatJeu) {
    Uint32 maintenant = SDL_GetTicks();
    if (etatJeu != 1 || finTremblement == 0
        || SDL_TICKS_PASSED(maintenant, finTremblement)) {
        debutTremblement = 0;
        finTremblement = 0;
        intensiteTremblement = 0;
        decalageCameraX = 0;
        decalageCameraY = 0;
        return;
    }

    Uint32 dureeEcoulee = maintenant - debutTremblement;
    float progression = std::min(
        1.0f, dureeEcoulee / static_cast<float>(DUREE_TREMBLEMENT_MS));
    float enveloppe = 1.0f - progression;
    float secondes = dureeEcoulee / 1000.0f;
    decalageCameraX = static_cast<int>(std::lround(
        std::sin(secondes * 95.0f) * intensiteTremblement * enveloppe));
    decalageCameraY = static_cast<int>(std::lround(
        std::cos(secondes * 110.0f) * intensiteTremblement * enveloppe));
}

void JeuGraphique::effacer() { 
    SDL_SetRenderDrawColor(renderer, 20, 20, 50, 255); 
    SDL_RenderClear(renderer); 
}

void JeuGraphique::afficher() { SDL_RenderPresent(renderer); }

// ================= RENDU DES INTERFACES (UI) =================

void JeuGraphique::dessinerLeMenu(const Jeu& jeu) {
    const Menu& menu = jeu.getMenu();
    const ProfilJoueur& profil = jeu.getProfil();
    const Configuration& configuration = jeu.getConfiguration();

    // ==========================================
    // 0. Rendu de l'arrière-plan du menu
    // ==========================================
    if (textures.count("fond_menu") && textures["fond_menu"] != nullptr) {
        // Application de la texture sur les dimensions logiques
        dessinerSprite(textures["fond_menu"], 0, 0, 1700, 800, 255, 255, 255);
        
        // Application d'un filtre d'assombrissement (Overlay alpha)
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 160); 
        SDL_Rect voile = { 0, 0, 1700, 800 };
        SDL_RenderFillRect(renderer, &voile);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    }

    // ==========================================
    // 1. Rendu du titre contextuel
    // ==========================================
    dessinerTexte(menu.getTitreActuel().c_str(), 600, 150, {255, 215, 0, 255}); 
    const bool pageChoixCarteFormat = jeu.getEtatJeu() == 0
        && menu.getEtatMenu() == 11;
    if (pageChoixCarteFormat) {
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer, 12, 16, 29, 190);
        SDL_Rect panneauCarte = {300, 220, 1100, 150};
        SDL_Rect panneauFormat = {300, 400, 1100, 150};
        SDL_RenderFillRect(renderer, &panneauCarte);
        SDL_RenderFillRect(renderer, &panneauFormat);
        SDL_SetRenderDrawColor(renderer, 120, 135, 165, 150);
        SDL_RenderDrawRect(renderer, &panneauCarte);
        SDL_RenderDrawRect(renderer, &panneauFormat);
        SDL_SetRenderDrawColor(renderer, 120, 135, 165, 100);
        SDL_RenderDrawLine(renderer, 380, 385, 1320, 385);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

        dessinerTexte("CARTE", 800, 230, {255, 215, 0, 255});
        dessinerTexte("FORMAT", 800, 410, {255, 215, 0, 255});
    }

    // Rendu des métriques monétaires (Boutique)
    if (menu.getEtatMenu() == 3) {
        dessinerTexte(("J1 : " + to_string(profil.getCreditsJ1()) + " C").c_str(), 100, 80, {255, 215, 0, 255});
        dessinerTexte(("J2 : " + to_string(profil.getCreditsJ2()) + " C").c_str(), 1400, 80, {255, 215, 0, 255});
    }
    // Rendu des en-têtes (Inventaire)
    else if (menu.getEtatMenu() == 8) {
        dessinerTexte("INVENTAIRE J1", 350, 150, {255, 215, 0, 255});
        dessinerTexte("INVENTAIRE J2", 1000, 150, {255, 215, 0, 255});
    }
    if (menu.getEtatMenu() == 14) {
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer, 12, 16, 29, 215);
        SDL_Rect panneau = {350, 215, 1000, 470};
        SDL_RenderFillRect(renderer, &panneau);
        SDL_SetRenderDrawColor(renderer, 120, 135, 165, 180);
        SDL_RenderDrawRect(renderer, &panneau);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

        const Records& records = jeu.getRecords();
        dessinerTexte("SOLO CONTRE IA : VICTOIRES / DEFAITES",
                      520, 245, {255, 215, 0, 255});
        auto dessinerBilan = [&](const char* nom, DifficulteIA difficulte,
                                 int y) {
            const BilanDifficulte& bilan = records.getBilan(difficulte);
            const string ligne = string(nom) + " : "
                + to_string(bilan.victoires) + " / "
                + to_string(bilan.defaites);
            dessinerTexte(ligne.c_str(), 600, y, {255, 255, 255, 255});
        };
        dessinerBilan("FACILE", DifficulteIA::FACILE, 305);
        dessinerBilan("NORMAL", DifficulteIA::NORMAL, 360);
        dessinerBilan("DIFFICILE", DifficulteIA::DIFFICILE, 415);
        dessinerTexte(
            ("SERIE ACTUELLE : " + to_string(records.getSerieActuelle())
             + "    MEILLEURE SERIE : "
             + to_string(records.getMeilleureSerie())).c_str(),
            470, 500, {255, 255, 255, 255});
        dessinerTexte(
            ("CAISSES & : " + to_string(records.getTotalCaissesDetruites())
             + "    BOMBES POSEES : "
             + to_string(records.getTotalBombesPosees())).c_str(),
            470, 570, {255, 255, 255, 255});
    }
    if (menu.getEtatMenu() == 10 && !menu.getMessageParametres().empty()) {
        dessinerTexte(menu.getMessageParametres().c_str(), 500, 760, {255, 215, 0, 255});
    }
    if (menu.getEtatMenu() == 10) {
        bool musiqueSurvolee = false;
        bool effetsSurvoles = false;
        for (const Bouton& bouton : menu.getBoutons()) {
            if (bouton.id == 501) musiqueSurvolee = bouton.estSurvole;
            if (bouton.id == 504) effetsSurvoles = bouton.estSurvole;
        }
        dessinerSliderVolume(Menu::SLIDER_MUSIQUE_X, configuration.volumeMusique,
                             musiqueSurvolee);
        dessinerSliderVolume(Menu::SLIDER_EFFETS_X, configuration.volumeEffets,
                             effetsSurvoles);
        std::string volumeMusique = std::to_string(configuration.volumeMusique) + "%";
        std::string volumeEffets = std::to_string(configuration.volumeEffets) + "%";
        dessinerTexte(volumeMusique.c_str(),
                      Menu::SLIDER_MUSIQUE_X + Menu::SLIDER_LARGEUR + 25,
                      Menu::SLIDER_Y - 15, {255, 255, 255, 255});
        dessinerTexte(volumeEffets.c_str(),
                      Menu::SLIDER_EFFETS_X + Menu::SLIDER_LARGEUR + 25,
                      Menu::SLIDER_Y - 15, {255, 255, 255, 255});
    }

    // ==========================================
    // 2. Rendu des éléments interactifs (Boutons)
    // ==========================================
    for (const Bouton& btn : menu.getBoutons()) {
        SDL_Color couleur = btn.estSurvole ? SDL_Color{255, 215, 0, 255} : SDL_Color{255, 255, 255, 255};

        // Indication visuelle des états désactivés
        if (menu.getEtatMenu() == 7 && btn.id >= 71 && btn.id <= 73) {
            int slot = btn.id - 70;
            if (!profil.sauvegardeExiste(slot)) {
                couleur = {100, 100, 100, 255}; 
            }
        }

        // --- Rendu des aperçus d'objets ---
        if ((menu.getEtatMenu() == 3 || menu.getEtatMenu() == 8) && 
            ((btn.id >= 100 && btn.id <= 221) || (btn.id >= 300 && btn.id <= 421))) {
            
            int joueur = (btn.id >= 400) ? 2 : (btn.id >= 300 ? 1 : (btn.id >= 200 ? 2 : 1));
            int baseID = (btn.id >= 300) ? (joueur * 100 + 200) : (joueur * 100);
            int cat = (btn.id >= baseID + 10) ? 1 : 0; 
            int id = btn.id - baseID - (cat * 10); 
            
            string pre = (cat == 0) ? "icon_joueur_" : "icon_bombe_";
            if (textures.count(pre + to_string(id))) {
                dessinerSprite(textures[pre + to_string(id)], btn.x - 75, btn.y - 10, 60, 60, 255, 255, 255);
            }
        }
        
        // --- Rendu du contenu du bouton ---
        if (pageChoixCarteFormat && btn.id >= 60 && btn.id <= 66) {
            const bool boutonPrincipal = btn.id == 66;
            const bool selectionne = !btn.texte.empty() && btn.texte.front() == '[';
            SDL_Rect cadre = {btn.x, btn.y, btn.w, btn.h};
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
            if (boutonPrincipal) {
                SDL_SetRenderDrawColor(renderer,
                    btn.estSurvole ? 155 : 105, btn.estSurvole ? 115 : 78,
                    24, 225);
            } else if (selectionne) {
                SDL_SetRenderDrawColor(renderer,
                    btn.estSurvole ? 115 : 82, btn.estSurvole ? 90 : 64,
                    28, 210);
            } else {
                SDL_SetRenderDrawColor(renderer,
                    btn.estSurvole ? 70 : 35, btn.estSurvole ? 78 : 42,
                    btn.estSurvole ? 100 : 57, btn.estSurvole ? 190 : 145);
            }
            SDL_RenderFillRect(renderer, &cadre);

            if (boutonPrincipal || selectionne) {
                SDL_SetRenderDrawColor(renderer, 255, 205, 70, 255);
            } else if (btn.estSurvole) {
                SDL_SetRenderDrawColor(renderer, 180, 190, 215, 220);
            } else {
                SDL_SetRenderDrawColor(renderer, 105, 115, 140, 180);
            }
            SDL_RenderDrawRect(renderer, &cadre);
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

            SDL_Color couleurBouton = boutonPrincipal || selectionne
                ? SDL_Color{255, 220, 120, 255}
                : btn.estSurvole ? SDL_Color{255, 255, 255, 255}
                                 : SDL_Color{205, 210, 220, 255};
            int largeurTexte = 0;
            int hauteurTexte = 0;
            if (police) TTF_SizeText(police, btn.texte.c_str(),
                                     &largeurTexte, &hauteurTexte);
            int texteX = btn.x + (btn.w - largeurTexte) / 2;
            int texteY = btn.y + (btn.h - hauteurTexte) / 2;
            dessinerTexte(btn.texte.c_str(), texteX, texteY, couleurBouton);
        } else if (btn.id == 5) {
            dessinerEngrenage(btn);
        } else if (btn.id == 501 || btn.id == 504) {
            continue;
        } else if (btn.id == 98 || btn.id == 99) {
            // Feedback visuel de survol (Hover)
            if (btn.estSurvole) {
                SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
                SDL_SetRenderDrawColor(renderer, 255, 255, 255, 50);
                SDL_Rect fondSurvol = { btn.x, btn.y, btn.w, btn.h };
                SDL_RenderFillRect(renderer, &fondSurvol);
                SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
            }
            // Rendu de l'icône de retour
            if (textures.count("retour")) {
                dessinerSprite(textures["retour"], btn.x, btn.y, 50, 50, 255, 255, 255);
            }
        } else if (menu.getEtatMenu() == 10 && btn.id >= 520 && btn.id < 520 + static_cast<int>(Configuration::NOMBRE_TOUCHES)) {
            std::string texte = btn.texte;
            if (texte.find(" : EN ATTENTE") == std::string::npos) {
                ActionTouche action = static_cast<ActionTouche>(btn.id - 520);
                SDL_Scancode scancode = configuration.getTouche(action);
                SDL_Keycode keycode = SDL_GetKeyFromScancode(scancode);
                const char* nom = SDL_GetKeyName(keycode);
                std::string nomTouche = nom && *nom ? nom : SDL_GetScancodeName(scancode);
                if (nomTouche.size() == 1) {
                    nomTouche[0] = static_cast<char>(
                        std::toupper(static_cast<unsigned char>(nomTouche[0])));
                }
                texte += " : " + nomTouche;
            }
            dessinerTexte(texte.c_str(), btn.x, btn.y, couleur);
        } else {
            if (menu.getEtatMenu() == 10 && (btn.id == 531 || btn.id == 532) && police) {
                int largeurTexte = 0;
                int hauteurTexte = 0;
                TTF_SizeText(police, btn.texte.c_str(), &largeurTexte, &hauteurTexte);
                dessinerTexte(btn.texte.c_str(),
                              btn.x + (btn.w - largeurTexte) / 2,
                              btn.y + (btn.h - hauteurTexte) / 2, couleur);
            } else {
            // Rendu textuel standard
                dessinerTexte(btn.texte.c_str(), btn.x, btn.y, couleur);
            }
        }
    }
}

void JeuGraphique::dessinerEngrenage(const Bouton& bouton) {
    const int centreX = bouton.x + bouton.w / 2;
    const int centreY = bouton.y + bouton.h / 2;
    SDL_SetRenderDrawColor(renderer,
        255, bouton.estSurvole ? 235 : 255, bouton.estSurvole ? 190 : 255, 255);

    for (int dent = 0; dent < 8; dent++) {
        const double angle = dent * 3.14159265358979323846 / 4.0;
        const double perpendiculaireX = -std::sin(angle);
        const double perpendiculaireY = std::cos(angle);
        for (int epaisseur = -1; epaisseur <= 1; epaisseur++) {
            int x1 = static_cast<int>(std::lround(centreX + std::cos(angle) * 11
                                                  + perpendiculaireX * epaisseur));
            int y1 = static_cast<int>(std::lround(centreY + std::sin(angle) * 11
                                                  + perpendiculaireY * epaisseur));
            int x2 = static_cast<int>(std::lround(centreX + std::cos(angle) * 18
                                                  + perpendiculaireX * epaisseur));
            int y2 = static_cast<int>(std::lround(centreY + std::sin(angle) * 18
                                                  + perpendiculaireY * epaisseur));
            SDL_RenderDrawLine(renderer, x1, y1, x2, y2);
        }
    }

    for (int segment = 0; segment < 32; segment++) {
        double angle1 = segment * 2.0 * 3.14159265358979323846 / 32.0;
        double angle2 = (segment + 1) * 2.0 * 3.14159265358979323846 / 32.0;
        SDL_RenderDrawLine(renderer,
            static_cast<int>(std::lround(centreX + std::cos(angle1) * 11)),
            static_cast<int>(std::lround(centreY + std::sin(angle1) * 11)),
            static_cast<int>(std::lround(centreX + std::cos(angle2) * 11)),
            static_cast<int>(std::lround(centreY + std::sin(angle2) * 11)));
    }

    for (int segment = 0; segment < 24; segment++) {
        double angle1 = segment * 2.0 * 3.14159265358979323846 / 24.0;
        double angle2 = (segment + 1) * 2.0 * 3.14159265358979323846 / 24.0;
        SDL_RenderDrawLine(renderer,
            static_cast<int>(std::lround(centreX + std::cos(angle1) * 4)),
            static_cast<int>(std::lround(centreY + std::sin(angle1) * 4)),
            static_cast<int>(std::lround(centreX + std::cos(angle2) * 4)),
            static_cast<int>(std::lround(centreY + std::sin(angle2) * 4)));
    }
}

void JeuGraphique::dessinerSliderVolume(int x, int volume, bool survole) {
    volume = std::clamp(volume, 0, 100);
    const int y = Menu::SLIDER_Y;
    const int progression = Menu::SLIDER_LARGEUR * volume / 100;
    SDL_Rect fond = {x, y, Menu::SLIDER_LARGEUR, 12};
    SDL_SetRenderDrawColor(renderer, 70, 70, 85, 255);
    SDL_RenderFillRect(renderer, &fond);

    SDL_Rect rempli = {x, y, progression, 12};
    SDL_SetRenderDrawColor(renderer, survole ? 255 : 220, 180, 45, 255);
    SDL_RenderFillRect(renderer, &rempli);

    SDL_Rect curseur = {x + progression - 8, y - 6, 16, 24};
    SDL_SetRenderDrawColor(renderer, 245, 245, 245, 255);
    SDL_RenderFillRect(renderer, &curseur);
    SDL_SetRenderDrawColor(renderer, survole ? 255 : 180, 180, 180, 255);
    SDL_RenderDrawRect(renderer, &curseur);
}

// ================= ROUTINES DE RENDU DES ENTITÉS =================

void JeuGraphique::dessinerUnObstacle(Obstacle* o, int px, int py) {
    if (o->estDestructible()) {
        int v = ((int)o->getX() * 7 + (int)o->getY() * 3) % 2; 
        dessinerSprite(v == 0 ? textures["mur_destructible_1"] : textures["mur_destructible_2"], px, py, 50, 50, 255, 255, 255);
    } else dessinerSprite(textures["mur_fixe"], px, py, 50, 50, 255, 255, 255);
}

void JeuGraphique::dessinerUnBonus(Bonus* b, int px, int py) {
    int ty = b->getType();
    SDL_Texture* tB[5] = { textures["malus_crane"], textures["bonus_coeur"], textures["bonus_bombe"], textures["bonus_rayon"], textures["bonus_bouclier"] };
    dessinerSprite((ty >= 0 && ty <= 4) ? tB[ty] : tB[0], px, py, 40, 40, 255, 255, 255);
}


void JeuGraphique::dessinerUneBombe(Bombe* b, const Jeu& jeu, int px, int py) {
    int idProprio = b->getIdProprietaire();
    const float tempsRestant = b->getTimer();
    
    // Déclenchement de l'effet visuel d'explosion
    if (tempsRestant < 0.5f) {
        
        // Verrou d'exécution unique pour l'effet sonore
        if (!b->getSonJoue() && jeu.getEtatJeu() == 1) {
            jouerSonExplosion();
            b->marquerSonJoue(); 
            const int directions[4][2] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};
            int porteeMax = 0;
            for (const auto& direction : directions) {
                porteeMax = max(porteeMax, b->getFlamme(
                    direction[0], direction[1], jeu.getMoteur()));
            }
            declencherTremblement(1 + porteeMax);
        }
        
        int idExplo = idProprio == 1
            ? jeu.getProfil().getExploEquipe(1)
            : (idProprio == 2 && jeu.getMoteur().getNombreIAActives() == 0
                ? jeu.getProfil().getExploEquipe(2)
                : b->getIdSpriteBombe());
        idExplo = std::clamp(idExplo, 0, 11);
        dessinerExplosion(b, jeu.getMoteur(), textures["explosion_" + to_string(idExplo)]); 
    }
    else {
        int idBombe = std::clamp(b->getIdSpriteBombe(), 0, 11);
        float tempsInitial = 3.0f;
        float ratio = 1.0f - (tempsRestant / tempsInitial);
        int frameIndex = std::clamp(static_cast<int>(ratio * 15.0f), 0, 15);
        dessinerSpriteAnime(
            textures["bombe_" + to_string(idBombe)], px, py, 55, 55, 4, 4,
            frameIndex % 4, frameIndex / 4);
    }
}
void JeuGraphique::dessinerUnJoueur(JoueurHumain* jh, const Jeu& jeu, int& idHUD, int px, int py) {
    SDL_Texture* tex = textures["joueur_" + to_string(jh->getIdentifiantSkin())];

    int ligne = 1; 
    if (jh->getRegard() == 1) ligne = 0;      
    else if (jh->getRegard() == 0) ligne = 1; 
    else if (jh->getRegard() == 2) ligne = 2; 
    else if (jh->getRegard() == 3) ligne = 3; 

    int colonne = 0; 
    if (jh->getDirectionX() != 0 || jh->getDirectionY() != 0) {
        colonne = 1 + getAnimationFrame(3, 8.0f); 
    }

    dessinerSpritePersonnageAnime(
        tex, *jh, px, py, 55, 55, 4, 4, colonne, ligne);
    
    if (idHUD == 1) dessinerHUD(jh, 0, 1, jeu.getProfil().getCreditsJ1());
    else dessinerHUD(jh, 1475, 2, jeu.getProfil().getCreditsJ2());
    idHUD++;
}

void JeuGraphique::dessinerExplosion(Bombe* b, const MoteurJeu& m, SDL_Texture* tex) {
    dessinerSprite(tex, b->getX()*5+225+decalageCameraX,
                   b->getY()*5+100+decalageCameraY, 55, 55, 255, 100, 0);
    int dirs[4][2] = {{0,-1}, {0,1}, {-1,0}, {1,0}};
    for (int d = 0; d < 4; d++) {
        int taille = b->getFlamme(dirs[d][0], dirs[d][1], m); 
        for (int k = 1; k <= taille; k++) {
            dessinerSprite(tex,
                (b->getX() + dirs[d][0]*k*10)*5 + 225 + decalageCameraX,
                (b->getY() + dirs[d][1]*k*10)*5 + 100 + decalageCameraY,
                55, 55, 255, 100, 0);
        }
    }
}

void JeuGraphique::dessinerHUD(JoueurHumain* j, int offsetX, int id, int credits) {
    dessinerSprite(nullptr, offsetX, 0, 225, 800, 40, 40, 50); 
    SDL_SetRenderDrawColor(renderer, 200, 200, 200, 255); 
    SDL_RenderDrawLine(renderer, offsetX == 0 ? 225 : offsetX, 0, offsetX == 0 ? 225 : offsetX, 800); 
    
    SDL_Color blc={255,255,255,255}, jn={255,215,0,255};
    dessinerTexte(("INV J" + to_string(id)).c_str(), offsetX + 20, 50, jn);

    auto draw = [&](SDL_Texture* t, string v, int y) {
        dessinerSprite(t, offsetX + 10, y, 50, 50, 255, 255, 255); 
        dessinerTexte(v.c_str(), offsetX + 70, y + 10, blc);
    };

    draw(textures["bonus_coeur"], " x " + to_string(j->getPointsDeVie()), 150);
    draw(textures["bonus_bombe"], " x " + to_string(j->getNbBombesMax()), 250);
    draw(textures["bonus_rayon"], " x " + to_string(j->getPorteeBombe()), 350);
    draw(textures["bonus_bouclier"], j->aBouclier() ? " OUI" : " NON", 450);
    dessinerTexte(("CREDITS: " + to_string(credits)).c_str(), offsetX + 15, 600, jn);
}

// ================= RENDU DE LA SCÈNE DE JEU =================

void JeuGraphique::dessinerLeJeu(const Jeu& jeu) {
    dessinerSprite(textures["fond"], 225 + decalageCameraX,
                   100 + decalageCameraY, 1250, 600, 255, 255, 255);
    dessinerSprite(nullptr, 1475, 0, 225, 800, 40, 40, 50); // Zone d'interface latérale

    int idHUD = 1;
    const TableauDynamique& toutes = jeu.getMoteur().getToutesLesEntites();
    
    for(int i = 0; i < toutes.getTaille(); i++) {
        Entite* e = toutes.getElement(i);
        if (!e || e->estDetruit()) continue;
        int px = e->getX() * 5 + 225 + decalageCameraX;
        int py = e->getY() * 5 + 100 + decalageCameraY;

        if (Obstacle* o = dynamic_cast<Obstacle*>(e)) dessinerUnObstacle(o, px, py);
        else if (Bonus* b = dynamic_cast<Bonus*>(e)) dessinerUnBonus(b, px, py);
        else if (Bombe* b = dynamic_cast<Bombe*>(e)) dessinerUneBombe(b, jeu, px, py);
        else if (JoueurHumain* jh = dynamic_cast<JoueurHumain*>(e)) dessinerUnJoueur(jh, jeu, idHUD, px, py);
        
       // ==========================================
        // Rendu du personnage non-joueur (IA)
        // ==========================================
        else if (IA* ia = dynamic_cast<IA*>(e)) {
            const string cleSkin = "joueur_" + to_string(ia->getIdentifiantSkin());
            SDL_Texture* textureIA = textures.count(cleSkin) ? textures[cleSkin] : nullptr;
            int ligne = 1;
            const int direction = ia->getDirectionAnimation();
            if (direction == 3) ligne = 0;
            else if (direction == 2) ligne = 2;
            else if (direction == 1) ligne = 3;

            if (textureIA) {
                dessinerSpritePersonnageAnime(
                    textureIA, *ia, px, py, 55, 55, 4, 4,
                    ia->getFrameAnimation(), ligne);
            } else if (textures["ennemi"]) {
                static const SDL_Color teintesIA[] = {
                    {255, 115, 115, 255}, {115, 210, 255, 255},
                    {180, 130, 255, 255}
                };
                const SDL_Color teinte = teintesIA[
                    static_cast<std::size_t>((ia->getIdParticipant() - 2) % 3)];
                SDL_SetTextureColorMod(
                    textures["ennemi"], teinte.r, teinte.g, teinte.b);
                dessinerSprite(
                    textures["ennemi"], px, py, 55, 55,
                    teinte.r, teinte.g, teinte.b);
                SDL_SetTextureColorMod(textures["ennemi"], 255, 255, 255);
            }
        }

        int mancheAffichee = jeu.getScoreMatch().manchesJouees
            + (jeu.getEtatJeu() == 2 || jeu.getEtatJeu() == 3 ? 0 : 1);
        if (jeu.getMoteur().getNombreIAActives() > 1) {
            string resumeMatch = nomFormatMatch(jeu.getManchesPourGagner())
                + "  " + to_string(jeu.getMoteur().getNombreParticipants())
                + " COMBATTANTS  MANCHE " + to_string(mancheAffichee);
            dessinerTexte(resumeMatch.c_str(), 600, 25, {255, 255, 255, 255});
        } else {
            string adversaire = (jeu.getMoteur().getModeActuel() == 1
                                 || jeu.getMoteur().getModeActuel() == 3) ? "IA" : "J2";
            string resumeMatch = nomFormatMatch(jeu.getManchesPourGagner())
                + "  J1 " + to_string(jeu.getScoreMatch().victoiresJ1)
                + " - " + to_string(jeu.getScoreMatch().victoiresJ2) + " " + adversaire
                + "  MANCHE " + to_string(mancheAffichee);
            dessinerTexte(resumeMatch.c_str(), 600, 25, {255, 255, 255, 255});
        }
    }

    const MoteurJeu& moteur = jeu.getMoteur();
    if (moteur.getNombreIAActives() > 1) {
        dessinerTexte("COMBATTANTS", 1490, 25, {255, 215, 0, 255});
        const int nombreParticipants = moteur.getNombreParticipants();
        const int intervalle = 700 / nombreParticipants;
        for (int id = 1; id <= nombreParticipants; ++id) {
            const string nom = id == 1 ? "J1" : "IA " + to_string(id - 1);
            const bool vivant = moteur.estParticipantVivant(id);
            const int y = 65 + (id - 1) * intervalle;
            dessinerTexte(nom.c_str(), 1490, y, {255, 255, 255, 255});
            dessinerTexte(vivant ? "VIVANT" : "ELIMINE", 1490, y + 35,
                          vivant ? SDL_Color{90, 230, 120, 255}
                                 : SDL_Color{210, 100, 100, 255});
            const string score = "Manches: "
                + to_string(jeu.getScoreMatch().getVictoiresParticipant(id));
            dessinerTexte(score.c_str(), 1490, y + 70, {230, 230, 240, 255});
        }
    }

    int secondesChrono = moteur.getSecondesChronoAffiche();
    string texteChrono;
    if (moteur.estMortSubiteActive() && moteur.getChronoManche() <= 0.0f) {
        texteChrono = "MORT SUBITE +" + to_string(-secondesChrono) + " s";
    } else {
        texteChrono = "TEMPS: " + to_string(max(0, secondesChrono)) + " s";
        if (moteur.estMortSubiteActive()) texteChrono += " - MORT SUBITE";
    }
    SDL_Color couleurChrono = moteur.estMortSubiteActive()
        ? SDL_Color{255, 60, 60, 255} : SDL_Color{255, 255, 255, 255};
    dessinerTexte(texteChrono.c_str(), 780, 62, couleurChrono);
    dessinerParticulesCaisses();
}

void JeuGraphique::actualiserParticulesCaisses(const Jeu& jeu, int etatJeu) {
    const Uint32 maintenant = SDL_GetTicks();
    if (etatJeu != 1) {
        particulesCaisses.clear();
        caissesConnues.clear();
        caissesConnuesInitialisees = false;
        derniereMiseAJourParticules = maintenant;
        return;
    }

    const float deltaTemps = derniereMiseAJourParticules == 0
        ? 0.0f
        : (maintenant - derniereMiseAJourParticules) / 1000.0f;
    derniereMiseAJourParticules = maintenant;

    std::set<std::pair<int, int>> caissesActuelles;
    const TableauDynamique& entites = jeu.getMoteur().getToutesLesEntites();
    for (int i = 0; i < entites.getTaille(); ++i) {
        Entite* entite = entites.getElement(i);
        Obstacle* obstacle = dynamic_cast<Obstacle*>(entite);
        if (!obstacle || obstacle->estDetruit() || !obstacle->estDestructible()) {
            continue;
        }
        caissesActuelles.emplace(
            static_cast<int>(std::lround(obstacle->getX())),
            static_cast<int>(std::lround(obstacle->getY())));
    }

    if (!caissesConnuesInitialisees) {
        caissesConnues = caissesActuelles;
        caissesConnuesInitialisees = true;
    } else {
        static const Uint8 couleurs[][3] = {
            {190, 92, 38}, {224, 124, 48}, {246, 165, 64}
        };
        for (const auto& position : caissesConnues) {
            if (caissesActuelles.count(position) != 0) continue;
            const float centreX = position.first * 5.0f + 250.0f;
            const float centreY = position.second * 5.0f + 125.0f;
            constexpr int NOMBRE_PARTICULES = 12;
            for (int i = 0; i < NOMBRE_PARTICULES; ++i) {
                const float angle =
                    i * (2.0f * 3.14159265358979323846f / NOMBRE_PARTICULES);
                const float vitesse = 70.0f + (i % 4) * 22.0f;
                const Uint8* couleur = couleurs[i % 3];
                particulesCaisses.push_back({
                    centreX,
                    centreY,
                    std::cos(angle) * vitesse,
                    std::sin(angle) * vitesse - 35.0f,
                    0.0f,
                    couleur[0],
                    couleur[1],
                    couleur[2]
                });
            }
        }
        caissesConnues = std::move(caissesActuelles);
    }

    for (ParticuleCaisse& particule : particulesCaisses) {
        particule.age += deltaTemps;
        particule.x += particule.vitesseX * deltaTemps;
        particule.y += particule.vitesseY * deltaTemps;
        particule.vitesseY += 240.0f * deltaTemps;
    }
    particulesCaisses.erase(
        std::remove_if(particulesCaisses.begin(), particulesCaisses.end(),
            [](const ParticuleCaisse& particule) {
                return particule.age >= DUREE_VIE_PARTICULE_CAISSE;
            }),
        particulesCaisses.end());
}

void JeuGraphique::dessinerParticulesCaisses() {
    if (particulesCaisses.empty()) return;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for (const ParticuleCaisse& particule : particulesCaisses) {
        const float progression = std::clamp(
            particule.age / DUREE_VIE_PARTICULE_CAISSE, 0.0f, 1.0f);
        SDL_SetRenderDrawColor(
            renderer, particule.rouge, particule.vert, particule.bleu,
            static_cast<Uint8>(255.0f * (1.0f - progression)));
        SDL_Rect carre = {
            static_cast<int>(std::lround(particule.x + decalageCameraX)),
            static_cast<int>(std::lround(particule.y + decalageCameraY)),
            5, 5
        };
        SDL_RenderFillRect(renderer, &carre);
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}


void JeuGraphique::dessiner(const Jeu& jeu) {

    if (jeu.getEtatJeu() == -1) return; 

    // 1. Chargement dynamique des ressources contextuelles
    if (themeCharge != jeu.getMenu().getThemeActuel()) {
        chargerTheme(jeu.getMenu().getThemeActuel());
        themeCharge = jeu.getMenu().getThemeActuel(); 
    }

    // 2. Routines de mise à jour du moteur audio
    int etatJeu = jeu.getEtatJeu();
    actualiserTremblement(etatJeu);
    actualiserParticulesCaisses(jeu, etatJeu);
    if (audioInitialise) {
        if (etatJeu == 1 && etatAudioActuel != 1) {
            if (etatAudioActuel == 4) Mix_ResumeMusic();
            else if (musiqueJeu) Mix_PlayMusic(musiqueJeu, -1);
            else Mix_HaltMusic();
            etatAudioActuel = 1;
        }
        else if (etatJeu == 4 && etatAudioActuel != 4) {
            Mix_PauseMusic();
            etatAudioActuel = 4;
        }
        else if (etatJeu == 2 && etatAudioActuel != 2) {
            Mix_HaltMusic();
            int res = jeu.getResultatPartie();
            if (jeu.getMoteur().getNombreIAActives() > 1) {
                Mix_Chunk* son = res == 1 ? sonVictoire : sonDefaite;
                if (son) Mix_PlayChannel(-1, son, 0);
            } else if (res == 2 && sonDefaite) Mix_PlayChannel(-1, sonDefaite, 0);
            else if ((res >= 1 && res <= 4) && res != 2 && sonVictoire) {
                Mix_PlayChannel(-1, sonVictoire, 0);
            }
            etatAudioActuel = 2;
        }
        else if ((etatJeu == 0 || etatJeu == 3) && etatAudioActuel != 0) {
            if (musiqueMenu) Mix_PlayMusic(musiqueMenu, -1);
            etatAudioActuel = 0;
        }
    }


    // 3. Effacement et composition du buffer de rendu
    effacer(); 

    if (etatJeu == 0) {
        dessinerLeMenu(jeu); 
    } 
    else {
        dessinerLeJeu(jeu);

        if (etatJeu == 1
            && (jeu.getTempsCompteAReboursDebut() > 0.0f
                || jeu.afficheIndicateurGo())) {
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(renderer, 0, 0, 0, 105);
            SDL_Rect voile = {225, 100, 1250, 600};
            SDL_RenderFillRect(renderer, &voile);
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

            if (jeu.getTempsCompteAReboursDebut() > 0.0f) {
                const int seconde = static_cast<int>(
                    std::ceil(jeu.getTempsCompteAReboursDebut()));
                const string texte = to_string(seconde);
                dessinerTexteCompteCentre(
                    texte.c_str(), 850, 400, {255, 215, 0, 255});
            } else {
                dessinerTexteCompteCentre(
                    "GO !", 850, 400, {255, 255, 255, 255});
            }
        }
        
        if (etatJeu >= 2) {
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(renderer, 0, 0, 0, 190);
            SDL_Rect v = { 0, 0, 1700, 800 }; 
            SDL_RenderFillRect(renderer, &v);
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

            if (etatJeu == 2) {
                int res = jeu.getResultatPartie();
                string resultatManche;
                if (jeu.getMoteur().getNombreIAActives() > 1) {
                    if (res == 5) {
                        resultatManche = "DOUBLE KO - MANCHE REJOUEE";
                    } else {
                        const string gagnant = res == 1 ? "JOUEUR 1"
                            : "IA " + to_string(res - 1);
                        resultatManche = gagnant + " REMPORTE LA MANCHE";
                    }
                } else if (res == 1 || res == 3) resultatManche = "JOUEUR 1 REMPORTE LA MANCHE";
                else if (res == 4) resultatManche = "JOUEUR 2 REMPORTE LA MANCHE";
                else if ((jeu.getMoteur().getModeActuel() == 1
                          || jeu.getMoteur().getModeActuel() == 3) && res == 2) {
                    resultatManche = "L'IA REMPORTE LA MANCHE";
                } else {
                    resultatManche = "DOUBLE KO - MANCHE REJOUEE";
                }
                dessinerTexte(resultatManche.c_str(), 470, 280, {255, 255, 255, 255});

                if (jeu.getMoteur().getNombreIAActives() > 1) {
                    for (int id = 1; id <= jeu.getMoteur().getNombreParticipants(); ++id) {
                        const string nom = id == 1 ? "J1" : "IA " + to_string(id - 1);
                        const string score = nom + " : "
                            + to_string(jeu.getScoreMatch().getVictoiresParticipant(id));
                        dessinerTexte(score.c_str(), 760, 340 + (id - 1) * 42,
                                      {255, 215, 0, 255});
                    }
                    dessinerTexte(
                        jeu.estMatchTermine() ? "MATCH TERMINE" : "MANCHE SUIVANTE",
                        700, 530, {255, 255, 255, 255});
                } else {
                    string adversaire = (jeu.getMoteur().getModeActuel() == 1
                                         || jeu.getMoteur().getModeActuel() == 3)
                        ? "IA" : "J2";
                    string score = "SCORE J1-" + adversaire + " : "
                        + to_string(jeu.getScoreMatch().victoiresJ1) + " - "
                        + to_string(jeu.getScoreMatch().victoiresJ2);
                    dessinerTexte(score.c_str(), 650, 350, {255, 215, 0, 255});
                    dessinerTexte(
                        jeu.estMatchTermine() ? "MATCH TERMINE" : "MANCHE SUIVANTE",
                        700, 420, {255, 255, 255, 255});
                }
            } 
            else if (etatJeu == 3 || etatJeu == 4) {
                dessinerLeMenu(jeu);
                if (etatJeu == 3) {
                    string vainqueur;
                    if (jeu.getMoteur().getNombreIAActives() > 1) {
                        const int gagnant = jeu.getScoreMatch().getVainqueur();
                        vainqueur = gagnant == 1 ? "JOUEUR 1"
                            : "IA " + to_string(gagnant - 1);
                    } else if (jeu.getScoreMatch().victoiresJ1 >= jeu.getManchesPourGagner()) {
                        vainqueur = "JOUEUR 1";
                    } else if (jeu.getMoteur().getModeActuel() == 1
                               || jeu.getMoteur().getModeActuel() == 3) {
                        vainqueur = "IA";
                    } else {
                        vainqueur = "JOUEUR 2";
                    }
                    string scoreFinal = "MATCH TERMINE - " + vainqueur;
                    if (jeu.getMoteur().getNombreIAActives() <= 1) {
                        scoreFinal += " : "
                            + to_string(jeu.getScoreMatch().victoiresJ1) + " - "
                            + to_string(jeu.getScoreMatch().victoiresJ2);
                    }
                    dessinerTexte(scoreFinal.c_str(), 500, 225, {255, 215, 0, 255});

                    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
                    SDL_SetRenderDrawColor(renderer, 12, 12, 28, 225);
                    SDL_Rect panneauStats = {350, 490, 1000, 285};
                    SDL_RenderFillRect(renderer, &panneauStats);
                    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

                    if (jeu.getMoteur().getNombreIAActives() > 1) {
                        dessinerTexte("SCORE DES COMBATTANTS", 650, 505,
                                      {255, 215, 0, 255});
                        const int nombreParticipants = jeu.getMoteur().getNombreParticipants();
                        const int intervalle = 230 / nombreParticipants;
                        for (int id = 1; id <= nombreParticipants; ++id) {
                            const string nom = id == 1 ? "J1"
                                : "IA " + to_string(id - 1);
                            const StatistiquesParticipant& stats =
                                jeu.getStatistiquesParticipantMatch(id);
                            const string ligne = nom
                                + (jeu.getMoteur().estParticipantVivant(id)
                                    ? " VIVANT" : " ELIMINE")
                                + " M:" + to_string(jeu.getScoreMatch()
                                                        .getVictoiresParticipant(id))
                                + " C:" + to_string(stats.caissesDetruites)
                                + " B:" + to_string(stats.bombesPosees)
                                + " R:" + to_string(stats.bonusMalusRamasses)
                                + " S:" + to_string(static_cast<int>(
                                    std::lround(stats.tempsSurvie))) + "s";
                            dessinerTexte(ligne.c_str(), 430,
                                          540 + (id - 1) * intervalle,
                                          {255, 255, 255, 255});
                        }
                    } else {
                        const StatistiquesParticipant& statsJ1 =
                            jeu.getStatistiquesJ1Match();
                        const StatistiquesParticipant& statsAdversaire =
                            jeu.getStatistiquesAdversaireMatch();
                        string adversaireStats =
                            (jeu.getMoteur().getModeActuel() == 1
                             || jeu.getMoteur().getModeActuel() == 3) ? "IA" : "JOUEUR 2";
                        dessinerTexte("STATISTIQUES DU MATCH", 650, 505,
                                      {255, 215, 0, 255});
                        auto dessinerStatistiques = [&](const string& nom,
                                                        const StatistiquesParticipant& stats,
                                                        int y) {
                            string ligne1 = nom + "  Caisses &: "
                                + to_string(stats.caissesDetruites)
                                + "  Bombes: " + to_string(stats.bombesPosees);
                            string ligne2 = "Bonus/malus: "
                                + to_string(stats.bonusMalusRamasses)
                                + "  Survie: "
                                + to_string(static_cast<int>(std::lround(stats.tempsSurvie)))
                                + " s";
                            dessinerTexte(ligne1.c_str(), 450, y,
                                          {255, 255, 255, 255});
                            dessinerTexte(ligne2.c_str(), 500, y + 35,
                                          {220, 220, 230, 255});
                        };
                        dessinerStatistiques("JOUEUR 1", statsJ1, 545);
                        dessinerStatistiques(adversaireStats, statsAdversaire, 645);
                    }
                }
            }
        }
    }

    afficher();
}


void JeuGraphique::chargerTheme(string nom) {
    const string keys[] = {"fond", "mur_fixe", "mur_destructible_1", "mur_destructible_2", "ennemi"};
    for(const string& k : keys) if(textures.count(k)) SDL_DestroyTexture(textures[k]);

    struct T { string f, x, d1, d2, e; };
    map<string, T> dico = {
        {"campagne", {"data/Fond/Fondcampagne.png", "data/ObsFixe/ObsFixecampagne.png", "data/ObsDest/ObsDestcampagne.png", "data/ObsDest/ObsDestcampagne.png", "data/IA/IAcampagne.png"}},
        {"desert",   {"data/Fond/Fonddesert.png",   "data/ObsFixe/ObsFixedesert.png",   "data/ObsDest/ObsDestdesert.png",   "data/ObsDest/ObsDestdesert.png",   "data/IA/IAdesert.png"}},
        {"neige",    {"data/Fond/Fondneige.png",    "data/ObsFixe/ObsFixeneige.png",    "data/ObsDest/ObsDestneige.png",    "data/ObsDest/ObsDestneige.png",    "data/IA/IAglace.png"}},
        {"medieval", {"data/Fond/Fondmedieval.png", "data/ObsFixe/ObsFixemedieval.png", "data/ObsDest/ObsDestmedieval1.png","data/ObsDest/ObsDestmedieval2.png","data/IA/IAmedieval.png"}},
        {"robot",    {"data/Fond/Fondrobot.png",    "data/ObsFixe/ObsFixerobot.png",    "data/ObsDest/ObsDestrobot1.png",   "data/ObsDest/ObsDestrobot2.png",   "data/IA/IArobot.png"}},
        {"fantome",  {"data/Fond/Fondfantome.png",  "data/ObsFixe/ObsFixefantome.png",  "data/ObsDest/ObsDestfantome1.png", "data/ObsDest/ObsDestfantome2.png", "data/IA/IAfantome.png"}}
    };

    if (dico.count(nom)) {
        T c = dico[nom];
        textures["fond"] = chargerImage(c.f.c_str());
        textures["mur_fixe"] = chargerImage(c.x.c_str());
        textures["mur_destructible_1"] = chargerImage(c.d1.c_str());
        textures["mur_destructible_2"] = chargerImage(c.d2.c_str());
        textures["ennemi"] = chargerImage(c.e.c_str());

        if (audioInitialise) {
            if (musiqueJeu) Mix_FreeMusic(musiqueJeu);
            musiqueJeu = Mix_LoadMUS(("data/audio/" + nom + ".mp3").c_str());
        }
    }
}

void JeuGraphique::jouerSonClic() {
    if (audioInitialise && sonClic) Mix_PlayChannel(-1, sonClic, 0);
}

void JeuGraphique::appliquerConfiguration(const Configuration& configuration) {
    if (!audioInitialise) return;
    int volumeMusique = configuration.musiqueActive
        ? configuration.volumeMusique * MIX_MAX_VOLUME / 100 : 0;
    int volumeEffets = configuration.effetsActifs
        ? configuration.volumeEffets * MIX_MAX_VOLUME / 100 : 0;
    Mix_VolumeMusic(volumeMusique);
    Mix_Volume(-1, volumeEffets);
}

void JeuGraphique::jouerSonAchat() {
    if (audioInitialise && sonAchat) Mix_PlayChannel(-1, sonAchat, 0);
}

void JeuGraphique::jouerSonExplosion() {
    if (!audioInitialise) return;
    if (sonExplosion) Mix_PlayChannel(-1, sonExplosion, 0);
    else {
        // Traitement d'erreur d'allocation audio
        cout << "ERREUR : Impossible de jouer, le son est NULL (pas chargé) !" << endl;
    }
}