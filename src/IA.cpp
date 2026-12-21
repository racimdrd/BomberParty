#include "IA.h"
#include "MoteurJeu.h"
#include "Bombe.h"
#include "Bonus.h"
#include "JoueurHumain.h"
#include "Obstacle.h"
#include <algorithm>
#include <iostream>
#include <cstdlib>
#include <cmath> 
#include <chrono> 
#include <limits>
#include <queue>
#include <vector>

using namespace std;

// Fonctions utilitaires de calcul spatial (Inline)
inline int grille(float p) { return round(p / 10.0f); }
inline float dist(float x1, float y1, float x2, float y2) { return sqrt(pow(x2 - x1, 2) + pow(y2 - y1, 2)); }

namespace {
constexpr float TAILLE_CASE_IA = 10.0f;
constexpr float MARGE_SECURITE_FUITE = 0.5f;
}

ParametresIA IA::parametresPour(DifficulteIA difficulte) {
    switch (difficulte) {
        case DifficulteIA::FACILE:
            return {chrono::milliseconds(600), 25, 35, 40, 0,
                    16.0f, 30.0f, 5.0f, 20.0f, false, true};
        case DifficulteIA::DIFFICILE:
            return {chrono::milliseconds(80), 0, 100, 100, 0,
                    30.0f, 30.0f, 20.0f, 70.0f, true, true};
        case DifficulteIA::NORMAL:
        default:
            return {chrono::milliseconds(250), 0, 100, 100, 5,
                    22.0f, 30.0f, 15.0f, 40.0f, false, true};
    }
}

bool IA::estBonusBenefique(int type) {
    return type >= 1 && type <= 4;
}

IA::IA(Vecteur2D position, Vecteur2D dimension, float vit, MoteurJeu* moteur,
       DifficulteIA difficulte, int idParticipant)
    : Personnage(position, dimension, vit),
      difficulte(difficulte),
      parametres(parametresPour(difficulte)),
      idParticipant(idParticipant) {
    leMoteur = moteur;
    dernierTemps = chrono::steady_clock::now();
    decisionInitialisee = false;
    destination = position;
    destinationActive = false;
    destinationEvitement = false;

    // Initialisation des variables de gestion de l'animation
    directionAnimation = 0;      
    frameAnimation = 0; 
    timerAnimation = 0; 
    maxFrames = 4;
}

void IA::fixerDestination(const Vecteur2D& cible, bool evasion) {
    destination = cible;
    destinationActive = true;
    destinationEvitement = evasion;
}

void IA::terminerDestination() {
    destinationActive = false;
    destinationEvitement = false;
    setDirection(0.0f, 0.0f);
}

void IA::memoriserPosition() {
    Vecteur2D positionActuelle(pos.x, pos.y);
    if (!historiquePositions.empty()
        && historiquePositions.back().distance(positionActuelle) < 0.1f) {
        return;
    }

    historiquePositions.push_back(positionActuelle);
    if (historiquePositions.size() > 5) historiquePositions.erase(historiquePositions.begin());
}

bool IA::aBombeActive() const {
    const TableauDynamique& toutes = leMoteur->getToutesLesEntites();
    for (int i = 0; i < toutes.getTaille(); i++) {
        if (Bombe* bombe = dynamic_cast<Bombe*>(toutes.getElement(i))) {
            if (!bombe->estDetruit()
                && bombe->getIdProprietaire() == idParticipant) return true;
        }
    }
    return false;
}

void IA::mettreAJour() {
    Personnage::mettreAJour(); 
    if (!estVivant || !leMoteur) return;

    // ==========================================
    // 1. Gestion de l'animation
    // ==========================================
    
    // Mise à jour de l'état d'animation selon la vélocité directionnelle
    if (direction.x > 0) directionAnimation = 2;      
    else if (direction.x < 0) directionAnimation = 1; 
    else if (direction.y > 0) directionAnimation = 0; 
    else if (direction.y < 0) directionAnimation = 3; 

    // Incrémentation des frames si l'entité est en mouvement
    if (direction.x != 0 || direction.y != 0) {
        timerAnimation++;
        if (timerAnimation >= 10) {
            frameAnimation++;
            if (frameAnimation >= maxFrames) frameAnimation = 0;
            timerAnimation = 0;
        }
    } else {
        frameAnimation = 0;
        timerAnimation = 0;
    }

    // ==========================================
    // 2. Décision de la prochaine destination
    // ==========================================
    auto t = chrono::steady_clock::now();
    if (!decisionInitialisee
        || t - dernierTemps >= parametres.intervalleDecision) {
        dernierTemps = t;
        decisionInitialisee = true;
        calculerDecision();
    }
}

