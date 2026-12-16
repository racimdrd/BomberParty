#include "IA.h"
#include "MoteurJeu.h"
#include "Bombe.h"
#include "JoueurHumain.h"
#include "Obstacle.h"
#include <iostream>
#include <cstdlib>
#include <cmath> 
#include <chrono> 
#include <vector>

using namespace std;

// Fonctions utilitaires de calcul spatial (Inline)
inline int grille(float p) { return round(p / 10.0f); }
inline float dist(float x1, float y1, float x2, float y2) { return sqrt(pow(x2 - x1, 2) + pow(y2 - y1, 2)); }

IA::IA(Vecteur2D position, Vecteur2D dimension, float vit, int niv, MoteurJeu* moteur)
    : Personnage(position, dimension, vit) {
    niveau = niv;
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
            if (!bombe->estDetruit() && bombe->getProprietaire() == nullptr) return true;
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
        || chrono::duration_cast<chrono::milliseconds>(t - dernierTemps).count() >= 100) {
        dernierTemps = t;
        decisionInitialisee = true;
        calculerDecision();
    }
}

Vecteur2D IA::calculerCheminAStar(JoueurHumain* cible, const vector<vector<int>>& G) {
    int sX = grille(pos.x), sY = grille(pos.y), tX = grille(cible->getX()), tY = grille(cible->getY());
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
            if(nx>=0 && nx<25 && ny>=0 && ny<12 && G[nx][ny]!=2 && !cases[nx][ny].ferme) {
                int coutP = (G[nx][ny]==1) ? 20 : 1; 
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
                if (dynamic_cast<Bombe*>(e) || (e->estSolide() && !e->estDestructible())) {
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

Bombe* IA::detecterDangerImminent() const {
    int iaX = grille(pos.x), iaY = grille(pos.y);
    float centreX = pos.x + dim.x / 2.0f;
    float centreY = pos.y + dim.y / 2.0f;
    const TableauDynamique& toutes = leMoteur->getToutesLesEntites();
    
    for (int i=0; i<toutes.getTaille(); i++) {
        if (Bombe* b = dynamic_cast<Bombe*>(toutes.getElement(i))) {
            if (!b->estDetruit() && (iaX == grille(b->getX()) || iaY == grille(b->getY()))) {
                if (dist(b->getX() + 5.0f, b->getY() + 5.0f, centreX, centreY)
                    < b->getRayon() * 10.0f + 15.0f) {
                    return b;
                }
            }
        }
    }
    return nullptr; 
}

bool IA::tenterSurvie(Bombe* danger, const vector<vector<int>>& G) {
    int iaX = grille(pos.x), iaY = grille(pos.y), bX = grille(danger->getX()), bY = grille(danger->getY());
    if (iaX != bX && iaY != bY) {
        terminerDestination();
        return true;
    }

    int dx[]={1,-1,0,0}, dy[]={0,0,1,-1}, bDir=-1; float mScore=-9999;
    int cibleX = iaX, cibleY = iaY;
    for (int i=0; i<4; i++) {
        int nx = iaX+dx[i], ny = iaY+dy[i];
        if (nx>=0 && nx<25 && ny>=0 && ny<12 && G[nx][ny]==0) {
            float s = dist(nx*10, ny*10, danger->getX(), danger->getY());
            if (nx!=bX && ny!=bY) s += 1000; 
            if (s > mScore) {
                mScore = s;
                bDir = i;
                cibleX = nx;
                cibleY = ny;
            }
        }
    }
    if (bDir != -1) {
        setDirection(dx[bDir], dy[bDir]);
        fixerDestination(Vecteur2D(cibleX * 10.0f, cibleY * 10.0f), true);
    } else {
        terminerDestination();
    }
    return true; 
}

void IA::chasserCible(JoueurHumain* cible, const vector<vector<int>>& G) {
    float d = dist(cible->getX() + 5.0f, cible->getY() + 5.0f,
                   pos.x + dim.x / 2.0f, pos.y + dim.y / 2.0f);
    if (d <= 22.0f || (d > 30.0f && rand()%100 < 5)) {
        if (aBombeActive()) {
            terminerDestination();
            return;
        }

        Vecteur2D positionBombe(
            floor((pos.x + dim.x / 2.0f) / 10.0f) * 10.0f,
            floor((pos.y + dim.y / 2.0f) / 10.0f) * 10.0f);
        Bombe* bombe = new Bombe(positionBombe, Vecteur2D(10, 10),
                                 getTempsExplosion(), getPorteeBombe(), nullptr);
        leMoteur->ajouterEntite(bombe);
        historiquePositions.clear();
        tenterSurvie(bombe, G);
        return;
    }

    Vecteur2D next = calculerCheminAStar(cible, G);
    if (next.x != -1.0f) {
        int nx = grille(next.x), ny = grille(next.y);
        if (nx>=0 && nx<25 && ny>=0 && ny<12 && G[nx][ny]==1) {
            if (aBombeActive()) {
                terminerDestination();
                return;
            }

            Vecteur2D positionBombe(
                floor((pos.x + dim.x / 2.0f) / 10.0f) * 10.0f,
                floor((pos.y + dim.y / 2.0f) / 10.0f) * 10.0f);
            Bombe* bombe = new Bombe(positionBombe, Vecteur2D(10, 10),
                                     getTempsExplosion(), getPorteeBombe(), nullptr);
            leMoteur->ajouterEntite(bombe);
            historiquePositions.clear();
            tenterSurvie(bombe, G);
            return;
        }

        fixerDestination(Vecteur2D(
            next.x + (10.0f - dim.x) / 2.0f,
            next.y + (10.0f - dim.y) / 2.0f));
    } else {
        terminerDestination();
    }
}

void IA::calculerDecision() {
    vector<vector<int>> G = construireGrilleMentale();
    if (Bombe* danger = detecterDangerImminent()) {
        if (!destinationEvitement) tenterSurvie(danger, G);
        return;
    }
    if (destinationActive) return;

    JoueurHumain* cible = nullptr;
    const TableauDynamique& toutes = leMoteur->getToutesLesEntites();
    
    for (int i=0; i<toutes.getTaille(); i++) {
        if (JoueurHumain* j = dynamic_cast<JoueurHumain*>(toutes.getElement(i))) {
            if (!j->estDetruit()) { 
                cible = j; 
                break; 
            }
        }
    }

    if (cible) chasserCible(cible, G);
    else terminerDestination();
}
