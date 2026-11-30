#pragma once
// Le plateau 16 × 16 : murs, bloc central, cibles et barrières diagonales. Immuable une fois construit
// (par ConstructeurPlateau) ; les robots n'y sont pas (voir Etat), pour que l'IA copie peu.

#include <rr/regles/case.hpp>
#include <rr/regles/cible.hpp>
#include <rr/regles/diagonale.hpp>
#include <rr/regles/directions.hpp>

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace rr::regles {

class Plateau {
public:
    bool aMur(Case c, Directions d) const;

    // Les murs d'une case en 4 bits : NORD=1, EST=2, SUD=4, OUEST=8 (format du frontend).
    std::uint8_t murs(Case c) const { return murs_[static_cast<std::size_t>(c.index())]; }

    // Les 4 cases centrales (7,7), (8,7), (7,8), (8,8) : infranchissables, jamais occupées.
    static constexpr bool estBlocCentral(Case c) { return (c.x() == 7 || c.x() == 8) && (c.y() == 7 || c.y() == 8); }

    // Dans l'ordre d'ajout ; valable tant que le plateau existe.
    std::span<const Cible> cibles() const { return cibles_; }
    std::optional<Cible> cibleEn(Case c) const;

    // Barrière diagonale de la case, s'il y en a une (édition 2013).
    std::optional<Diagonale> diagonale(Case c) const { return diagonales_[static_cast<std::size_t>(c.index())]; }

    // Mêmes murs, mêmes diagonales et mêmes cibles, dans le même ordre.
    friend bool operator==(const Plateau&, const Plateau&) = default;

private:
    friend class ConstructeurPlateau;
    Plateau() = default;

    std::array<std::uint8_t, Case::TAILLE * Case::TAILLE> murs_{};
    std::vector<Cible> cibles_;
    std::array<std::optional<Diagonale>, Case::TAILLE * Case::TAILLE> diagonales_{};
};

// Pose les murs (des deux côtés en un seul appel, idée reprise de Plateaux::ajouterMur de l'équipe), les
// cibles et les diagonales ; construire() ajoute les murs du bord et ferme le bloc central.
class ConstructeurPlateau {
public:
    ConstructeurPlateau& ajouterMur(Case c, Directions d);
    ConstructeurPlateau& ajouterCible(const Cible& cible);
    ConstructeurPlateau& ajouterDiagonale(Case c, Diagonale d);
    Plateau construire() const;

private:
    Plateau plateau_;
};

} // namespace rr::regles
