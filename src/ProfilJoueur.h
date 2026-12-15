/**
 * @file ProfilJoueur.h
 * @brief Déclaration de la classe ProfilJoueur gérant les sauvegardes, la boutique et l'inventaire.
 */

#ifndef PROFILJOUEUR_H
#define PROFILJOUEUR_H

#include <string>

/**
 * @class ProfilJoueur
 * @brief Gestionnaire des données persistantes des joueurs.
 * * Garde en mémoire les crédits (monnaie), les éléments achetés (skins, bombes) 
 * et gère la lecture/écriture de ces données dans des fichiers de sauvegarde.
 */
class ProfilJoueur {
private:
    std::string cheminFichier;  ///< Chemin du fichier de sauvegarde actuel.
    int creditsJ1;              ///< Monnaie virtuelle du Joueur 1.
    int creditsJ2;              ///< Monnaie virtuelle du Joueur 2.

    // --- LE VESTIAIRE (Ce qu'on porte actuellement) ---
    int skinEquipeJ1, skinEquipeJ2;     ///< ID du skin actif pour chaque joueur.
    int bombeEquipeJ1, bombeEquipeJ2;   ///< ID du skin de bombe actif pour chaque joueur.
    int exploEquipeJ1, exploEquipeJ2;   ///< ID de l'effet d'explosion actif pour chaque joueur.

    // --- L'INVENTAIRE (Ce qu'on possède pour toujours) ---
    bool skinsPossedesJ1[6], skinsPossedesJ2[6];        ///< Tableau des skins débloqués (true/false).
    bool bombesPossedesJ1[12], bombesPossedesJ2[12];    ///< Tableau des bombes débloquées.
    bool explosPossedesJ1[12], explosPossedesJ2[12];    ///< Tableau des explosions débloquées.

    int idSauvegardeActuelle;   ///< Numéro du slot de sauvegarde en cours d'utilisation (1, 2 ou 3).

public:
    /**
     * @brief Constructeur par défaut. Initialise un profil vide ou lit la sauvegarde.
     */
    ProfilJoueur();

    /**
     * @brief Lit le fichier texte associé au slot actuel et remplit les variables.
     */
    void charger();

    /**
     * @brief Écrit l'état actuel de l'inventaire et des crédits dans le fichier de sauvegarde.
     */
    void sauvegarder() const;

    int getCreditsJ1() const;
    int getCreditsJ2() const;

    /**
     * @brief Ajoute de la monnaie à un joueur (généralement en fin de partie).
     * @param joueur ID du joueur (1 ou 2).
     * @param montant Somme à ajouter.
     */
    void ajouterCredits(int joueur, int montant);

    /**
     * @brief Tente de déduire de la monnaie pour un achat en boutique.
     * @param joueur ID du joueur (1 ou 2).
     * @param montant Somme à retirer.
     * @return true si le joueur avait assez de crédits, false sinon.
     */
    bool depenserCredits(int joueur, int montant);

    // --- ACCESSEURS POUR LES SKINS (PERSONNAGES) ---
    int getSkinEquipe(int joueur) const;
    void setSkinEquipe(int joueur, int id);
    bool possedeSkin(int joueur, int id) const;
    void debloquerSkin(int joueur, int id);

    // --- ACCESSEURS POUR LES BOMBES ---
    int getBombeEquipe(int joueur) const;
    void setBombeEquipe(int joueur, int id);
    bool possedeBombe(int joueur, int id) const;
    void debloquerBombe(int joueur, int id);

    // --- ACCESSEURS POUR LES EXPLOSIONS ---
    int getExploEquipe(int joueur) const;
    void setExploEquipe(int joueur, int id);
    bool possedeExplo(int joueur, int id) const;
    void debloquerExplo(int joueur, int id);

    int getIdSauvegarde() const { return idSauvegardeActuelle; }
    
    /**
     * @brief Vérifie si un fichier de sauvegarde existe pour un slot donné.
     * @param slot Numéro du slot (1, 2 ou 3).
     * @return true si le fichier est présent sur le disque dur.
     */
    bool sauvegardeExiste(int slot) const;

    /**
     * @brief Change de slot actif et charge ses données.
     * @param slot Le numéro du slot à charger.
     */
    void chargerSauvegarde(int slot);

    /**
     * @brief Écrase un slot avec un profil vierge (nouvelle partie).
     * @param slot Le numéro du slot à réinitialiser.
     */
    void creerNouvelleSauvegarde(int slot);

    /**
     * @brief Déclenche l'enregistrement immédiat sur le disque dur.
     */
    void sauvegarderEtatActuel() const;
};

#endif