Vecteur2D IA::calculerCheminAStar(int tX, int tY, const vector<vector<int>>& G) {
    int sX = grille(pos.x), sY = grille(pos.y);
    if (sX < 0 || sX >= 25 || sY < 0 || sY >= 12
        || tX < 0 || tX >= 25 || tY < 0 || tY >= 12 || G[tX][tY] == 2
        || (G[tX][tY] == 3 && difficulte != DifficulteIA::FACILE)) {
        return Vecteur2D(-1.0f, -1.0f);
    }
    if (sX == tX && sY == tY) return Vecteur2D(pos.x, pos.y);

    struct Node { bool ferme=false; int g=9999, f=9999, pX=-1, pY=-1; };
    vector<vector<Node>> cases(25, vector<Node>(12));
    vector<pair<int, int>> ouvert = {{sX, sY}}; 

    cases[sX][sY].g = 0; 
    cases[sX][sY].f = abs(tX - sX) + abs(tY - sY);

    while(!ouvert.empty()) {
        int bIdx = 0;
        for(size_t i=1; i<ouvert.size(); i++) if(cases[ouvert[i].first][ouvert[i].second].f < cases[ouvert[bIdx].first][ouvert[bIdx].second].f) bIdx = i;
        int cx = ouvert[bIdx].first, cy = ouvert[bIdx].second;
        ouvert.erase(ouvert.begin() + bIdx);
        cases[cx][cy].ferme = true;

        if(cx == tX && cy == tY) {
            while(cases[cx][cy].pX != sX || cases[cx][cy].pY != sY) {
                int px = cases[cx][cy].pX, py = cases[cx][cy].pY;
                cx = px; cy = py;
                if (cx == -1) break; 
            }
            return Vecteur2D(cx * 10.0f, cy * 10.0f); 
        }

        int dx[]={0,0,-1,1}, dy[]={-1,1,0,0};
        for(int i=0; i<4; i++) {
            int nx = cx + dx[i], ny = cy + dy[i];
            if (nx >= 0 && nx < 25 && ny >= 0 && ny < 12
                && G[nx][ny] != 2
                && (G[nx][ny] != 3 || difficulte == DifficulteIA::FACILE)
                && !cases[nx][ny].ferme) {
                int coutP = G[nx][ny] == 1 ? 20 : (G[nx][ny] == 3 ? 50 : 1);
                for (const auto& h : historiquePositions) if (nx == grille(h.x) && ny == grille(h.y)) coutP += 50;
                
                if(cases[cx][cy].g + coutP < cases[nx][ny].g) { 
                    cases[nx][ny].g = cases[cx][cy].g + coutP;
                    cases[nx][ny].f = cases[nx][ny].g * 10 + (abs(tX - nx) + abs(tY - ny)) * 10; 
                    cases[nx][ny].pX = cx; cases[nx][ny].pY = cy;
                    bool inO = false; for(auto& p : ouvert) if(p.first==nx && p.second==ny) inO=true;
                    if(!inO) ouvert.push_back({nx, ny});
                }
            }
        }
    }
    return Vecteur2D(-1, -1); 
}

vector<vector<int>> IA::construireGrilleMentale() const {
    vector<vector<int>> G(25, vector<int>(12, 0)); 
    const TableauDynamique& toutes = leMoteur->getToutesLesEntites();
    
    for(int i=0; i<toutes.getTaille(); i++) {
        if(Entite* e = toutes.getElement(i); e && !e->estDetruit()) {
            if (dynamic_cast<JoueurHumain*>(e) || dynamic_cast<IA*>(e)) continue;

            int x = grille(e->getX()), y = grille(e->getY());
            if(x>=0 && x<25 && y>=0 && y<12) {
                if (Bonus* bonus = dynamic_cast<Bonus*>(e)) {
                    if (!estBonusBenefique(bonus->getType())) G[x][y] = 3;
                } else if (dynamic_cast<Bombe*>(e) || (e->estSolide() && !e->estDestructible())) {
                    G[x][y] = 2; 
                } 
                else if (e->estSolide() && e->estDestructible()) {
                    G[x][y] = 1; 
                }
            }
        }
    }
    return G;
}

