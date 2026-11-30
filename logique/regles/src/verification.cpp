#include <rr/regles/verification.hpp>

#include <rr/regles/deplacement.hpp>
#include <rr/regles/rule_engine.hpp>

#include <array>
#include <cstddef>
#include <optional>
#include <vector>

namespace rr::regles {

namespace {

// Un pion accepté par la cible se trouve-t-il dessus ?
bool cibleOccupeeParUnPionAccepte(const Etat& etat, const Cible& cible)
{
    const auto occupant = etat.pionEn(cible.position());
    return occupant && cible.accepte(*occupant);
}

} // namespace

Verdict verifier(const Plateau& plateau, const Etat& etatDepart, const Cible& cible, std::span<const Coup> coups,
                 const Regles& regles)
{
    static const RuleEngine moteur = RuleEngine::standard();

    // Ricochet suivi pion par pion : au moins un déplacement vertical et un horizontal.
    std::array<bool, Etat::MAX_PIONS> vertical{};
    std::array<bool, Etat::MAX_PIONS> horizontal{};

    Etat etat = etatDepart;
    std::optional<Coup> dernier; // coup précédent, avec la direction de son arrivée
    const int nbCoups = static_cast<int>(coups.size());
    for (int i = 0; i < nbCoups; ++i) {
        const Coup coup = coups[static_cast<std::size_t>(i)];
        if (const auto code = moteur.refus(ContexteCoup{plateau, etat, regles, dernier, coup}))
            return Verdict{*code, i + 1};

        const std::vector<Segment> segments = trajet(plateau, etat, coup);
        etat = etat.deplace(coup.pion, segments.back().arrivee);
        dernier = Coup{coup.pion, segments.back().direction};

        const auto p = static_cast<std::size_t>(coup.pion);
        for (const Segment& s : segments) // les axes de tous les segments : une déviation compte (B10)
            (estVerticale(s.direction) ? vertical : horizontal)[p] = true;
        const bool ricochetFait = vertical[p] && horizontal[p];

        if (!regles.coupsExacts && cible.accepte(coup.pion) && etat.position(coup.pion) == cible.position() &&
            (ricochetFait || !regles.ricochetObligatoire))
            return Verdict{i + 1 < nbCoups ? CodeVerdict::COUPS_EN_TROP : CodeVerdict::VALIDE, i + 1};
    }
    // 2013, exactement N coups (B11) : arriver plus tôt n'est pas une faute ; seul compte l'état après le dernier coup.
    if (regles.coupsExacts && nbCoups > 0) {
        const auto occupant = etat.pionEn(cible.position());
        const auto p = occupant ? static_cast<std::size_t>(*occupant) : 0;
        if (occupant && cible.accepte(*occupant) &&
            ((vertical[p] && horizontal[p]) || !regles.ricochetObligatoire))
            return Verdict{CodeVerdict::VALIDE, nbCoups};
    }
    if (regles.ricochetObligatoire && cibleOccupeeParUnPionAccepte(etat, cible))
        return Verdict{CodeVerdict::SANS_RICOCHET, nbCoups};
    return Verdict{CodeVerdict::CIBLE_NON_ATTEINTE, nbCoups};
}

} // namespace rr::regles
