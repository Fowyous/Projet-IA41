#ifndef FORME_H
#define FORME_H

// Les symboles des cibles. Les faces du jeu (16 cibles colorées et le vortex) utilisent CERCLE, TRIANGLE, CARRE,
// HEXAGONE et VORTEX ; CROIX et LUNE, du premier modèle, restent disponibles mais aucune face livrée ne les porte.
enum class Forme {
    CROIX,
    TRIANGLE,
    LUNE,
    CERCLE,
    CARRE,
    HEXAGONE,
    VORTEX
};

#endif
