/**
 * @file winTxt.h
 * @brief Déclaration de la classe WinTXT pour l'affichage console.
 */
#ifndef WINTXT_H
#define WINTXT_H

/**
 * @class WinTXT
 * @brief Une fenêtre texte représentant un tableau 2D de caractères.
 * * Permet de dessiner des caractères ASCII à des coordonnées précises dans le terminal.
 */
class WinTXT
{
private:
    int dimx;  ///< Largeur de la fenêtre texte.
    int dimy;  ///< Hauteur de la fenêtre texte.
    char *win; ///< Tableau 1D stockant le contenu de la fenêtre simulé en 2D.

public:
    /**
     * @brief Constructeur d'une fenêtre texte.
     * @param dx Largeur.
     * @param dy Hauteur.
     */
    WinTXT(int dx, int dy);

    /**
     * @brief Destructeur. Libère le tableau de caractères.
     */
    ~WinTXT() { if (win!=nullptr) delete []win; }

    /**
     * @brief Remplit toute la fenêtre avec un caractère de fond.
     * @param c Caractère (par défaut un espace).
     */
    void clear(char c = ' ');

    /**
     * @brief Place un caractère à une position donnée (x, y).
     * @param x Coordonnée X.
     * @param y Coordonnée Y.
     * @param c Le caractère à dessiner.
     */
    void print(int x, int y, char c);

    /**
     * @brief Place une chaîne de caractères à partir d'une position donnée (x, y).
     * @param x Coordonnée X de départ.
     * @param y Coordonnée Y.
     * @param c Pointeur vers la chaîne de caractères.
     */
    void print(int x, int y, char *c);

    /**
     * @brief Affiche le contenu de la fenêtre simulée dans la vraie console.
     * @param x Décalage X d'affichage.
     * @param y Décalage Y d'affichage.
     */
    void draw(int x = 0, int y = 0);

    /**
     * @brief Met le programme en pause jusqu'à l'appui sur une touche.
     */
    void pause();

    /**
     * @brief Récupère le caractère frappé au clavier de manière non bloquante.
     * @return Le caractère tapé.
     */
    char getCh();
};

/**
 * @brief Efface complètement l'écran du terminal.
 */
void termClear();

#endif