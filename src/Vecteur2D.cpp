#include "Vecteur2D.h"
#include <cmath>   

using namespace std;

// --- Constructeurs ---
Vecteur2D::Vecteur2D() {
    x = 0.0f;
    y = 0.0f;
}

Vecteur2D::Vecteur2D(float coordX, float coordY) {
    x = coordX;
    y = coordY;
}

// --- Méthodes de l'UML ---
void Vecteur2D::ajouter(const Vecteur2D& v) {
    x += v.x;
    y += v.y;
}

void Vecteur2D::multiplier(float s) {
    x *= s;
    y *= s;
}

float Vecteur2D::distance(const Vecteur2D& v) const {
    float dx = v.x - x;
    float dy = v.y - y;
    return sqrt(dx * dx + dy * dy);
}