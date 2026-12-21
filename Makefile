# Compilateur et options
CXX = g++

UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
    EXTRA_INC = -I/opt/homebrew/include
endif

CXXFLAGS = -Wall -Wextra -std=c++17 -g $(shell sdl2-config --cflags) $(EXTRA_INC)
LDFLAGS = $(shell sdl2-config --libs) -lSDL2_image -lSDL2_ttf -lSDL2_mixer

# Dossiers
SRC_DIR = src
OBJ_DIR = obj
BIN_DIR = bin

# Liste des fichiers communs
FILES_COMMUN = Bombe.cpp Bonus.cpp Configuration.cpp Entite.cpp Evenement.cpp IA.cpp Jeu.cpp Records.cpp \
               JoueurHumain.cpp MoteurJeu.cpp Obstacle.cpp Personnage.cpp \
               Rectangle.cpp TableauDynamique.cpp Vecteur2D.cpp Menu.cpp \
               ProfilJoueur.cpp

# Fichiers spécifiques au mode graphique
FILES_GRAPH = Application.cpp JeuGraphique.cpp main_sdl.cpp

# Fichiers spécifiques au mode texte
FILES_TXT = main_txt.cpp winTxt.cpp txtJeu.cpp

# Transformation des .cpp en .o (avec le préfixe du dossier obj)
OBJS_COMMUN = $(addprefix $(OBJ_DIR)/, $(FILES_COMMUN:.cpp=.o))
OBJS_GRAPH  = $(addprefix $(OBJ_DIR)/, $(FILES_GRAPH:.cpp=.o))
OBJS_TXT    = $(addprefix $(OBJ_DIR)/, $(FILES_TXT:.cpp=.o))

# Cibles principales
all: $(BIN_DIR)/bomberparty $(BIN_DIR)/bomberparty_txt

test: $(BIN_DIR)/bomberparty_test
	./$(BIN_DIR)/bomberparty_test

# Règle pour l'exécutable Graphique (SDL)
$(BIN_DIR)/bomberparty: $(OBJS_COMMUN) $(OBJS_GRAPH)
	@mkdir -p $(BIN_DIR)
	$(CXX) $(OBJS_COMMUN) $(OBJS_GRAPH) -o $@ $(LDFLAGS)

# Règle pour l'exécutable de tests
$(BIN_DIR)/bomberparty_test: $(SRC_DIR)/main_test.cpp $(OBJS_COMMUN)
	@mkdir -p $(BIN_DIR)
	$(CXX) $(CXXFLAGS) $(SRC_DIR)/main_test.cpp $(OBJS_COMMUN) -o $@

# Règle pour l'exécutable Texte
$(BIN_DIR)/bomberparty_txt: $(OBJS_COMMUN) $(OBJS_TXT)
	@mkdir -p $(BIN_DIR)
	$(CXX) $(OBJS_COMMUN) $(OBJS_TXT) -o $@

# Règle générique pour compiler les .o à partir des .cpp
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(OBJ_DIR)
	$(CXX) -c $< -o $@ $(CXXFLAGS)

# Nettoyage complet
clean:
	rm -rf $(OBJ_DIR)
	rm -f $(BIN_DIR)/bomberparty $(BIN_DIR)/bomberparty_txt $(BIN_DIR)/bomberparty_test

# Nettoyage des exécutables racines si ils existent encore
veryclean: clean
	rm -f bomberparty bomberparty_txt

.PHONY: all test clean veryclean