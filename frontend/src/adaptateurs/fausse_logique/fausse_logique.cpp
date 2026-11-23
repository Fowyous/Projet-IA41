#include "adaptateurs/fausse_logique/fausse_logique.hpp"

#include <algorithm>

namespace rr {

namespace {

// Fait glisser le robot dans etat ; nullopt si le robot est absent ou ne bouge pas.
std::optional<Deplacement> glisser(EtatPartie& etat, Coup coup)
{
    static constexpr int dc[] = {0, 1, 0, -1};
    static constexpr int dl[] = {-1, 0, 1, 0};
    static constexpr std::uint8_t bit[] = {mur::Nord, mur::Est, mur::Sud, mur::Ouest};

    auto robot = std::ranges::find(etat.robots, coup.robot, &Robot::couleur);
    if (robot == etat.robots.end())
        return std::nullopt;

    const int d = static_cast<int>(coup.direction);
    Case p = robot->position;
    while (!(etat.plateau.murs[p.ligne * 16 + p.colonne] & bit[d])) {
        const Case suivante{p.colonne + dc[d], p.ligne + dl[d]};
        if (std::ranges::find(etat.robots, suivante, &Robot::position) != etat.robots.end())
            break;
        p = suivante;
    }
    if (p == robot->position)
        return std::nullopt;

    Deplacement dep{coup.robot, coup.direction, robot->position, p};
    robot->position = p;
    return dep;
}

} // namespace

FausseLogique::FausseLogique(EtatPartie depart) : depart_(std::move(depart)), etat_(depart_) {}

std::optional<Deplacement> FausseLogique::deplacer(Coup coup)
{
    if (atteinte_)
        return std::nullopt;
    auto dep = glisser(etat_, coup);
    if (dep && dep->robot == etat_.cible.couleur && dep->arrivee == etat_.cible.position)
        atteinte_ = true;
    return dep;
}

std::vector<Deplacement> FausseLogique::simuler(const std::vector<Coup>& coups) const
{
    EtatPartie copie = depart_;
    std::vector<Deplacement> resultat;
    for (const Coup& c : coups) {
        auto dep = glisser(copie, c);
        if (!dep)
            break;
        resultat.push_back(*dep);
    }
    return resultat;
}

void FausseLogique::recommencer()
{
    etat_ = depart_;
    atteinte_ = false;
}

} // namespace rr
