#pragma once
// La position des pions : petite (6 octets) et copiable, car l'IA en copie beaucoup. Un pion est désigné
// par sa couleur (un seul par couleur, comme dans le code de l'équipe) ; ordre ROUGE, VERT, BLEU, JAUNE, (NOIR).
// La cohérence (deux pions sur une case, pion dans le bloc central) est contrôlée à la frontière.

#include <rr/regles/case.hpp>
#include <rr/regles/couleur.hpp>

#include <array>
#include <cassert>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace rr::regles {

// Un pion et sa case (vue de l'Etat pour les appelants : frontend, IA).
struct Pion {
    Couleur couleur;
    Case position;
    friend constexpr bool operator==(const Pion&, const Pion&) = default;
};

class Etat {
public:
    static constexpr int MAX_PIONS = 5;

    // 4 ou 5 positions, dans l'ordre des couleurs.
    constexpr explicit Etat(std::span<const Case> positions) : nb_(static_cast<std::uint8_t>(positions.size()))
    {
        assert(positions.size() == 4 || positions.size() == 5);
        for (std::size_t i = 0; i < positions.size(); ++i)
            positions_[i] = positions[i];
    }

    constexpr int nbPions() const { return nb_; }

    constexpr Case position(Couleur pion) const
    {
        assert(static_cast<int>(pion) < nb_);
        return positions_[static_cast<std::size_t>(pion)];
    }

    // Le pion posé sur cette case, s'il y en a un.
    constexpr std::optional<Couleur> pionEn(Case c) const
    {
        for (int i = 0; i < nb_; ++i)
            if (positions_[static_cast<std::size_t>(i)] == c)
                return static_cast<Couleur>(i);
        return std::nullopt;
    }

    std::vector<Pion> pions() const
    {
        std::vector<Pion> r;
        for (int i = 0; i < nb_; ++i)
            r.push_back(Pion{static_cast<Couleur>(i), positions_[static_cast<std::size_t>(i)]});
        return r;
    }

    // Le même état, ce pion posé sur cette case.
    constexpr Etat deplace(Couleur pion, Case c) const
    {
        Etat e = *this;
        e.positions_[static_cast<std::size_t>(pion)] = c;
        return e;
    }

    // Les cases inutilisées valent toujours (0,0) : la comparaison membre à membre est exacte.
    friend constexpr bool operator==(const Etat&, const Etat&) = default;

private:
    std::array<Case, MAX_PIONS> positions_{Case{0, 0}, Case{0, 0}, Case{0, 0}, Case{0, 0}, Case{0, 0}};
    std::uint8_t nb_;
};

} // namespace rr::regles
