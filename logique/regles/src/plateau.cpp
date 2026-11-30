#include <rr/regles/plateau.hpp>

#include <algorithm>

namespace rr::regles {

namespace {

constexpr std::uint8_t bit(Directions d)
{
    return static_cast<std::uint8_t>(1u << static_cast<unsigned>(d)); // NORD=1, EST=2, SUD=4, OUEST=8
}

constexpr std::size_t indice(Case c)
{
    return static_cast<std::size_t>(c.index());
}

} // namespace

bool Plateau::aMur(Case c, Directions d) const
{
    return (murs_[indice(c)] & bit(d)) != 0;
}

std::optional<Cible> Plateau::cibleEn(Case c) const
{
    const auto trouvee = std::ranges::find(cibles_, c, &Cible::position);
    return trouvee == cibles_.end() ? std::nullopt : std::optional{*trouvee};
}

ConstructeurPlateau& ConstructeurPlateau::ajouterMur(Case c, Directions d)
{
    plateau_.murs_[indice(c)] |= bit(d);
    if (const auto v = c.voisine(d))
        plateau_.murs_[indice(*v)] |= bit(opposee(d));
    return *this;
}

ConstructeurPlateau& ConstructeurPlateau::ajouterCible(const Cible& cible)
{
    plateau_.cibles_.push_back(cible);
    return *this;
}

ConstructeurPlateau& ConstructeurPlateau::ajouterDiagonale(Case c, Diagonale d)
{
    plateau_.diagonales_[indice(c)] = d;
    return *this;
}

Plateau ConstructeurPlateau::construire() const
{
    ConstructeurPlateau complet = *this;
    for (int i = 0; i < Case::TAILLE; ++i) {
        complet.ajouterMur(Case{i, 0}, Directions::NORD);
        complet.ajouterMur(Case{i, Case::TAILLE - 1}, Directions::SUD);
        complet.ajouterMur(Case{0, i}, Directions::OUEST);
        complet.ajouterMur(Case{Case::TAILLE - 1, i}, Directions::EST);
    }
    // Bloc central fermé de tous côtés (la pose des deux côtés le ferme aussi vu de l'extérieur).
    for (const Case c : {Case{7, 7}, Case{8, 7}, Case{7, 8}, Case{8, 8}})
        for (const Directions d : {Directions::NORD, Directions::EST, Directions::SUD, Directions::OUEST})
            complet.ajouterMur(c, d);
    return complet.plateau_;
}

} // namespace rr::regles
