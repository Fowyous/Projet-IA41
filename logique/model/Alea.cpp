#include "Alea.h"

#include <cassert>

int Alea::entier(int min, int max) {
    assert(min <= max);
    const std::uint64_t etendue = static_cast<std::uint64_t>(static_cast<std::int64_t>(max) - min) + 1;
    // 2^64 mod etendue : les tirages sous ce seuil donneraient un biais, on les rejette.
    const std::uint64_t seuil = (0 - etendue) % etendue;
    std::uint64_t x = suivant();
    while (x < seuil) {
        x = suivant();
    }
    return static_cast<int>(static_cast<std::int64_t>(min) + static_cast<std::int64_t>(x % etendue));
}
