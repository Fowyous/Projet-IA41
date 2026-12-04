#ifndef CIBLE_H
#define CIBLE_H

#include "Couleur.h"
#include "Forme.h"

class Cible {
public:
    // Une cible MULTICOLORE est le vortex : n'importe quel pion peut l'atteindre (livrets 1999 et 2013).
    Cible(Couleur c, Forme f, bool estLeBut = true)
        : couleur(c), forme(f), but(estLeBut) {}

    // Le vortex : sans couleur (MULTICOLORE), de forme VORTEX.
    static Cible vortex(bool estLeBut = true) { return Cible(Couleur::MULTICOLORE, Forme::VORTEX, estLeBut); }

    Couleur getCouleur() const { return couleur; }
    Forme getForme() const { return forme; }
    bool estBut() const { return but; }
    void setBut(bool active) { but = active; }

    bool estVortex() const { return couleur == Couleur::MULTICOLORE; }

    // Ce pion peut-il gagner sur cette cible ? Le vortex accepte tous les pions.
    bool accepte(Couleur pion) const { return estVortex() || couleur == pion; }

    // Même symbole (couleur et forme), que la cible soit le but du tour ou non.
    bool memeSymbole(const Cible& autre) const { return couleur == autre.couleur && forme == autre.forme; }

    friend bool operator==(const Cible&, const Cible&) = default;

private:
    Couleur couleur;
    Forme forme;
    bool but;  // Vrai si cette cible est l'objectif du tour.
};

#endif
