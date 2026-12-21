#include "Menu.h"
#include "Configuration.h"
#include "ProfilJoueur.h"
#include <algorithm>

// ==========================================
// CONSTRUCTEUR ET UPDATE
// ==========================================
Menu::Menu() {
    etatMenu = 5; 
    ongletBoutique = 0; 
    pageBombes = 0; 
    themeActuel = "campagne";
    titreActuel = "- BOMBERPARTY : DEMARRAGE -";
    chargerBoutonsDemarrage();
}

int Menu::update(const Evenement& ev) {
    int actionCliquee = 0;
    for (Bouton& btn : boutons) {
        if (ev.sourisX >= btn.x && ev.sourisX <= btn.x + btn.w &&
            ev.sourisY >= btn.y && ev.sourisY <= btn.y + btn.h) {
            btn.estSurvole = true;
            if (ev.clicSouris) actionCliquee = btn.id; 
        } else {
            btn.estSurvole = false;
        }
    }
    
    if (etatMenu == 0) {
        if (actionCliquee == 1) { etatMenu = 1; chargerBoutonsClassique(); return 0; }
        if (actionCliquee == 2) { etatMenu = 2; chargerBoutonsAvance(); return 0; }
    }
    
    return actionCliquee;
}

// ==========================================
// Interfaces de navigation statiques
// ==========================================
void Menu::chargerBoutonsPrincipal() {
    etatMenu = 0;
    titreActuel = "--- BOMBERPARTY ---";
    boutons.clear();
    boutons.push_back({650, 250, 400, 50, "MODE CLASSIQUE", 1, false});
    boutons.push_back({650, 350, 400, 50, "MODE AVANCE", 2, false});
    boutons.push_back({650, 450, 400, 50, "BOUTIQUE", 3, false});
    boutons.push_back({650, 550, 400, 50, "MON CASIER", 4, false});
    boutons.push_back({650, 650, 400, 50, "QUITTER LE JEU", -1, false});
    boutons.push_back({1460, 735, 200, 45, "RECORDS", 6, false});
    boutons.push_back({1620, 30, 50, 50, "", 5, false});
    boutons.push_back({30, 30, 50, 50, "", 98, false}); 
}

void Menu::chargerBoutonsParametres(const Configuration& configuration,
                                    int actionToucheEnAttente,
                                    const std::string& message) {
    etatMenu = 10;
    titreActuel = "- PARAMETRES -";
    messageParametres = message;
    boutons.clear();

    boutons.push_back({250, 220, 200, 45,
        std::string("MUSIQUE ") + (configuration.musiqueActive ? "ON" : "OFF"), 500, false});
    boutons.push_back({SLIDER_MUSIQUE_X - 15, SLIDER_Y - 15,
        SLIDER_LARGEUR + 30, 45, "", 501, false});
    boutons.push_back({900, 220, 200, 45,
        std::string("EFFETS ") + (configuration.effetsActifs ? "ON" : "OFF"), 503, false});
    boutons.push_back({SLIDER_EFFETS_X - 15, SLIDER_Y - 15,
        SLIDER_LARGEUR + 30, 45, "", 504, false});

    const std::string libelles[] = {
        "J1 HAUT", "J1 BAS", "J1 GAUCHE", "J1 DROITE", "J1 BOMBE",
        "J2 HAUT", "J2 BAS", "J2 GAUCHE", "J2 DROITE", "J2 BOMBE", "PAUSE (+ ECHAP)"
    };
    for (int i = 0; i < static_cast<int>(Configuration::NOMBRE_TOUCHES); i++) {
        int x = i < 5 ? 250 : 900;
        int y = i < 5 ? 300 + i * 55 : 300 + (i - 5) * 55;
        std::string texte = libelles[i];
        if (actionToucheEnAttente == i) texte += " : EN ATTENTE";
        boutons.push_back({x, y, 600, 45, texte, 520 + i, false});
    }

    boutons.push_back({600, 700, 230, 45, "REINITIALISER", 531, false});
    boutons.push_back({900, 700, 230, 45, "RETOUR", 532, false});
}

int Menu::sliderVolumeSousSouris(int x, int y) const {
    if (y < SLIDER_Y - 15 || y > SLIDER_Y + 30) return -1;
    if (x >= SLIDER_MUSIQUE_X - 15
        && x <= SLIDER_MUSIQUE_X + SLIDER_LARGEUR + 15) {
        return SLIDER_MUSIQUE;
    }
    if (x >= SLIDER_EFFETS_X - 15
        && x <= SLIDER_EFFETS_X + SLIDER_LARGEUR + 15) {
        return SLIDER_EFFETS;
    }
    return -1;
}