Bombe* IA::detecterDangerImminent(const vector<vector<int>>& G) const {
    int iaX = grille(pos.x), iaY = grille(pos.y);
    float centreX = pos.x + dim.x / 2.0f;
    float centreY = pos.y + dim.y / 2.0f;
    const TableauDynamique& toutes = leMoteur->getToutesLesEntites();
    
    for (int i=0; i<toutes.getTaille(); i++) {
        if (Bombe* b = dynamic_cast<Bombe*>(toutes.getElement(i))) {
            if (b->estDetruit()) continue;

            if (parametres.anticipationExplosion) {
                if (caseMenaceeParBombe(b, iaX, iaY, G)) return b;
            } else if (iaX == grille(b->getX()) || iaY == grille(b->getY())) {
                if (dist(b->getX() + 5.0f, b->getY() + 5.0f, centreX, centreY)
                    < b->getRayon() * 10.0f + parametres.margeDetectionDanger) {
                    return b;
                }
            }
        }
    }
    return nullptr; 
}

bool IA::caseMenaceeParBombe(const Bombe* bombe, int caseX, int caseY,
                             const vector<vector<int>>& G) const {
    int bombeX = grille(bombe->getX());
    int bombeY = grille(bombe->getY());
    int dx = caseX - bombeX;
    int dy = caseY - bombeY;
    if (dx != 0 && dy != 0) return false;

    int distance = abs(dx) + abs(dy);
    if (distance > bombe->getRayon()) return false;

    int pasX = (dx > 0) - (dx < 0);
    int pasY = (dy > 0) - (dy < 0);
    for (int etape = 1; etape < distance; etape++) {
        int x = bombeX + pasX * etape;
        int y = bombeY + pasY * etape;
        if (x < 0 || x >= 25 || y < 0 || y >= 12
            || G[x][y] == 1 || G[x][y] == 2) return false;
    }
    return true;
}

void IA::ajouterExplosionALaCarte(vector<vector<float>>& delais,
                                  const vector<vector<int>>& G,
                                  int bombeX, int bombeY, int portee,
                                  float tempsAvantExplosion) const {
    if (bombeX < 0 || bombeX >= 25 || bombeY < 0 || bombeY >= 12) return;
    delais[bombeX][bombeY] = min(delais[bombeX][bombeY], tempsAvantExplosion);

    const int dx[] = {0, 0, -1, 1};
    const int dy[] = {-1, 1, 0, 0};
    for (int direction = 0; direction < 4; direction++) {
        for (int etape = 1; etape <= portee; etape++) {
            int x = bombeX + dx[direction] * etape;
            int y = bombeY + dy[direction] * etape;
            if (x < 0 || x >= 25 || y < 0 || y >= 12 || G[x][y] == 2) break;

            int etatCase = G[x][y];
            delais[x][y] = min(delais[x][y], tempsAvantExplosion);
            if (etatCase == 1) break;
        }
    }
}

vector<vector<float>> IA::construireCarteMenaces(const vector<vector<int>>& G) const {
    vector<vector<float>> delais(25, vector<float>(12, numeric_limits<float>::infinity()));
    const TableauDynamique& toutes = leMoteur->getToutesLesEntites();
    for (int i = 0; i < toutes.getTaille(); i++) {
        if (Bombe* bombe = dynamic_cast<Bombe*>(toutes.getElement(i))) {
            if (!bombe->estDetruit()) {
                ajouterExplosionALaCarte(delais, G, grille(bombe->getX()),
                                         grille(bombe->getY()), bombe->getRayon(),
                                         bombe->getTimer());
            }
        }
    }
    return delais;
}

