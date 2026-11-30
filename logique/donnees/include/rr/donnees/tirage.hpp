#pragma once
// Tirage d'une position (Atelier, nouvelle partie) avec un aléa portable : une même graine donne la même position
// avec tous les compilateurs (g++, MinGW, MSVC).

#include <rr/donnees/notation.hpp>
#include <rr/regles/edition.hpp>

#include <cstddef>
#include <cstdint>
#include <random>
#include <ranges>
#include <utility>

namespace rr::donnees {

// mt19937_64 est fixé bit à bit par la norme, mais les distributions de <random> ne le sont pas : on écrit donc
// nos propres tirages (porté de l'ancien moteur). L'état est copiable et comparable.
class Alea {
public:
    explicit Alea(std::uint64_t graine) : moteur_(graine) {}

    std::uint64_t suivant() { return moteur_(); }

    // Entier uniforme dans [min, max] (min <= max), par rejet : pas de biais de modulo.
    int entier(int min, int max);

    // Mélange de Fisher-Yates, de la fin vers le début.
    template <std::ranges::random_access_range R>
    void melanger(R&& r)
    {
        const auto n = static_cast<int>(std::ranges::size(r));
        for (int i = n - 1; i > 0; --i) {
            const int j = entier(0, i);
            using std::swap;
            swap(r[static_cast<std::size_t>(i)], r[static_cast<std::size_t>(j)]);
        }
    }

    friend bool operator==(const Alea&, const Alea&) = default;

private:
    std::mt19937_64 moteur_;
};

// Tirages dans un ordre fixe : ordre des quarts sur les places (mélange), puis la face de chaque quart parmi celles
// de l'édition, puis les pions dans l'ordre des couleurs sur des cases libres (hors bloc central et barrières ;
// en 2013, aussi hors des cibles, livret 2013), puis la cible parmi les 17 du plateau.
PositionPosee tirerPosition(regles::Edition edition, Alea& alea);

// La position (notation) d'une position posée.
Position versPosition(const PositionPosee& posee);

} // namespace rr::donnees
