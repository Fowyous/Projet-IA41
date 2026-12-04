#ifndef ALEA_H
#define ALEA_H

#include <cstddef>
#include <cstdint>
#include <random>
#include <utility>

/**
 * @brief Tirages au hasard reproductibles : une même graine donne les mêmes tirages avec tous les compilateurs
 * (g++, MinGW, MSVC). mt19937_64 est fixé bit à bit par la norme, mais les distributions de <random> ne le sont
 * pas : les tirages sont donc écrits ici.
 */
class Alea {
public:
    explicit Alea(std::uint64_t graine = std::random_device{}()) : moteur(graine) {}

    std::uint64_t suivant() { return moteur(); }

    // Entier uniforme dans [min, max] (min <= max), par rejet : pas de biais de modulo.
    int entier(int min, int max);

    // Mélange de Fisher-Yates, de la fin vers le début.
    template <class Conteneur>
    void melanger(Conteneur& c) {
        for (int i = static_cast<int>(c.size()) - 1; i > 0; --i) {
            const int j = entier(0, i);
            using std::swap;
            swap(c[static_cast<std::size_t>(i)], c[static_cast<std::size_t>(j)]);
        }
    }

    friend bool operator==(const Alea&, const Alea&) = default;

private:
    std::mt19937_64 moteur;
};

#endif
