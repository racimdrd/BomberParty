#include "Records.h"
#include <algorithm>
#include <fstream>
#include <iostream>

void Records::reinitialiser() {
    facile = {};
    normal = {};
    difficile = {};
    meilleureSerie = 0;
    serieActuelle = 0;
    totalCaissesDetruites = 0;
    totalBombesPosees = 0;
}

bool Records::charger(const std::string& chemin) {
    std::ifstream fichier(chemin);
    if (!fichier.is_open()) {
        reinitialiser();
        return false;
    }

    Records recordsCharges;
    std::string nom;
    int version = 0;
    auto lireBilan = [&](const char* nomAttendu, BilanDifficulte& bilan) {
        return static_cast<bool>(
                   fichier >> nom >> bilan.victoires >> bilan.defaites)
            && nom == nomAttendu
            && bilan.victoires >= 0
            && bilan.defaites >= 0;
    };

    bool valide = static_cast<bool>(fichier >> nom >> version)
        && nom == "version" && version == 1
        && lireBilan("facile", recordsCharges.facile)
        && lireBilan("normal", recordsCharges.normal)
        && lireBilan("difficile", recordsCharges.difficile);

    auto lireChamp = [&](const char* nomAttendu, int& valeur) {
        return static_cast<bool>(fichier >> nom >> valeur)
            && nom == nomAttendu && valeur >= 0;
    };
    valide = valide
        && lireChamp("meilleureSerie", recordsCharges.meilleureSerie)
        && lireChamp("serieActuelle", recordsCharges.serieActuelle)
        && lireChamp("totalCaissesDetruites",
                     recordsCharges.totalCaissesDetruites)
        && lireChamp("totalBombesPosees", recordsCharges.totalBombesPosees)
        && recordsCharges.serieActuelle <= recordsCharges.meilleureSerie;
    if (valide && (fichier >> nom)) valide = false;

    if (!valide) {
        reinitialiser();
        std::cerr << "Fichier de records invalide : utilisation des valeurs par defaut."
                  << std::endl;
        return false;
    }

    facile = recordsCharges.facile;
    normal = recordsCharges.normal;
    difficile = recordsCharges.difficile;
    meilleureSerie = recordsCharges.meilleureSerie;
    serieActuelle = recordsCharges.serieActuelle;
    totalCaissesDetruites = recordsCharges.totalCaissesDetruites;
    totalBombesPosees = recordsCharges.totalBombesPosees;
    return true;
}

bool Records::sauvegarder(const std::string& chemin) const {
    if (facile.victoires < 0 || facile.defaites < 0
        || normal.victoires < 0 || normal.defaites < 0
        || difficile.victoires < 0 || difficile.defaites < 0
        || meilleureSerie < 0 || serieActuelle < 0
        || serieActuelle > meilleureSerie
        || totalCaissesDetruites < 0 || totalBombesPosees < 0) {
        return false;
    }

    std::ofstream fichier(chemin);
    if (!fichier.is_open()) return false;

    fichier << "version 1\n"
            << "facile " << facile.victoires << ' ' << facile.defaites << '\n'
            << "normal " << normal.victoires << ' ' << normal.defaites << '\n'
            << "difficile " << difficile.victoires << ' '
            << difficile.defaites << '\n'
            << "meilleureSerie " << meilleureSerie << '\n'
            << "serieActuelle " << serieActuelle << '\n'
            << "totalCaissesDetruites " << totalCaissesDetruites << '\n'
            << "totalBombesPosees " << totalBombesPosees << '\n';
    fichier.flush();
    return static_cast<bool>(fichier);
}

bool Records::enregistrerFinMatch(int mode, DifficulteIA difficulte,
                                  int gagnant, int caissesDetruites,
                                  int bombesPosees) {
    if (gagnant != 1 && gagnant != 2) return false;

    totalCaissesDetruites += std::max(0, caissesDetruites);
    totalBombesPosees += std::max(0, bombesPosees);

    if (mode == 1 || mode == 3 || mode == 5) {
        BilanDifficulte* bilan = nullptr;
        switch (difficulte) {
            case DifficulteIA::FACILE: bilan = &facile; break;
            case DifficulteIA::NORMAL: bilan = &normal; break;
            case DifficulteIA::DIFFICILE: bilan = &difficile; break;
        }
        if (bilan) {
            if (gagnant == 1) ++bilan->victoires;
            else ++bilan->defaites;
        }
    }

    if (gagnant == 1) {
        ++serieActuelle;
        meilleureSerie = std::max(meilleureSerie, serieActuelle);
    } else {
        serieActuelle = 0;
    }
    return true;
}

const BilanDifficulte& Records::getBilan(DifficulteIA difficulte) const {
    switch (difficulte) {
        case DifficulteIA::FACILE: return facile;
        case DifficulteIA::DIFFICILE: return difficile;
        case DifficulteIA::NORMAL:
        default: return normal;
    }
}