int Menu::volumeDepuisSouris(int slider, int x) const {
    int debut = slider == SLIDER_MUSIQUE ? SLIDER_MUSIQUE_X : SLIDER_EFFETS_X;
    x = std::clamp(x, debut, debut + SLIDER_LARGEUR);
    return (x - debut) * 100 / SLIDER_LARGEUR;
}

void Menu::chargerBoutonsClassique() {
    etatMenu = 1;
    titreActuel = "- CLASSIQUE -";
    boutons.clear();
    boutons.push_back({600, 350, 500, 50, "CONTRE L'IA", 10, false});
    boutons.push_back({600, 450, 500, 50, "LOCAL (J1 VS J2)", 11, false});
    boutons.push_back({30, 30, 50, 50, "", 99, false});
}

void Menu::chargerBoutonsAvance() {
    etatMenu = 2;
    titreActuel = "- AVANCE -";
    boutons.clear();
    boutons.push_back({650, 350, 400, 50, "CONTRE L'IA", 12, false});
    boutons.push_back({650, 450, 400, 50, "LOCAL (J1 VS J2)", 13, false});
    boutons.push_back({30, 30, 50, 50, "", 99, false});
}

void Menu::chargerBoutonsChoixNombreIA(int nombreIAActif) {
    etatMenu = 15;
    titreActuel = "- NOMBRE D'IA -";
    boutons.clear();
    const std::string choix[] = {
        "1 IA (DUEL)", "2 IA (3 COMBATTANTS)", "3 IA (4 COMBATTANTS)"
    };
    for (int i = 0; i < 3; ++i) {
        std::string texte = choix[i];
        if (nombreIAActif == i + 1) texte = "[ " + texte + " ]";
        boutons.push_back({600, 300 + i * 100, 500, 55, texte, 90 + i, false});
    }
    boutons.push_back({30, 30, 50, 50, "", 99, false});
}

void Menu::chargerBoutonsDemarrage() {
    titreActuel = "- BOMBERPARTY : DEMARRAGE -";
    boutons.clear();
    boutons.push_back({650, 350, 400, 50, "NOUVELLE PARTIE", 50, false});
    boutons.push_back({650, 450, 400, 50, "CHARGER PARTIE", 51, false});
    boutons.push_back({650, 550, 400, 50, "QUITTER LE JEU", -1, false}); 
}

void Menu::chargerBoutonsChoixDifficulteIA() {
    titreActuel = "- DIFFICULTE DE L'IA -";
    boutons.clear();
    boutons.push_back({650, 300, 400, 50, "FACILE", 40, false});
    boutons.push_back({650, 400, 400, 50, "NORMAL", 41, false});
    boutons.push_back({650, 500, 400, 50, "DIFFICILE", 42, false});
    boutons.push_back({30, 30, 50, 50, "", 99, false});
}

void Menu::chargerBoutonsChoixTheme(const std::string& difficulteIA) {
    titreActuel = difficulteIA.empty()
        ? "- CHOIX DU TERRAIN -"
        : "- CHOIX DU TERRAIN - IA : " + difficulteIA;
    boutons.clear();
    const std::string themes[] = {"CAMPAGNE", "DESERT", "NEIGE", "MEDIEVAL", "ROBOT", "FANTOME"};
    for (int i = 0; i < 6; i++) {
        int x = (i % 2 == 0) ? 450 : 900; 
        int y = 250 + (i / 2) * 100;      
        boutons.push_back({x, y, 350, 50, themes[i], 50 + i, false});
    }
    boutons.push_back({30, 30, 50, 50, "", 99, false});
}

void Menu::chargerBoutonsChoixCarteFormat(int niveau, int manchesPourGagner) {
    etatMenu = 11;
    titreActuel = "- CHOIX DE LA CARTE ET DU FORMAT -";
    boutons.clear();

    const int positionsX[] = {370, 720, 1070};
    for (int i = 0; i < 3; i++) {
        int numeroNiveau = i + 1;
        std::string texteCarte = "NIVEAU " + std::to_string(numeroNiveau);
        if (niveau == numeroNiveau) texteCarte = "[ " + texteCarte + " ]";
        boutons.push_back({positionsX[i], 280, 260, 60, texteCarte, 60 + i, false});
    }

    const std::string formats[] = {"1 MANCHE", "BO3", "BO5"};
    for (int i = 0; i < 3; i++) {
        std::string texteFormat = formats[i];
        if (manchesPourGagner == i + 1) texteFormat = "[ " + texteFormat + " ]";
        boutons.push_back({positionsX[i], 465, 260, 60, texteFormat, 63 + i, false});
    }

    boutons.push_back({625, 625, 450, 60, "COMMENCER LE MATCH", 66, false});
    boutons.push_back({30, 30, 50, 50, "", 99, false});
}

