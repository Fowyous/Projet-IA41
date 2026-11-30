#pragma once
// Une face de quart de plateau, telle que son fichier la décrit (donnees/faces/*.json, sources dans
// donnees/faces/SOURCES.md) : 8 × 8 cases en coordonnées locales de 0 à 7, coin central en (7,7).
// Rien n'est ajouté ni corrigé ici ; l'assemblage en plateau 16 × 16 est fait par assembler().

#include <rr/regles/case.hpp>
#include <rr/regles/cible.hpp>
#include <rr/regles/couleur.hpp>
#include <rr/regles/diagonale.hpp>
#include <rr/regles/directions.hpp>
#include <rr/regles/edition.hpp>

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace rr::donnees {

// Une barrière diagonale de la face, en coordonnées locales.
struct DiagonaleFace {
    regles::Case position;
    regles::Diagonale diagonale;
    friend bool operator==(const DiagonaleFace&, const DiagonaleFace&) = default;
};

struct Face {
    static constexpr int TAILLE = 8;

    std::string id;                          // « 1A » à « 4D » : quart (1 à 4) puis côté (A à D)
    std::vector<regles::Edition> editions;   // A et B : 1999 ; C et D : 2013 (les A et B y servent aussi)
    regles::Couleur marque = regles::Couleur::ROUGE; // couleur du quart : 4 marques différentes par plateau
    std::array<std::uint8_t, TAILLE * TAILLE> murs{};  // index y*8+x ; NORD=1, EST=2, SUD=4, OUEST=8
    std::vector<regles::Cible> cibles;       // dans l'ordre du fichier, positions locales
    std::vector<DiagonaleFace> diagonales;   // faces D seulement

    bool aMur(int x, int y, regles::Directions d) const;

    friend bool operator==(const Face&, const Face&) = default;
};

// Les 16 faces livrées, rangées par quart puis par côté : 1A, 1B, 1C, 1D, 2A, … 4D.
const std::vector<Face>& facesLivrees();

// Empreinte FNV-1a 64 bits de faces, dans l'ordre donné : identique à celle de l'ancien moteur
// (empreinteFaces de rr::partie), d'où la preuve que nos tables reproduisent fidèlement les fichiers.
std::uint64_t empreinteFaces(std::span<const Face> faces);

} // namespace rr::donnees
