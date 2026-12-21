#include "Configuration.h"
#include <fstream>
#include <iostream>
#include <string>

namespace {
constexpr const char* NOMS_TOUCHES[] = {
    "J1_HAUT", "J1_BAS", "J1_GAUCHE", "J1_DROITE", "J1_BOMBE",
    "J2_HAUT", "J2_BAS", "J2_GAUCHE", "J2_DROITE", "J2_BOMBE", "PAUSE"
};
}

Configuration::Configuration()
    : musiqueActive(true),
      effetsActifs(true),
      volumeMusique(80),
      volumeEffets(80),
      touches{SDL_SCANCODE_W, SDL_SCANCODE_S, SDL_SCANCODE_A,
              SDL_SCANCODE_D, SDL_SCANCODE_SPACE,
              SDL_SCANCODE_UP, SDL_SCANCODE_DOWN, SDL_SCANCODE_LEFT,
              SDL_SCANCODE_RIGHT, SDL_SCANCODE_RETURN, SDL_SCANCODE_P} {}

SDL_Scancode Configuration::getTouche(ActionTouche action) const {
    const std::size_t index = static_cast<std::size_t>(action);
    return index < touches.size() ? touches[index] : SDL_SCANCODE_UNKNOWN;
}

bool Configuration::definirTouche(ActionTouche action, SDL_Scancode touche) {
    const std::size_t index = static_cast<std::size_t>(action);
    if (index >= touches.size() || touche <= SDL_SCANCODE_UNKNOWN
        || touche >= SDL_NUM_SCANCODES
        || touche == SDL_SCANCODE_ESCAPE
        || (touche == SDL_SCANCODE_KP_ENTER && action != ActionTouche::J2_BOMBE)
        || touche == SDL_SCANCODE_X) {
        return false;
    }

    for (std::size_t i = 0; i < touches.size(); i++) {
        if (i != index && touches[i] == touche) return false;
    }
    touches[index] = touche;
    return true;
}

bool Configuration::sauvegarder(const std::string& chemin) const {
    if (volumeMusique < 0 || volumeMusique > 100
        || volumeEffets < 0 || volumeEffets > 100) {
        return false;
    }
    for (std::size_t i = 0; i < touches.size(); i++) {
        if (touches[i] <= SDL_SCANCODE_UNKNOWN || touches[i] >= SDL_NUM_SCANCODES) {
            return false;
        }
        if (touches[i] == SDL_SCANCODE_ESCAPE
            || (touches[i] == SDL_SCANCODE_KP_ENTER
                && static_cast<ActionTouche>(i) != ActionTouche::J2_BOMBE)
            || touches[i] == SDL_SCANCODE_X) {
            return false;
        }
        for (std::size_t j = i + 1; j < touches.size(); j++) {
            if (touches[i] == touches[j]) return false;
        }
    }

    std::ofstream fichier(chemin);
    if (!fichier.is_open()) return false;

    fichier << "version 1\n"
            << "musiqueActive " << (musiqueActive ? 1 : 0) << '\n'
            << "effetsActifs " << (effetsActifs ? 1 : 0) << '\n'
            << "volumeMusique " << volumeMusique << '\n'
            << "volumeEffets " << volumeEffets << '\n';
    for (std::size_t i = 0; i < touches.size(); i++) {
        fichier << NOMS_TOUCHES[i] << ' ' << static_cast<int>(touches[i]) << '\n';
    }
    fichier.flush();
    return static_cast<bool>(fichier);
}

bool Configuration::charger(const std::string& chemin) {
    std::ifstream fichier(chemin);
    if (!fichier.is_open()) {
        *this = Configuration();
        return false;
    }

    auto utiliserValeursParDefaut = [this]() {
        *this = Configuration();
        std::cerr << "Configuration invalide : utilisation des valeurs par defaut."
                  << std::endl;
        return false;
    };
    Configuration chargee;
    std::string nom;
    int valeur = 0;
    auto lireChamp = [&](const char* nomAttendu, int& destination) {
        return static_cast<bool>(fichier >> nom >> destination) && nom == nomAttendu;
    };

    int version = 0;
    int musique = 0;
    int effets = 0;
    if (!lireChamp("version", version) || version != 1
        || !lireChamp("musiqueActive", musique) || (musique != 0 && musique != 1)
        || !lireChamp("effetsActifs", effets) || (effets != 0 && effets != 1)
        || !lireChamp("volumeMusique", chargee.volumeMusique)
        || chargee.volumeMusique < 0 || chargee.volumeMusique > 100
        || !lireChamp("volumeEffets", chargee.volumeEffets)
        || chargee.volumeEffets < 0 || chargee.volumeEffets > 100) {
        return utiliserValeursParDefaut();
    }

    chargee.musiqueActive = musique == 1;
    chargee.effetsActifs = effets == 1;
    for (std::size_t i = 0; i < chargee.touches.size(); i++) {
        if (!lireChamp(NOMS_TOUCHES[i], valeur)
            || valeur <= SDL_SCANCODE_UNKNOWN || valeur >= SDL_NUM_SCANCODES
            || !chargee.definirTouche(static_cast<ActionTouche>(i),
                                      static_cast<SDL_Scancode>(valeur))) {
            return utiliserValeursParDefaut();
        }
    }
    if (fichier >> nom) {
        return utiliserValeursParDefaut();
    }

    *this = chargee;
    return true;
}
