/**
 * @file TableauDynamique.h
 * @brief Déclaration de la classe TableauDynamique (gestion mémoire sur mesure).
 */
#ifndef _TAB_DYN
#define _TAB_DYN

class Entite;

/**
 * @class TableauDynamique
 * @brief Structure de données gérant un tableau dynamique de pointeurs d'Entite.
 * * Sert de conteneur principal pour le MoteurJeu, redimensionnant automatiquement
 * sa capacité lorsqu'il est plein.
 */
class TableauDynamique {
private:
    int capacite;         ///< Capacité maximale actuelle du tableau en mémoire.
    int taille_utilisee;  ///< Nombre d'éléments réellement stockés.
    Entite ** tab;        ///< Tableau de pointeurs vers des objets Entite.

public:
    /**
     * @brief Constructeur par défaut. Alloue une capacité initiale.
     */
    TableauDynamique();

    /**
     * @brief Destructeur. Libère la mémoire du tableau lui-même.
     */
    ~TableauDynamique();
    
    /**
     * @brief Ajoute un pointeur d'Entite à la fin du tableau (agrandit si nécessaire).
     * @param e Le pointeur vers l'Entite à ajouter.
     */
    void ajouterElement(Entite* e);

    /**
     * @brief Récupère l'élément à un index précis.
     * @param index L'indice de l'élément (0 à taille_utilisee - 1).
     * @return Le pointeur vers l'Entite, ou nullptr si l'index est invalide.
     */
    Entite* getElement(int index) const;

    /**
     * @brief Supprime l'élément à un index donné et décale les éléments suivants.
     * @param index L'indice de l'élément à retirer.
     */
    void supprimerElement(int index);
    
    /**
     * @brief Renvoie le nombre d'éléments actuellement stockés.
     * @return La taille utilisée en entier.
     */
    int getTaille() const;

    /**
     * @brief Vide le tableau et appelle le destructeur (delete) sur toutes les entités contenues.
     */
    void viderEtDetruire();
};

#endif