bool IA::hitboxMenacee(const vector<vector<float>>& delais) const {
    Rectangle hitbox = getHitbox();
    for (int x = 0; x < 25; x++) {
        for (int y = 0; y < 12; y++) {
            if (isfinite(delais[x][y])
                && hitbox.intersecte(Rectangle(x * TAILLE_CASE_IA, y * TAILLE_CASE_IA,
                                               TAILLE_CASE_IA, TAILLE_CASE_IA))) {
                return true;
            }
        }
    }
    return false;
}

bool IA::trouverCaseSure(const vector<vector<int>>& G,
                         const vector<vector<float>>& delais,
                         Vecteur2D& prochaineCase, int& nombrePas,
                         float margeSecurite) const {
    int departX = grille(pos.x), departY = grille(pos.y);
    if (departX < 0 || departX >= 25 || departY < 0 || departY >= 12 || vitesse <= 0.0f) {
        return false;
    }

    vector<vector<float>> delaisFuite = delais;
    Rectangle hitbox = getHitbox();
    for (int x = 0; x < 25; x++) {
        for (int y = 0; y < 12; y++) {
            if (isfinite(delais[x][y])
                && hitbox.intersecte(Rectangle(x * TAILLE_CASE_IA, y * TAILLE_CASE_IA,
                                               TAILLE_CASE_IA, TAILLE_CASE_IA))) {
                delaisFuite[departX][departY] = min(
                    delaisFuite[departX][departY], delais[x][y]);
            }
        }
    }

    vector<vector<int>> grilleFuite = G;
    const TableauDynamique& toutes = leMoteur->getToutesLesEntites();
    for (int i = 0; i < toutes.getTaille(); i++) {
        Personnage* autre = dynamic_cast<Personnage*>(toutes.getElement(i));
        if (!autre || autre == this || autre->estDetruit()) continue;
        int x = grille(autre->getX()), y = grille(autre->getY());
        if (x >= 0 && x < 25 && y >= 0 && y < 12
            && (x != departX || y != departY)) {
            grilleFuite[x][y] = 2;
        }
    }

    struct Noeud {
        int x;
        int y;
        int pas;
        int premierX;
        int premierY;
    };
    const int dx[] = {1, -1, 0, 0};
    const int dy[] = {0, 0, 1, -1};
    const float tempsParCase = TAILLE_CASE_IA / vitesse;
    const float correctionDepart = 5.0f / vitesse;
    auto chercherCaseSure = [&](bool autoriserMalus) {
        if (!isfinite(delaisFuite[departX][departY])) {
            prochaineCase = Vecteur2D(pos.x, pos.y);
            nombrePas = 0;
            return true;
        }

        queue<Noeud> file;
        vector<vector<bool>> visite(25, vector<bool>(12, false));
        file.push({departX, departY, 0, departX, departY});
        visite[departX][departY] = true;

        while (!file.empty()) {
            Noeud courant = file.front();
            file.pop();

            for (int direction = 0; direction < 4; direction++) {
                int x = courant.x + dx[direction];
                int y = courant.y + dy[direction];
                if (x < 0 || x >= 25 || y < 0 || y >= 12
                    || visite[x][y] || grilleFuite[x][y] == 1
                    || grilleFuite[x][y] == 2
                    || (grilleFuite[x][y] == 3 && !autoriserMalus)) {
                    continue;
                }

                int pas = courant.pas + 1;
                float tempsSortieCourant = pas * tempsParCase
                    + correctionDepart + margeSecurite;
                if (isfinite(delaisFuite[courant.x][courant.y])
                    && tempsSortieCourant >= delaisFuite[courant.x][courant.y]) {
                    continue;
                }

                float tempsSortieCase = (pas + 1) * tempsParCase
                    + correctionDepart + margeSecurite;
                if (isfinite(delaisFuite[x][y])
                    && tempsSortieCase >= delaisFuite[x][y]) continue;

                int premierX = courant.pas == 0 ? x : courant.premierX;
                int premierY = courant.pas == 0 ? y : courant.premierY;
                visite[x][y] = true;
                if (!isfinite(delaisFuite[x][y])) {
                    prochaineCase = Vecteur2D(
                        premierX * TAILLE_CASE_IA + (TAILLE_CASE_IA - dim.x) / 2.0f,
                        premierY * TAILLE_CASE_IA + (TAILLE_CASE_IA - dim.y) / 2.0f);
                    nombrePas = pas;
                    return true;
                }
                file.push({x, y, pas, premierX, premierY});
            }
        }
        return false;
    };
    return chercherCaseSure(false) || chercherCaseSure(true);
}

