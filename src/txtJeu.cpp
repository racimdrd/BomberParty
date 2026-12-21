#include <iostream>
#include <algorithm>
#include <cmath>
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif // WIN32

#include "winTxt.h"
#include "Jeu.h"
#include "MoteurJeu.h"
#include "Evenement.h"
#include "Entite.h" 

#include "Obstacle.h"
#include "Bonus.h"
#include "IA.h"
#include "Bombe.h"
#include "JoueurHumain.h"

void txtAff(WinTXT& win, const Jeu& jeu) {
    const MoteurJeu& moteur = jeu.getMoteur();
    win.clear();

    // On récupère l'unique liste de toutes les entités
    const TableauDynamique& toutes = moteur.getToutesLesEntites();

    for (int i = 0; i < toutes.getTaille(); i++) {
        Entite* e = toutes.getElement(i);
        
        if (e != nullptr && !e->estDetruit()) {
            // On divise par 10 pour passer des coordonnées "pixels" aux cases du terminal
            int x = e->getX() / 10.0f;
            int y = e->getY() / 10.0f;

            // On affiche le bon caractère selon le type d'entité
            if (Obstacle* o = dynamic_cast<Obstacle*>(e)) {
                win.print(x, y, o->estDestructible() ? 'X' : '#');
            } 
            else if (dynamic_cast<Bonus*>(e)) {
                win.print(x, y, '?');
            } 
            else if (dynamic_cast<IA*>(e)) {
                IA* ia = dynamic_cast<IA*>(e);
                win.print(x, y, moteur.getNombreIAActives() > 1
                    ? static_cast<char>('0' + ia->getIdParticipant()) : 'E');
            } 
            else if (dynamic_cast<Bombe*>(e)) {
                win.print(x, y, 'O');
            } 
            else if (JoueurHumain* jh = dynamic_cast<JoueurHumain*>(e)) {
                win.print(x, y, jh->getIdJoueur() == 1 ? '1' : '2');
            }
        }
    }

    const ScoreMatch& score = jeu.getScoreMatch();
    int secondesChrono = moteur.getSecondesChronoAffiche();
    std::string chrono;
    if (moteur.estMortSubiteActive() && moteur.getChronoManche() <= 0.0f) {
        chrono = "MORT SUBITE +" + std::to_string(-secondesChrono) + "s";
    } else {
        chrono = "TEMPS " + std::to_string(std::max(0, secondesChrono)) + "s";
        if (moteur.estMortSubiteActive()) chrono += " - MORT SUBITE";
    }
    for (size_t i = 0; i < chrono.size() && i < 40; i++) {
        win.print(static_cast<int>(i), 12, chrono[i]);
    }

    if (jeu.getTempsCompteAReboursDebut() > 0.0f) {
        const std::string compte = "DEBUT MANCHE "
            + std::to_string(static_cast<int>(
                std::ceil(jeu.getTempsCompteAReboursDebut())));
        for (size_t i = 0; i < compte.size() && i < 40; ++i) {
            win.print(static_cast<int>(i), 13, compte[i]);
        }
    } else if (jeu.afficheIndicateurGo()) {
        const char* go = "GO !";
        for (int i = 0; go[i] && i < 40; ++i) win.print(i, 13, go[i]);
    }

    std::string format = jeu.getManchesPourGagner() == 2 ? "BO3"
        : jeu.getManchesPourGagner() == 3 ? "BO5" : "1 MANCHE";
    if (moteur.getNombreIAActives() > 1) {
        const int nombreParticipants = moteur.getNombreParticipants();
        if (jeu.getEtatJeu() == 3) {
            const std::string legende = "V/E statut M manches C caisses B bombes";
            for (size_t i = 0; i < legende.size() && i < 40; ++i) {
                win.print(static_cast<int>(i), 13, legende[i]);
            }
        }
        for (int id = 1; id <= nombreParticipants; ++id) {
            const std::string nom = id == 1 ? "J1" : "IA" + std::to_string(id - 1);
            const int y = 14 + id - 1;
            std::string ligne;
            if (jeu.getEtatJeu() == 3) {
                const StatistiquesParticipant& stats =
                    jeu.getStatistiquesParticipantMatch(id);
                ligne = nom + " "
                    + (moteur.estParticipantVivant(id) ? "V" : "E")
                    + " M" + std::to_string(score.getVictoiresParticipant(id))
                    + " C" + std::to_string(stats.caissesDetruites)
                    + " B" + std::to_string(stats.bombesPosees)
                    + " R" + std::to_string(stats.bonusMalusRamasses)
                    + " S" + std::to_string(static_cast<int>(stats.tempsSurvie));
            } else {
                ligne = nom + " "
                    + (moteur.estParticipantVivant(id) ? "VIVANT" : "ELIMINE")
                    + " M:" + std::to_string(score.getVictoiresParticipant(id));
            }
            for (size_t i = 0; i < ligne.size() && i < 40; ++i) {
                win.print(static_cast<int>(i), y, ligne[i]);
            }
        }
        if (jeu.getEtatJeu() == 2) {
            const int gagnant = jeu.getResultatPartie();
            const std::string resultat = gagnant == 5
                ? "Double KO: manche rejouee"
                : (gagnant == 1 ? "J1 gagne la manche"
                    : "IA" + std::to_string(gagnant - 1) + " gagne la manche");
            for (size_t i = 0; i < resultat.size() && i < 40; ++i) {
                win.print(static_cast<int>(i), 18, resultat[i]);
            }
        } else if (jeu.getEtatJeu() == 3) {
            const int gagnant = score.getVainqueur();
            const std::string resultat = gagnant == 1
                ? "J1 remporte le match"
                : "IA" + std::to_string(gagnant - 1) + " remporte le match";
            for (size_t i = 0; i < resultat.size() && i < 40; ++i) {
                win.print(static_cast<int>(i), 18, resultat[i]);
            }
            const std::string controles = "Enter=REV X=QUIT";
            for (size_t i = 0; i < controles.size() && i < 40; ++i) {
                win.print(static_cast<int>(i), 19, controles[i]);
            }
        }
    } else {
        std::string camps = moteur.getModeActuel() == 1 || moteur.getModeActuel() == 3
            ? "J1-IA" : "J1-J2";
        std::string resume = format + " " + camps + " "
            + std::to_string(score.victoiresJ1) + "-" + std::to_string(score.victoiresJ2)
            + " MANCHE " + std::to_string(score.manchesJouees
                + (jeu.getEtatJeu() == 2 || jeu.getEtatJeu() == 3 ? 0 : 1));
        for (size_t i = 0; i < resume.size() && i < 40; i++) {
            win.print(static_cast<int>(i), 14, resume[i]);
        }

    if (jeu.getEtatJeu() == 2) {
        std::string resultat;
        if (jeu.getResultatPartie() == 1 || jeu.getResultatPartie() == 3) {
            resultat = "J1 gagne la manche";
        } else if (jeu.getResultatPartie() == 4) {
            resultat = "J2 gagne la manche";
        } else if (jeu.getResultatPartie() == 2
                   && (moteur.getModeActuel() == 1 || moteur.getModeActuel() == 3)) {
            resultat = "IA gagne la manche";
        } else {
            resultat = "Double KO: manche rejouee";
        }
        for (size_t i = 0; i < resultat.size() && i < 40; i++) {
            win.print(static_cast<int>(i), 15, resultat[i]);
        }
    } else if (jeu.getEtatJeu() == 3) {
        std::string gagnant;
        if (score.victoiresJ1 >= jeu.getManchesPourGagner()) {
            gagnant = "J1 remporte le match";
        } else if (moteur.getModeActuel() == 1 || moteur.getModeActuel() == 3) {
            gagnant = "IA remporte le match";
        } else {
            gagnant = "J2 remporte le match";
        }
        for (size_t i = 0; i < gagnant.size() && i < 40; i++) {
            win.print(static_cast<int>(i), 15, gagnant[i]);
        }
        const Records& records = jeu.getRecords();
        const BilanDifficulte& facile = records.getBilan(DifficulteIA::FACILE);
        const BilanDifficulte& normal = records.getBilan(DifficulteIA::NORMAL);
        const BilanDifficulte& difficile =
            records.getBilan(DifficulteIA::DIFFICILE);
        const std::string resumeRecords = "REC F" + std::to_string(facile.victoires)
            + "/" + std::to_string(facile.defaites) + " N"
            + std::to_string(normal.victoires) + "/"
            + std::to_string(normal.defaites) + " D"
            + std::to_string(difficile.victoires) + "/"
            + std::to_string(difficile.defaites);
        for (size_t i = 0; i < resumeRecords.size() && i < 40; ++i) {
            win.print(static_cast<int>(i), 16, resumeRecords[i]);
        }
        auto ecrireStatistiques = [&](const std::string& nom,
                                      const StatistiquesParticipant& stats,
                                      int ligne) {
            std::string resumeStats = nom
                + " C&:" + std::to_string(stats.caissesDetruites)
                + " B:" + std::to_string(stats.bombesPosees)
                + " R:" + std::to_string(stats.bonusMalusRamasses)
                + " S:" + std::to_string(static_cast<int>(stats.tempsSurvie)) + "s";
            for (size_t i = 0; i < resumeStats.size() && i < 40; ++i) {
                win.print(static_cast<int>(i), ligne, resumeStats[i]);
            }
        };
        ecrireStatistiques("J1", jeu.getStatistiquesJ1Match(), 17);
        ecrireStatistiques(
            moteur.getModeActuel() == 1 || moteur.getModeActuel() == 3 ? "IA" : "J2",
            jeu.getStatistiquesAdversaireMatch(), 18);
        const std::string resumeRecordsSuite = "S"
            + std::to_string(records.getSerieActuelle()) + "/"
            + std::to_string(records.getMeilleureSerie()) + " C"
            + std::to_string(records.getTotalCaissesDetruites()) + " B"
            + std::to_string(records.getTotalBombesPosees())
            + " Enter=REV X=QUIT";
        for (size_t i = 0; i < resumeRecordsSuite.size() && i < 40; ++i) {
            win.print(static_cast<int>(i), 19, resumeRecordsSuite[i]);
        }
    }
    }

    win.draw();
}

void txtBoucle(Jeu & jeu) {
    // Création de la fenêtre texte (on fixe à 40x20 par défaut)
    WinTXT win(40, 20); 

    bool ok = true;
    int c;

    do {
        txtAff(win, jeu);

        #ifdef _WIN32
        Sleep(100);
        #else
        usleep(100000); // 100 ms
        #endif // WIN32

        Evenement ev;
        ev.reinitialiser();
        ev.deltaTime = 0.1f;

        c = win.getCh();
        
        switch (c) {
            case 'x': // Touche 'x' pour quitter la partie proprement
                ok = false;
                ev.quitter = true;
                break;
            case 'z': // Haut
                ev.j1_Haut = true; 
                break;
            case 's': // Bas
                ev.j1_Bas = true; 
                break;
            case 'q': // Gauche 
                ev.j1_Gauche = true; 
                break;
            case 'd': // Droite
                ev.j1_Droite = true; 
                break;
            case ' ': // Poser bombe (Espace)
                ev.j1_Bombe = true; 
                break;
            case '\n': // Touche Entrée
                ev.actionValider = true;
                break;
        }

        // On envoie l'événement au jeu, qui va mettre à jour le moteur
        jeu.update(ev);

    } while (ok);
}