#include "Application.h"

// Point d'entrée de l'application graphique principale (SDL)
int main(int argc, char** argv) {
    (void)argc; 
    (void)argv;

    Application bomberparty;
    bomberparty.executer();

    return 0;
}