bool IA::calculerFuiteApresPose(int bombeX, int bombeY,
                                Vecteur2D& prochaineCase) const {
    vector<vector<int>> G = construireGrilleMentale();
    int departX = grille(pos.x), departY = grille(pos.y);
    if (departX < 0 || departX >= 25 || departY < 0 || departY >= 12
        || G[departX][departY] != 0 || getTempsExplosion() <= MARGE_SECURITE_FUITE) {
        return false;
    }

    const TableauDynamique& toutes = leMoteur->getToutesLesEntites();
    for (int i = 0; i < toutes.getTaille(); i++) {
        Personnage* autre = dynamic_cast<Personnage*>(toutes.getElement(i));
        if (autre && autre != this && !autre->estDetruit()
            && getHitbox().intersecte(autre->getHitbox())) {
            return false;
        }
    }

    vector<vector<float>> delais = construireCarteMenaces(G);
    if (hitboxMenacee(delais)) return false;

    ajouterExplosionALaCarte(delais, G, bombeX, bombeY, getPorteeBombe(), getTempsExplosion());
    int nombrePas = 0;
    return trouverCaseSure(G, delais, prochaineCase, nombrePas,
                           MARGE_SECURITE_FUITE) && nombrePas > 0;
}

bool IA::tenterSurvie(Bombe* danger, const vector<vector<int>>& G) {
    if (!danger) {
        terminerDestination();
        return false;
    }

    vector<vector<float>> delais = construireCarteMenaces(G);
    Vecteur2D prochaineCase;
    int nombrePas = 0;
    if (trouverCaseSure(G, delais, prochaineCase, nombrePas,
                       MARGE_SECURITE_FUITE) && nombrePas > 0) {
        fixerDestination(prochaineCase, true);
    } else {
        terminerDestination();
    }
    return true;
}

void IA::chasserCible(Personnage* cible, const vector<vector<int>>& G) {
    float d = dist(cible->getX() + 5.0f, cible->getY() + 5.0f,
                   pos.x + dim.x / 2.0f, pos.y + dim.y / 2.0f);
    bool poserBombe = false;
    if (difficulte == DifficulteIA::DIFFICILE) {
        int bombeX = static_cast<int>(floor((pos.x + dim.x / 2.0f) / TAILLE_CASE_IA));
        int bombeY = static_cast<int>(floor((pos.y + dim.y / 2.0f) / TAILLE_CASE_IA));
        int cibleX = grille(cible->getX()), cibleY = grille(cible->getY());
        int dx = cibleX - bombeX, dy = cibleY - bombeY;
        int distanceCases = abs(dx) + abs(dy);
        bool ligneClaire = (dx == 0 || dy == 0) && distanceCases <= getPorteeBombe();
        int pasX = (dx > 0) - (dx < 0);
        int pasY = (dy > 0) - (dy < 0);
        for (int etape = 1; ligneClaire && etape < distanceCases; etape++) {
            if (G[bombeX + pasX * etape][bombeY + pasY * etape] != 0) ligneClaire = false;
        }

        int sortiesJoueur = 0;
        const int voisinsX[] = {1, -1, 0, 0};
        const int voisinsY[] = {0, 0, 1, -1};
        for (int direction = 0; direction < 4; direction++) {
            int x = cibleX + voisinsX[direction];
            int y = cibleY + voisinsY[direction];
            if (x >= 0 && x < 25 && y >= 0 && y < 12 && G[x][y] == 0) sortiesJoueur++;
        }
        bool ciblePiegeeProche = d <= parametres.distancePoseBombe && sortiesJoueur <= 1;
        poserBombe = ligneClaire || ciblePiegeeProche;
    } else {
        poserBombe = d <= parametres.distancePoseBombe
            ? rand() % 100 < parametres.probabilitePoseBombeProche
            : d > parametres.distanceBombeDistante
                && rand() % 100 < parametres.probabilitePoseBombeDistante;
    }

    if (poserBombe) {
        if (aBombeActive()) {
            terminerDestination();
            return;
        }
        if (!poserBombeEtFuir(G)) terminerDestination();
        return;
    }

    Vecteur2D next = calculerCheminAStar(grille(cible->getX()), grille(cible->getY()), G);
    if (next.x != -1.0f) {
        int nx = grille(next.x), ny = grille(next.y);
        if (nx>=0 && nx<25 && ny>=0 && ny<12 && G[nx][ny]==1) {
            if (aBombeActive()
                || (difficulte != DifficulteIA::DIFFICILE
                    && rand() % 100 >= parametres.probabilitePoseBombeObstacle)) {
                terminerDestination();
                return;
            }
            if (!poserBombeEtFuir(G)) terminerDestination();
            return;
        }

        fixerDestination(Vecteur2D(
            next.x + (10.0f - dim.x) / 2.0f,
            next.y + (10.0f - dim.y) / 2.0f));
    } else {
        terminerDestination();
    }
}

