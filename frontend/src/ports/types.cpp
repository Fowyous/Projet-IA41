#include "ports/types.hpp"

#include <string_view>

namespace rr {

namespace {
constexpr std::string_view lettresCouleurs = "RVBJN"; // ordre de Couleur
constexpr std::string_view lettresDirections = "NESO"; // ordre de Direction
} // namespace

char lettre(Couleur c) { return lettresCouleurs[static_cast<std::size_t>(c)]; }

char lettre(Direction d) { return lettresDirections[static_cast<std::size_t>(d)]; }

std::optional<Couleur> couleurDepuisLettre(char l)
{
    const auto i = lettresCouleurs.find(l);
    if (i == std::string_view::npos)
        return std::nullopt;
    return static_cast<Couleur>(i);
}

std::optional<Direction> directionDepuisLettre(char l)
{
    const auto i = lettresDirections.find(l);
    if (i == std::string_view::npos)
        return std::nullopt;
    return static_cast<Direction>(i);
}

} // namespace rr
