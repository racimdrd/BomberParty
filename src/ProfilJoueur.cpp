#include "ProfilJoueur.h"
#include <fstream>
#include <iostream>

ProfilJoueur::ProfilJoueur() {
    idSauvegardeActuelle = 0; // Pas de sauvegarde chargée au tout début
    creerNouvelleSauvegarde(0); // Initialise tout à zéro en mémoire
}

bool ProfilJoueur::sauvegardeExiste(int slot) const {
    std::ifstream fichier("data/sauvegardes/save" + std::to_string(slot) + ".txt");
    return fichier.good(); 
}

void ProfilJoueur::chargerSauvegarde(int slot) {
    idSauvegardeActuelle = slot;
    std::ifstream fichier("data/sauvegardes/save" + std::to_string(slot) + ".txt");
    
    if (fichier.is_open()) {
        fichier >> creditsJ1 >> creditsJ2;
        fichier >> skinEquipeJ1 >> skinEquipeJ2;
        fichier >> bombeEquipeJ1 >> bombeEquipeJ2;
        fichier >> exploEquipeJ1 >> exploEquipeJ2;

        for(int i=0; i<6; i++) { int p; fichier >> p; skinsPossedesJ1[i] = (p == 1); }
        for(int i=0; i<6; i++) { int p; fichier >> p; skinsPossedesJ2[i] = (p == 1); }
        for(int i=0; i<12; i++) { int p; fichier >> p; bombesPossedesJ1[i] = (p == 1); }
        for(int i=0; i<12; i++) { int p; fichier >> p; bombesPossedesJ2[i] = (p == 1); }
        for(int i=0; i<12; i++) { int p; fichier >> p; explosPossedesJ1[i] = (p == 1); }
        for(int i=0; i<12; i++) { int p; fichier >> p; explosPossedesJ2[i] = (p == 1); }

        fichier.close();
    } else {
        creerNouvelleSauvegarde(slot); 
    }
}

void ProfilJoueur::creerNouvelleSauvegarde(int slot) {
    idSauvegardeActuelle = slot;
    creditsJ1 = 0; creditsJ2 = 0;
    skinEquipeJ1 = 0; skinEquipeJ2 = 0;
    bombeEquipeJ1 = 0; bombeEquipeJ2 = 0;
    exploEquipeJ1 = 0; exploEquipeJ2 = 0;

    for(int i=0; i<6; i++) { skinsPossedesJ1[i] = (i == 0); skinsPossedesJ2[i] = (i == 0); }
    for(int i=0; i<12; i++) { 
        bombesPossedesJ1[i] = (i == 0); bombesPossedesJ2[i] = (i == 0);
        explosPossedesJ1[i] = (i == 0); explosPossedesJ2[i] = (i == 0);
    }
    
    if (slot != 0) sauvegarderEtatActuel();
}

void ProfilJoueur::sauvegarderEtatActuel() const {
    if (idSauvegardeActuelle < 1 || idSauvegardeActuelle > 3) return; 
    
    std::ofstream fichier("data/sauvegardes/save" + std::to_string(idSauvegardeActuelle) + ".txt");
    if (fichier.is_open()) {
        fichier << creditsJ1 << " " << creditsJ2 << "\n";
        fichier << skinEquipeJ1 << " " << skinEquipeJ2 << "\n";
        fichier << bombeEquipeJ1 << " " << bombeEquipeJ2 << "\n";
        fichier << exploEquipeJ1 << " " << exploEquipeJ2 << "\n";

        for(int i=0; i<6; i++) { fichier << (skinsPossedesJ1[i] ? 1 : 0) << " "; } fichier << "\n";
        for(int i=0; i<6; i++) { fichier << (skinsPossedesJ2[i] ? 1 : 0) << " "; } fichier << "\n";
        for(int i=0; i<12; i++) { fichier << (bombesPossedesJ1[i] ? 1 : 0) << " "; } fichier << "\n";
        for(int i=0; i<12; i++) { fichier << (bombesPossedesJ2[i] ? 1 : 0) << " "; } fichier << "\n";
        for(int i=0; i<12; i++) { fichier << (explosPossedesJ1[i] ? 1 : 0) << " "; } fichier << "\n";
        for(int i=0; i<12; i++) { fichier << (explosPossedesJ2[i] ? 1 : 0) << " "; } fichier << "\n";
        fichier.close();
    }
}

// --- ARGENT ---
int ProfilJoueur::getCreditsJ1() const { return creditsJ1; }
int ProfilJoueur::getCreditsJ2() const { return creditsJ2; }
void ProfilJoueur::ajouterCredits(int joueur, int montant) {
    if (joueur == 1) creditsJ1 += montant; else creditsJ2 += montant;
    sauvegarderEtatActuel();
}
bool ProfilJoueur::depenserCredits(int joueur, int montant) {
    if (joueur == 1 && creditsJ1 >= montant) { creditsJ1 -= montant; sauvegarderEtatActuel(); return true; }
    if (joueur == 2 && creditsJ2 >= montant) { creditsJ2 -= montant; sauvegarderEtatActuel(); return true; }
    return false;
}

// --- SKINS PERSONNAGES ---
int ProfilJoueur::getSkinEquipe(int joueur) const { return (joueur == 1) ? skinEquipeJ1 : skinEquipeJ2; }
void ProfilJoueur::setSkinEquipe(int joueur, int id) {
    if (joueur == 1) skinEquipeJ1 = id; else skinEquipeJ2 = id;
    sauvegarderEtatActuel();
}
bool ProfilJoueur::possedeSkin(int joueur, int id) const { return (joueur == 1) ? skinsPossedesJ1[id] : skinsPossedesJ2[id]; }
void ProfilJoueur::debloquerSkin(int joueur, int id) {
    if (joueur == 1) skinsPossedesJ1[id] = true; else skinsPossedesJ2[id] = true;
    sauvegarderEtatActuel();
}

// --- SKINS BOMBES ---
int ProfilJoueur::getBombeEquipe(int joueur) const { return (joueur == 1) ? bombeEquipeJ1 : bombeEquipeJ2; }
void ProfilJoueur::setBombeEquipe(int joueur, int id) {
    if (joueur == 1) bombeEquipeJ1 = id; else bombeEquipeJ2 = id;
    sauvegarderEtatActuel();
}
bool ProfilJoueur::possedeBombe(int joueur, int id) const { return (joueur == 1) ? bombesPossedesJ1[id] : bombesPossedesJ2[id]; }
void ProfilJoueur::debloquerBombe(int joueur, int id) {
    if (joueur == 1) bombesPossedesJ1[id] = true; else bombesPossedesJ2[id] = true;
    sauvegarderEtatActuel();
}

// --- SKINS EXPLOSIONS ---
int ProfilJoueur::getExploEquipe(int joueur) const { return (joueur == 1) ? exploEquipeJ1 : exploEquipeJ2; }
void ProfilJoueur::setExploEquipe(int joueur, int id) {
    if (joueur == 1) exploEquipeJ1 = id; else exploEquipeJ2 = id;
    sauvegarderEtatActuel();
}
bool ProfilJoueur::possedeExplo(int joueur, int id) const { return (joueur == 1) ? explosPossedesJ1[id] : explosPossedesJ2[id]; }
void ProfilJoueur::debloquerExplo(int joueur, int id) {
    if (joueur == 1) explosPossedesJ1[id] = true; else explosPossedesJ2[id] = true;
    sauvegarderEtatActuel();
}