#include "Verification.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace {

std::size_t indiceDe(Couleur pion) {
    for (std::size_t i = 0; i < COULEURS_PIONS.size(); ++i) {
        if (COULEURS_PIONS[i] == pion) {
            return i;
        }
    }
    return 0;
}

} // namespace

Verdict verifierSolution(const Plateaux& depart, const CiblePlacee& cible, const std::vector<Mouvement>& mouvements,
                         const Regles& regles) {
    Plateaux plateau = depart;
    std::array<std::uint8_t, COULEURS_PIONS.size()> axes{};
    std::optional<Mouvement> precedent; // avec la direction de son arrivée

    // Le pion sur la cible, accepté par elle et ricochet fait s'il est obligatoire.
    const auto reussi = [&] {
        const auto& pion = plateau.getCase(cible.x, cible.y).getPion();
        return pion && cible.cible.accepte(pion->getCouleur()) &&
               (!regles.ricochetObligatoire || axes[indiceDe(pion->getCouleur())] == 3);
    };

    const int nb = static_cast<int>(mouvements.size());
    for (int i = 0; i < nb; ++i) {
        const Mouvement& m = mouvements[static_cast<std::size_t>(i)];
        if (!plateau.trouverPion(m.pion)) {
            return {CodeVerdict::PION_INCONNU, i + 1};
        }
        const std::vector<Segment> segments = plateau.trajet(Pion(m.pion), m.direction);
        if (segments.empty()) {
            return {CodeVerdict::COUP_NUL, i + 1};
        }
        if (!regles.rebondAutorise && precedent && precedent->pion == m.pion &&
            precedent->direction == opposee(m.direction)) {
            return {CodeVerdict::REBOND_INTERDIT, i + 1};
        }
        plateau.deplacer(Pion(m.pion), m.direction);
        precedent = Mouvement{m.pion, segments.back().direction};
        std::uint8_t& a = axes[indiceDe(m.pion)];
        for (const Segment& s : segments) {
            a = static_cast<std::uint8_t>(a | (estVerticale(s.direction) ? 1 : 2));
        }
        if (!regles.coupsExacts && reussi()) {
            return {i + 1 < nb ? CodeVerdict::COUPS_EN_TROP : CodeVerdict::VALIDE, i + 1};
        }
    }
    if (regles.coupsExacts && nb > 0 && reussi()) {
        return {CodeVerdict::VALIDE, nb};
    }
    const auto& pion = plateau.getCase(cible.x, cible.y).getPion();
    if (regles.ricochetObligatoire && pion && cible.cible.accepte(pion->getCouleur())) {
        return {CodeVerdict::SANS_RICOCHET, nb};
    }
    return {CodeVerdict::CIBLE_NON_ATTEINTE, nb};
}
