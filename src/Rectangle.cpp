#include "Rectangle.h"

// Constructeur par défaut
Rectangle::Rectangle() {
    x = 0.0f;
    y = 0.0f;
    w = 0.0f;
    h = 0.0f;
}

// Constructeur avec paramètres
Rectangle::Rectangle(float coordX, float coordY, float width, float height) {
    x = coordX;
    y = coordY;
    w = width;
    h = height;
}

// Vérifie si un point précis est à l'intérieur du rectangle
bool Rectangle::contientPoint(const Vecteur2D& p) const {
    return (p.x >= x && p.x <= x + w && 
            p.y >= y && p.y <= y + h);
}

// Vérifie si deux rectangles se touchent ou se chevauchent
bool Rectangle::intersecte(const Rectangle& r) const {
    // L'astuce : on ajoute le signe "=" pour autoriser les entités à se frôler
    bool tropAGauche = (r.x + r.w <= x);
    bool tropADroite = (r.x >= x + w);
    bool tropHaut    = (r.y + r.h <= y);
    bool tropBas     = (r.y >= y + h);

    // S'ils ne sont aucun des quatre, c'est qu'ils se chevauchent vraiment !
    return !(tropAGauche || tropADroite || tropHaut || tropBas);
}

