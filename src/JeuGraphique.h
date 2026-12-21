/**
 * @file JeuGraphique.h
 * @brief Déclaration de la classe JeuGraphique, la Vue principale utilisant SDL2.
 */

#ifndef JEU_GRAPHIQUE_H
#define JEU_GRAPHIQUE_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_mixer.h>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "Jeu.h"
#include "Configuration.h"
#include "Evenement.h"
#include "Menu.h"

// Prédéclarations pour éviter les inclusions circulaires
class Bombe;
class MoteurJeu;
class JoueurHumain;
class Obstacle;
class Bonus;
class IA;
class Personnage;

/**
 * @class JeuGraphique
 * @brief Moteur de rendu graphique et sonore de l'application.
 * * Cette classe encapsule toutes les bibliothèques SDL2 (Vidéo, Image, TTF, Mixer).
 * Elle lit l'état du Modèle (Jeu) et le dessine à l'écran frame par frame.
 */
class JeuGraphique {
private:
    SDL_Window* window = nullptr;         ///< Fenêtre principale du système d'exploitation.
    SDL_Renderer* renderer = nullptr;     ///< Moteur de rendu matériel (carte graphique).
    TTF_Font* police = nullptr;           ///< Police de caractères principale pour le texte.
    TTF_Font* policeCompteARebours = nullptr;
    
    Mix_Music* musiqueMenu = nullptr;     ///< Piste audio de fond pour les menus.
    Mix_Music* musiqueJeu = nullptr;      ///< Piste audio de fond pour la partie en cours.
    Mix_Chunk* sonClic = nullptr;         ///< Effet sonore pour les boutons du menu.
    Mix_Chunk* sonVictoire = nullptr;     ///< Effet sonore de fin de partie (Victoire).
    Mix_Chunk* sonDefaite = nullptr;      ///< Effet sonore de fin de partie (Game Over).
    Mix_Chunk* sonAchat = nullptr;        ///< Effet sonore lors d'un achat en boutique.
    Mix_Chunk* sonExplosion = nullptr;    ///< Effet sonore lors de l'explosion d'une bombe.

    int etatAudioActuel = -1;        ///< Mémorise quel type de musique est en cours de lecture.
    Uint32 debutTremblement = 0;
    Uint32 finTremblement = 0;
    int intensiteTremblement = 0;
    int decalageCameraX = 0;
    int decalageCameraY = 0;
    struct ParticuleCaisse {
        float x;
        float y;
        float vitesseX;
        float vitesseY;
        float age;
        Uint8 rouge;
        Uint8 vert;
        Uint8 bleu;
    };
    std::vector<ParticuleCaisse> particulesCaisses;
    std::set<std::pair<int, int>> caissesConnues;
    Uint32 derniereMiseAJourParticules = 0;
    bool caissesConnuesInitialisees = false;
    bool sdlInitialise = false;
    bool imageInitialise = false;
    bool ttfInitialise = false;
    bool audioInitialise = false;
    std::map<std::string, SDL_Texture*> textures; ///< Dictionnaire associant un nom ("mur", "joueur") à son image chargée.

    /**
     * @brief Charge une image depuis le disque dur vers la carte graphique.
     * @param c Chemin relatif du fichier image (ex: "data/image.png").
     * @return Pointeur vers la texture SDL, ou nullptr en cas d'échec.
     */
    SDL_Texture* chargerImage(const char* c);
    
    std::string themeCharge;    ///< Nom du thème visuel actuellement en mémoire (ex: "neige").

    // Outils de dessin de base
    void dessinerTexte(const char* txt, int x, int y, SDL_Color c);
    void dessinerTexteCompteCentre(const char* txt, int centreX, int centreY,
                                   SDL_Color couleur);
    void dessinerSprite(SDL_Texture* tex, int x, int y, int w, int h, Uint8 r, Uint8 g, Uint8 b);

    // --- NOUVEAUX : OUTILS D'ANIMATION (Sprite Sheets) ---
    /**
     * @brief Calcule l'index de l'image (frame) à afficher selon le temps écoulé.
     * @param nbFrames Nombre total d'images dans l'animation.
     * @param vitesse Vitesse de défilement.
     * @return L'index de la frame actuelle (ex: 0, 1, 2, 3).
     */
    int getAnimationFrame(int nbFrames, float vitesse);
    void dessinerSpriteAnime(SDL_Texture* tex, int x, int y, int w, int h, int colonnes, int lignes, int frameX, int frameY);
    void dessinerSpritePersonnageAnime(SDL_Texture* tex, const Personnage& personnage,
                                       int x, int y, int w, int h, int colonnes,
                                       int lignes, int frameX, int frameY);
    void declencherTremblement(int intensite);
    void actualiserTremblement(int etatJeu);
    void actualiserParticulesCaisses(const Jeu& jeu, int etatJeu);
    void dessinerParticulesCaisses();

    // Les sous-fonctions d'affichage passif
    void dessinerLeMenu(const Jeu& jeu);
    void dessinerEngrenage(const Bouton& bouton);
    void dessinerSliderVolume(int x, int volume, bool survole);
    void dessinerLeJeu(const Jeu& jeu);
    void dessinerExplosion(Bombe* b, const MoteurJeu& m, SDL_Texture* texExplo);
    
    // --- SOUS-FONCTIONS DE DESSIN ---
    void dessinerUnObstacle(Obstacle* o, int px, int py);
    void dessinerUnBonus(Bonus* b, int px, int py);
    void dessinerUneBombe(Bombe* b, const Jeu& jeu, int px, int py);
    void dessinerUnJoueur(JoueurHumain* jh, const Jeu& jeu, int& idHUD, int px, int py);

    // L'interface réservée aux Joueurs
    void dessinerHUD(JoueurHumain* j, int offsetX, int id, int credits);

public:
    /**
     * @brief Constructeur initialisant SDL2, la fenêtre, le son et les textures de base.
     */
    JeuGraphique();

    /**
     * @brief Destructeur libérant toute la mémoire graphique et audio (SDL_Quit).
     */
    ~JeuGraphique();

    /**
     * @brief Nettoie l'écran (peint le fond d'une couleur unie).
     */
    void effacer();

    /**
     * @brief Envoie le buffer de dessin à l'écran physique.
     */
    void afficher();

    /**
     * @brief Méthode principale orchestrant tout l'affichage (Menu ou Jeu) selon l'état.
     * @param jeu Référence constante vers le Modèle.
     */
    void dessiner(const Jeu& jeu);

    /**
     * @brief Décharge l'ancien thème visuel et charge les images du nouveau.
     * @param nomTheme Nom du thème (ex: "desert", "medieval").
     */
    void chargerTheme(std::string nomTheme);
    void appliquerConfiguration(const Configuration& configuration);
    bool estInitialise() const { return renderer != nullptr; }

    /**
     * @brief Lance le son de clic (Bouton d'interface).
     */
    void jouerSonClic();

    /**
     * @brief Lance le son de caisse enregistreuse (Boutique).
     */
    void jouerSonAchat();

    /**
     * @brief Lance le son d'explosion (Bombe).
     */
    void jouerSonExplosion();
    
};

#endif