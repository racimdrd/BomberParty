#include "TableauDynamique.h"
#include <iostream>
#include "Entite.h"

// Constructeur par défaut
TableauDynamique::TableauDynamique() {
    capacite = 10; // On commence avec une capacité de 10
    taille_utilisee = 0;
    tab = new Entite*[capacite]; // Allocation du tableau de pointeurs
}

// Destructeur
TableauDynamique::~TableauDynamique() {
    viderEtDetruire();
    delete[] tab;
}

// Ajoute un pointeur d'Entite à la fin du tableau
void TableauDynamique::ajouterElement(Entite* e) {
    if (taille_utilisee == capacite) {
        capacite *= 2;
        Entite** temp = new Entite*[capacite];
        
        for (int i = 0; i < taille_utilisee; ++i) {
            temp[i] = tab[i];
        }
        
        delete[] tab;
        tab = temp;
    }
    
    tab[taille_utilisee] = e;
    taille_utilisee++;
}


Entite* TableauDynamique::getElement(int index) const {
    if (index >= 0 && index < taille_utilisee) {
        return tab[index];
    }
    return nullptr; // Renvoie un pointeur vide si l'indice est mauvais
}

// Supprime un élément en décalant tous les suivants vers la gauche
void TableauDynamique::supprimerElement(int index) {
    if (index >= 0 && index < taille_utilisee) {
        for (int i = index; i < taille_utilisee - 1; ++i) {
            tab[i] = tab[i + 1];
        }
        taille_utilisee--;
    }
}


int TableauDynamique::getTaille() const {
    return taille_utilisee;
}


void TableauDynamique::viderEtDetruire() {
    // 1. On détruit les objets pointés (on rend la mémoire)
    for (int i = 0; i < taille_utilisee; i++) {
        if (tab[i] != nullptr) {
            delete tab[i];
            tab[i] = nullptr;
        }
    }
    // 2. On remet le compteur à zéro (le tableau est maintenant considéré comme vide)
    taille_utilisee = 0;
}