#ifndef CASE_H
#define CASE_H

#include "Cible.h"
#include "Diagonale.h"
#include "Directions.h"
#include "Pion.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

class Case {
public:
    Case(int colonne = 0, int ligne = 0) : x(colonne), y(ligne) {}

    int getX() const { return x; }
    int getY() const { return y; }
    bool aMur(Directions direction) const { return murs[static_cast<std::size_t>(direction)]; }

    // Les murs de la case en 4 bits : NORD=1, EST=2, SUD=4, OUEST=8 (format des faces et du frontend).
    std::uint8_t getMurs() const {
        std::uint8_t bits = 0;
        for (Directions d : TOUTES_LES_DIRECTIONS) {
            if (aMur(d)) {
                bits = static_cast<std::uint8_t>(bits | (1u << static_cast<unsigned>(d)));
            }
        }
        return bits;
    }

    bool contientPion() const { return pion.has_value(); }
    bool contientCible() const { return cible.has_value(); }
    bool contientDiagonale() const { return diagonale.has_value(); }
    const std::optional<Pion>& getPion() const { return pion; }
    const std::optional<Cible>& getCible() const { return cible; }
    // Barrière diagonale de la case (édition 2013), s'il y en a une.
    const std::optional<Diagonale>& getDiagonale() const { return diagonale; }
    bool cibleAtteinte() const {
        return pion && cible && pion->doitAllerCible(*cible);
    }

    friend bool operator==(const Case&, const Case&) = default;

private:
    friend class Plateaux;  // Le plateau synchronise les murs entre deux cases.
    int x;
    int y;
    std::array<bool, 4> murs{};
    std::optional<Pion> pion;
    std::optional<Cible> cible;
    std::optional<Diagonale> diagonale;
};

#endif