bool IA::poserBombeEtFuir(const vector<vector<int>>& G) {
    float positionX = floor((pos.x + dim.x / 2.0f) / TAILLE_CASE_IA) * TAILLE_CASE_IA;
    float positionY = floor((pos.y + dim.y / 2.0f) / TAILLE_CASE_IA) * TAILLE_CASE_IA;
    Vecteur2D destinationFuite;
    if (difficulte == DifficulteIA::DIFFICILE
        && !calculerFuiteApresPose(
            static_cast<int>(positionX / TAILLE_CASE_IA),
            static_cast<int>(positionY / TAILLE_CASE_IA), destinationFuite)) {
        return false;
    }

    Vecteur2D positionBombe(positionX, positionY);
    Bombe* bombe = new Bombe(positionBombe, Vecteur2D(10, 10),
                             getTempsExplosion(), getPorteeBombe(), nullptr,
                             idParticipant, getIdentifiantBombe());
    leMoteur->ajouterEntite(bombe);
    historiquePositions.clear();
    if (difficulte == DifficulteIA::DIFFICILE) {
        fixerDestination(destinationFuite, true);
    } else {
        tenterSurvie(bombe, G);
    }
    return true;
}

bool IA::tenterDeplacementAleatoire(const vector<vector<int>>& G) {
    int x = grille(pos.x), y = grille(pos.y);
    if (x < 0 || x >= 25 || y < 0 || y >= 12) return false;

    const int dx[] = {1, -1, 0, 0};
    const int dy[] = {0, 0, 1, -1};
    int depart = rand() % 4;
    for (int i = 0; i < 4; i++) {
        int direction = (depart + i) % 4;
        int nx = x + dx[direction], ny = y + dy[direction];
        if (nx >= 0 && nx < 25 && ny >= 0 && ny < 12 && G[nx][ny] == 0) {
            fixerDestination(Vecteur2D(
                nx * 10.0f + (10.0f - dim.x) / 2.0f,
                ny * 10.0f + (10.0f - dim.y) / 2.0f));
            return true;
        }
    }
    return false;
}

