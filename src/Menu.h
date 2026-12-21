/**
 * @file Menu.h
 * @brief Déclaration de la classe Menu et de la structure Bouton.
 */

#ifndef MENU_H
#define MENU_H

#include <vector>
#include <string>
#include "Evenement.h"

class ProfilJoueur;
class Configuration;

/**
 * @struct Bouton
 * @brief Structure représentant un élément cliquable de l'interface utilisateur.
 */
struct Bouton {
    int x;                  ///< Position X en haut à gauche.
    int y;                  ///< Position Y en haut à gauche.
    int w;                  ///< Largeur du bouton.
    int h;                  ///< Hauteur du bouton.
    std::string texte;      ///< Texte affiché sur le bouton.
    int id;                 ///< Identifiant unique de l'action déclenchée par ce bouton.
    bool estSurvole;        ///< Vrai si la souris se trouve actuellement au-dessus.
};

/**
 * @class Menu
 * @brief Contrôleur de l'interface utilisateur hors-jeu.
 * * Gère la navigation entre les différents écrans (Accueil, Boutique, 
 * Casier, Options, Fin de partie) en créant et détruisant des boutons dynamiquement.
 */
class Menu {
public:
    static constexpr int SLIDER_MUSIQUE = 0;
    static constexpr int SLIDER_EFFETS = 1;
    static constexpr int SLIDER_MUSIQUE_X = 470;
    static constexpr int SLIDER_EFFETS_X = 1150;
    static constexpr int SLIDER_Y = 235;
    static constexpr int SLIDER_LARGEUR = 300;

private:
    std::vector<Bouton> boutons;    ///< Liste des boutons actuellement affichés à l'écran.
    int etatMenu;                   ///< Identifiant de la page en cours (ex: 0=Accueil, 3=Boutique).
    std::string themeActuel;        ///< Nom du thème visuel sélectionné.
    
    int ongletBoutique;             ///< Sous-page de la boutique (0 = Persos, 1 = Bombes, 2 = Explosions).
    int pageBombes;                 ///< Pagination spécifique pour la catégorie Bombes.

    std::string titreActuel;        ///< Texte affiché en gros en haut de l'écran.
    std::string messageParametres;

public:
    /**
     * @brief Constructeur par défaut. Charge la page d'accueil.
     */
    Menu();
    
    /**
     * @brief Met à jour le menu (survol de la souris, clics).
     * @param ev La structure d'événements contenant la position de la souris et l'état du clic.
     * @return L'ID du bouton cliqué, ou -99 si rien n'a été cliqué.
     */
    int update(const Evenement& ev);

    // --- GETTERS ---
    int getEtatMenu() const { return etatMenu; }
    const std::vector<Bouton>& getBoutons() const { return boutons; }
    std::string getThemeActuel() const { return themeActuel; } 
    int getOngletBoutique() const { return ongletBoutique; } 
    int getPageBombes() const { return pageBombes; } 
    std::string getTitreActuel() const { return titreActuel; }
    std::string getMessageParametres() const { return messageParametres; }

    // --- SETTERS ---
    void setEtatMenu(int e) { etatMenu = e; } 
    void setOnglet(int o) { ongletBoutique = o; } 
    void setThemeActuel(std::string t) { themeActuel = t; }
    void setPageBombes(int p) { pageBombes = p; }

    // --- CHARGEMENT DES PAGES (SANS DONNÉES JOUEUR) ---
    void chargerBoutonsPrincipal();
    void chargerBoutonsParametres(const Configuration& configuration,
                                  int actionToucheEnAttente = -1,
                                  const std::string& message = "");
    int sliderVolumeSousSouris(int x, int y) const;
    int volumeDepuisSouris(int slider, int x) const;
    void chargerBoutonsClassique();
    void chargerBoutonsAvance();
    void chargerBoutonsChoixNombreIA(int nombreIAActif);
    void chargerBoutonsChoixDifficulteIA();
    void chargerBoutonsChoixTheme(const std::string& difficulteIA = "");
    void chargerBoutonsChoixCarteFormat(int niveau, int manchesPourGagner);
    void chargerBoutonsFin();
    void chargerBoutonsRecords();
    void chargerBoutonsPause();
    void chargerBoutonsDemarrage();
    
    // --- CHARGEMENT DES PAGES (AVEC DONNÉES JOUEUR) ---
    void chargerBoutonsBoutique(const ProfilJoueur& profil); 
    void chargerBoutonsNouvellePartie(const ProfilJoueur& profil);    
    void chargerBoutonsChargerPartie(const ProfilJoueur& profil);
    void chargerBoutonsCasier(const ProfilJoueur& profil);
};

#endif