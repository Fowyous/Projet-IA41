#pragma once
// Un symbole posé sur une case : coloré (4 couleurs × 4 formes = 16) ou vortex (sans couleur), 17 en tout.
// La cible de la manche n'est pas marquée ici (le drapeau « but » de l'équipe) : c'est la manche qui la tient.

#include <rr/regles/case.hpp>
#include <rr/regles/couleur.hpp>

#include <cassert>
#include <cstdint>
#include <optional>

namespace rr::regles {

enum class Forme : std::uint8_t { CERCLE, TRIANGLE, CARRE, HEXAGONE, VORTEX };

class Cible {
public:
    // coloree() refuse la forme VORTEX (assert en Debug) ; les données extérieures sont contrôlées à la frontière.
    static constexpr Cible coloree(Couleur couleur, Forme forme, Case position)
    {
        assert(forme != Forme::VORTEX);
        return Cible{forme, couleur, position};
    }
    static constexpr Cible vortex(Case position) { return Cible{Forme::VORTEX, std::nullopt, position}; }

    constexpr Forme forme() const { return forme_; }
    constexpr std::optional<Couleur> couleur() const { return couleur_; }
    constexpr Case position() const { return position_; }
    constexpr bool estVortex() const { return !couleur_.has_value(); }

    // Le robot de cette couleur peut-il gagner sur cette cible ? Vortex : n'importe lequel (livrets 1999 et 2013).
    constexpr bool accepte(Couleur robot) const { return estVortex() || *couleur_ == robot; }

    // Même symbole (couleur et forme), où qu'il soit : sert à reconnaître une cible d'un plateau à l'autre.
    constexpr bool memeSymbole(const Cible& autre) const { return forme_ == autre.forme_ && couleur_ == autre.couleur_; }

    friend constexpr bool operator==(const Cible&, const Cible&) = default;

private:
    constexpr Cible(Forme forme, std::optional<Couleur> couleur, Case position)
        : forme_(forme), couleur_(couleur), position_(position)
    {
    }

    Forme forme_;
    std::optional<Couleur> couleur_;
    Case position_;
};

} // namespace rr::regles
