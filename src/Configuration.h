/**
 * @file Configuration.h
 * @brief Déclaration de la configuration persistante de l'application.
 */

#ifndef CONFIGURATION_H
#define CONFIGURATION_H

#include <SDL2/SDL.h>
#include <array>
#include <cstddef>
#include <string>

enum class ActionTouche : std::size_t {
    J1_HAUT,
    J1_BAS,
    J1_GAUCHE,
    J1_DROITE,
    J1_BOMBE,
    J2_HAUT,
    J2_BAS,
    J2_GAUCHE,
    J2_DROITE,
    J2_BOMBE,
    PAUSE,
    NOMBRE
};

class Configuration {
public:
    static constexpr const char* CHEMIN_PAR_DEFAUT = "data/sauvegardes/config.txt";
    static constexpr std::size_t NOMBRE_TOUCHES =
        static_cast<std::size_t>(ActionTouche::NOMBRE);

    bool musiqueActive;
    bool effetsActifs;
    int volumeMusique;
    int volumeEffets;

private:
    std::array<SDL_Scancode, NOMBRE_TOUCHES> touches;

public:
    Configuration();

    SDL_Scancode getTouche(ActionTouche action) const;
    bool definirTouche(ActionTouche action, SDL_Scancode touche);
    bool sauvegarder(const std::string& chemin = CHEMIN_PAR_DEFAUT) const;
    bool charger(const std::string& chemin = CHEMIN_PAR_DEFAUT);
};

#endif
