#ifndef RECORDS_H
#define RECORDS_H

#include "IA.h"
#include <string>

struct BilanDifficulte {
    int victoires = 0;
    int defaites = 0;
};

class Records {
public:
    static constexpr const char* CHEMIN_PAR_DEFAUT =
        "data/sauvegardes/records.txt";

private:
    BilanDifficulte facile;
    BilanDifficulte normal;
    BilanDifficulte difficile;
    int meilleureSerie = 0;
    int serieActuelle = 0;
    int totalCaissesDetruites = 0;
    int totalBombesPosees = 0;

    void reinitialiser();

public:
    bool charger(const std::string& chemin = CHEMIN_PAR_DEFAUT);
    bool sauvegarder(const std::string& chemin = CHEMIN_PAR_DEFAUT) const;
    bool enregistrerFinMatch(int mode, DifficulteIA difficulte, int gagnant,
                             int caissesDetruites, int bombesPosees);

    const BilanDifficulte& getBilan(DifficulteIA difficulte) const;
    int getMeilleureSerie() const { return meilleureSerie; }
    int getSerieActuelle() const { return serieActuelle; }
    int getTotalCaissesDetruites() const { return totalCaissesDetruites; }
    int getTotalBombesPosees() const { return totalBombesPosees; }
};

#endif