void Menu::chargerBoutonsFin() {
    etatMenu = 12;
    titreActuel = "- TERMINE -";
    boutons.clear();
    boutons.push_back({650, 300, 400, 50, "REVANCHE", 20, false});
    boutons.push_back({650, 400, 400, 50, "RETOUR MENU PRINCIPAL", 21, false});
}

void Menu::chargerBoutonsRecords() {
    etatMenu = 14;
    titreActuel = "- RECORDS LOCAUX -";
    boutons.clear();
    boutons.push_back({30, 30, 50, 50, "", 99, false});
}

void Menu::chargerBoutonsPause() {
    etatMenu = 13;
    titreActuel = "- PAUSE -";
    boutons.clear();
    boutons.push_back({650, 350, 400, 50, "REPRENDRE", 30, false});
    boutons.push_back({650, 450, 400, 50, "QUITTER LE JEU", 31, false}); 
}

// ==========================================
// Interfaces de navigation dynamiques (Dépendantes de l'état joueur)
// ==========================================

void Menu::chargerBoutonsNouvellePartie(const ProfilJoueur& profil) {
    titreActuel = "- NOUVELLE PARTIE : ECRASER QUEL EMPLACEMENT ? -";
    boutons.clear();
    for (int i = 1; i <= 3; i++) {
        std::string txt = "Emplacement " + std::to_string(i);
        txt += profil.sauvegardeExiste(i) ? " (Donnees existantes !)" : " (Vide)";
        boutons.push_back({450, 200 + i * 100, 500, 50, txt, 60 + i, false});
    }
    boutons.push_back({30, 30, 350, 50, "RETOUR DEMARRAGE", 98, false});
}

void Menu::chargerBoutonsChargerPartie(const ProfilJoueur& profil) {
    titreActuel = "- CHARGER QUELLE SAUVEGARDE ? -";
    boutons.clear();
    for (int i = 1; i <= 3; i++) {
        std::string txt = "Emplacement " + std::to_string(i);
        txt += profil.sauvegardeExiste(i) ? " (Pret a charger)" : " (Vide)";
        boutons.push_back({450, 200 + i * 100, 500, 50, txt, 70 + i, false});
    }
    boutons.push_back({30, 30, 350, 50, "RETOUR DEMARRAGE", 98, false});
}

void Menu::chargerBoutonsBoutique(const ProfilJoueur& profil) {
    titreActuel = "- BOUTIQUE -";
    boutons.clear();
    boutons.push_back({550, 180, 200, 50, ongletBoutique == 0 ? "[ PERSONNAGES ]" : "PERSONNAGES", 70, false});
    boutons.push_back({850, 180, 200, 50, ongletBoutique == 1 ? "[ BOMBES ]" : "BOMBES", 71, false});

    for(int i = 0; i < 6; i++) {
        int offset = (ongletBoutique == 1) ? (pageBombes * 6) : 0;
        int idItem = i + offset;

        // Interface Joueur 1
        int idBtnJ1 = (ongletBoutique == 0) ? (100 + idItem) : (110 + idItem);
        bool poss1 = (ongletBoutique == 0) ? profil.possedeSkin(1, idItem) : profil.possedeBombe(1, idItem);
        bool equi1 = (ongletBoutique == 0) ? (profil.getSkinEquipe(1) == idItem) : (profil.getBombeEquipe(1) == idItem);
        std::string txtJ1 = "J1 " + std::string(ongletBoutique == 0 ? "Skin " : "Bombe ") + std::to_string(idItem);
        if (equi1) txtJ1 += " [EQUIPE]";
        else if (poss1) txtJ1 += " [A EQUIPER]";
        else txtJ1 += " (" + std::to_string(ongletBoutique == 0 ? 100 : 150) + " C)";
        boutons.push_back({350, 280 + i*60, 350, 50, txtJ1, idBtnJ1, false}); 

        // Interface Joueur 2
        int idBtnJ2 = (ongletBoutique == 0) ? (200 + idItem) : (210 + idItem);
        bool poss2 = (ongletBoutique == 0) ? profil.possedeSkin(2, idItem) : profil.possedeBombe(2, idItem);
        bool equi2 = (ongletBoutique == 0) ? (profil.getSkinEquipe(2) == idItem) : (profil.getBombeEquipe(2) == idItem);
        std::string txtJ2 = "J2 " + std::string(ongletBoutique == 0 ? "Skin " : "Bombe ") + std::to_string(idItem);
        if (equi2) txtJ2 += " [EQUIPE]";
        else if (poss2) txtJ2 += " [A EQUIPER]";
        else txtJ2 += " (" + std::to_string(ongletBoutique == 0 ? 100 : 150) + " C)";
        boutons.push_back({1000, 280 + i*60, 350, 50, txtJ2, idBtnJ2, false}); 
    }

    if (ongletBoutique == 1) { 
        boutons.push_back({450, 660, 150, 50, "PAGE 1", 73, false});
        boutons.push_back({1100, 660, 150, 50, "PAGE 2", 74, false});
    }
    boutons.push_back({30, 30, 420, 50, "RETOUR MENU PRINCIPAL", 99, false});
}

