#include "catalog.h"

/* Fictional entries: no files or distribution rights are implied. */
const char *const categories[] = {
    "Jogos Homebrew", "Demos", "Aplicativos", "Emuladores autorizados",
    "Ferramentas", "Novidades", "Favoritos", "Biblioteca"
};
const int category_count = sizeof(categories) / sizeof(categories[0]);
const CatalogItem items[] = {
    {"Aventura Nexus", "Exemplo fictício de jogo independente.", "Nexus PSP", "demo", 0},
    {"Horizonte Azul", "Exemplo fictício de uma demonstração.", "Nexus PSP", "demo", 1},
    {"Organizador PSP", "Exemplo fictício de aplicativo.", "Nexus PSP", "demo", 2},
    {"Emulador Exemplo", "Exemplo fictício; nenhum arquivo incluído.", "Nexus PSP", "demo", 3},
    {"Ferramenta Exemplo", "Exemplo fictício de ferramenta.", "Nexus PSP", "demo", 4}
};
const int item_count = sizeof(items) / sizeof(items[0]);