bool IA::tenterCollecteBonus() {
    vector<vector<int>> grillePhysique = construireGrilleMentale();
    vector<vector<float>> delais = construireCarteMenaces(grillePhysique);
    vector<vector<int>> grilleSure = grillePhysique;
    for (int x = 0; x < 25; x++) {
        for (int y = 0; y < 12; y++) {
            if (isfinite(delais[x][y])) grilleSure[x][y] = 2;
        }
    }

    const TableauDynamique& toutes = leMoteur->getToutesLesEntites();

    Bonus* bonusCible = nullptr;
    Vecteur2D prochaineCaseBonus(-1.0f, -1.0f);
    float distanceMin = parametres.rayonDetectionBonus;
    for (int i = 0; i < toutes.getTaille(); i++) {
        Bonus* bonus = dynamic_cast<Bonus*>(toutes.getElement(i));
        if (!bonus || bonus->estDetruit() || !estBonusBenefique(bonus->getType())) continue;

        int bx = grille(bonus->getX()), by = grille(bonus->getY());
        if (bx < 0 || bx >= 25 || by < 0 || by >= 12 || grilleSure[bx][by] == 2) continue;

        float distance = dist(pos.x + dim.x / 2.0f, pos.y + dim.y / 2.0f,
                              bonus->getX() + 5.0f, bonus->getY() + 5.0f);
        if (distance <= distanceMin) {
            Vecteur2D prochaineCase = calculerCheminAStar(bx, by, grilleSure);
            if (prochaineCase.x == -1.0f) continue;
            distanceMin = distance;
            bonusCible = bonus;
            prochaineCaseBonus = prochaineCase;
        }
    }
    if (!bonusCible) return false;

    Vecteur2D next = prochaineCaseBonus;
    if (next.x == -1.0f) return false;

    int nx = grille(next.x), ny = grille(next.y);
    if (nx < 0 || nx >= 25 || ny < 0 || ny >= 12) return false;
    if (grillePhysique[nx][ny] == 1) {
        return !aBombeActive() && poserBombeEtFuir(grillePhysique);
    }
    if (grilleSure[nx][ny] != 0) return false;
    fixerDestination(Vecteur2D(
        next.x + (10.0f - dim.x) / 2.0f,
        next.y + (10.0f - dim.y) / 2.0f));
    return true;
}

void IA::calculerDecision() {
    vector<vector<int>> G = construireGrilleMentale();
    if (difficulte == DifficulteIA::DIFFICILE) {
        vector<vector<float>> delais = construireCarteMenaces(G);
        bool caseActuelleMenacee = hitboxMenacee(delais);
        int destinationX = grille(destination.x), destinationY = grille(destination.y);
        bool cheminMenace = destinationActive && !destinationEvitement
            && destinationX >= 0 && destinationX < 25
            && destinationY >= 0 && destinationY < 12
            && isfinite(delais[destinationX][destinationY]);

        if (caseActuelleMenacee || cheminMenace) {
            if (!destinationEvitement) {
                Vecteur2D prochaineCaseSure;
                int nombrePas = 0;
                if (trouverCaseSure(G, delais, prochaineCaseSure, nombrePas, 0.05f)) {
                    fixerDestination(prochaineCaseSure, true);
                } else {
                    terminerDestination();
                }
            }
            return;
        }
        if (destinationEvitement) return;

        for (int x = 0; x < 25; x++) {
            for (int y = 0; y < 12; y++) {
                if (isfinite(delais[x][y])) G[x][y] = 2;
            }
        }
    } else {
        if (Bombe* danger = detecterDangerImminent(G)) {
            if (!destinationEvitement) tenterSurvie(danger, G);
            return;
        }
        if (destinationActive && destinationEvitement) return;
    }

    if (parametres.collecteBonus && tenterCollecteBonus()) return;
    if (difficulte == DifficulteIA::DIFFICILE && destinationActive) return;

    Personnage* cible = nullptr;
    const TableauDynamique& toutes = leMoteur->getToutesLesEntites();

    if (leMoteur->getNombreIAActives() > 1) {
        float distanceMinimale = numeric_limits<float>::max();
        for (int i = 0; i < toutes.getTaille(); i++) {
            Personnage* autre = dynamic_cast<Personnage*>(toutes.getElement(i));
            if (!autre || autre == this || autre->estDetruit()
                || !autre->getEstVivant()) {
                continue;
            }
            float distance = dist(
                autre->getX() + 5.0f,
                autre->getY() + 5.0f,
                pos.x + dim.x / 2.0f, pos.y + dim.y / 2.0f);
            if (distance < distanceMinimale) {
                distanceMinimale = distance;
                cible = autre;
            }
        }
    } else if (JoueurHumain* joueur = leMoteur->getJoueurPrincipal()) {
        if (!joueur->estDetruit() && joueur->getEstVivant()) {
            cible = joueur;
        }
    }

    if (cible && parametres.probabiliteDeplacementAleatoire > 0
        && rand() % 100 < parametres.probabiliteDeplacementAleatoire
        && tenterDeplacementAleatoire(G)) {
        return;
    }

    if (cible) chasserCible(cible, G);
    else terminerDestination();
}
