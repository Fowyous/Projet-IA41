#pragma once
// Une case du plateau 16 × 16 : x de 0 à 15 (gauche → droite, repères A à P), y de 0 à 15 (haut → bas,
// repères 1 à 16). Repère de l'équipe et du frontend : (0, 0) en haut à gauche, NORD = y − 1.
// Une simple coordonnée sur un octet : les murs vivent dans le Plateau, les robots dans l'Etat.

#include <rr/regles/directions.hpp>

#include <cassert>
#include <cstdint>
#include <optional>

namespace rr::regles {

class Case {
public:
    static constexpr int TAILLE = 16;

    // Coordonnées supposées valides (assert en Debug) : les données extérieures sont contrôlées
    // avec estValide à la frontière (lecture d'une notation, placement par l'utilisateur).
    constexpr Case(int x, int y) : index_(static_cast<std::uint8_t>(y * TAILLE + x))
    {
        assert(estValide(x, y));
    }

    static constexpr bool estValide(int x, int y) { return x >= 0 && x < TAILLE && y >= 0 && y < TAILLE; }

    static constexpr Case depuisIndex(int index)
    {
        assert(index >= 0 && index < TAILLE * TAILLE);
        return Case{index % TAILLE, index / TAILLE};
    }

    constexpr int x() const { return index_ % TAILLE; }
    constexpr int y() const { return index_ / TAILLE; }
    constexpr int index() const { return index_; }

    // Case voisine dans une direction, ou rien si l'on sort du plateau.
    constexpr std::optional<Case> voisine(Directions d) const
    {
        switch (d) {
        case Directions::NORD: return y() > 0 ? std::optional{Case{x(), y() - 1}} : std::nullopt;
        case Directions::SUD: return y() < TAILLE - 1 ? std::optional{Case{x(), y() + 1}} : std::nullopt;
        case Directions::EST: return x() < TAILLE - 1 ? std::optional{Case{x() + 1, y()}} : std::nullopt;
        case Directions::OUEST: return x() > 0 ? std::optional{Case{x() - 1, y()}} : std::nullopt;
        }
        return std::nullopt; // inatteignable
    }

    friend constexpr bool operator==(Case, Case) = default;

private:
    std::uint8_t index_;
};

} // namespace rr::regles