void Menu::chargerBoutonsCasier(const ProfilJoueur& profil) {
    titreActuel = "- MON CASIER -";
    boutons.clear();
    boutons.push_back({550, 180, 200, 50, ongletBoutique == 0 ? "[ PERSONNAGES ]" : "PERSONNAGES", 80, false});
    boutons.push_back({850, 180, 200, 50, ongletBoutique == 1 ? "[ BOMBES ]" : "BOMBES", 81, false});

    std::vector<int> possedesJ1, possedesJ2;
    int maxItems = (ongletBoutique == 0) ? 6 : 12;

    for (int id = 0; id < maxItems; id++) {
        if (ongletBoutique == 0) {
            if (profil.possedeSkin(1, id)) possedesJ1.push_back(id);
            if (profil.possedeSkin(2, id)) possedesJ2.push_back(id);
        } else {
            if (profil.possedeBombe(1, id)) possedesJ1.push_back(id);
            if (profil.possedeBombe(2, id)) possedesJ2.push_back(id);
        }
    }

    // Sécurité de pagination pour les éléments limités à une page
    if (ongletBoutique == 0) {
        pageBombes = 0; // Verrouillage de l'index de page
    }
    
    // Fallback de pagination : Réinitialisation si le volume d'objets est insuffisant pour la page courante
    if (pageBombes == 1 && possedesJ1.size() <= 6 && possedesJ2.size() <= 6) {
        pageBombes = 0;
    }

    int debutIndex = pageBombes * 6;
    int nbAffichesJ1 = 0, nbAffichesJ2 = 0;

    for (int i = debutIndex; i < debutIndex + 6; i++) {
        if (i < (int)possedesJ1.size()) {
            int idItem = possedesJ1[i];
            int idBtnJ1 = (ongletBoutique == 0) ? (300 + idItem) : (310 + idItem);
            bool equi = (ongletBoutique == 0) ? (profil.getSkinEquipe(1) == idItem) : (profil.getBombeEquipe(1) == idItem);
            std::string txt = "J1 " + std::string(ongletBoutique == 0 ? "Skin " : "Bombe ") + std::to_string(idItem) + (equi ? " [EQUIPE]" : " [A EQUIPER]");
            boutons.push_back({350, 280 + nbAffichesJ1 * 60, 350, 50, txt, idBtnJ1, false});
            nbAffichesJ1++;
        }
        if (i < (int)possedesJ2.size()) {
            int idItem = possedesJ2[i]; 
            int idBtnJ2 = (ongletBoutique == 0) ? (400 + idItem) : (410 + idItem);
            bool equi = (ongletBoutique == 0) ? (profil.getSkinEquipe(2) == idItem) : (profil.getBombeEquipe(2) == idItem);
            std::string txt = "J2 " + std::string(ongletBoutique == 0 ? "Skin " : "Bombe ") + std::to_string(idItem) + (equi ? " [EQUIPE]" : " [A EQUIPER]");
            boutons.push_back({1000, 280 + nbAffichesJ2 * 60, 350, 50, txt, idBtnJ2, false});
            nbAffichesJ2++;
        }
    }

    // Affichage conditionnel des contrôles de pagination
    if (possedesJ1.size() > 6 || possedesJ2.size() > 6) { 
        boutons.push_back({450, 660, 150, 50, "PAGE 1", 83, false});
        boutons.push_back({1100, 660, 150, 50, "PAGE 2", 84, false});
    }
    boutons.push_back({30, 30, 420, 50, "RETOUR MENU PRINCIPAL", 99, false});
}