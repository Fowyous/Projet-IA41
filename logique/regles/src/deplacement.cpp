#include <rr/regles/deplacement.hpp>

namespace rr::regles {

namespace {

constexpr Directions DIRECTIONS[] = {Directions::NORD, Directions::EST, Directions::SUD, Directions::OUEST};

// Un autre pion que celui qui bouge : sa propre case de départ ne l'arrête pas (livret 2013 : un trajet dévié
// peut y repasser).
bool estOccupee(const Etat& etat, Couleur pion, Case c)
{
    const auto occupant = etat.pionEn(c);
    return occupant && *occupant != pion;
}

// « / » : NORD → EST, EST → NORD, SUD → OUEST, OUEST → SUD ; « \ » : NORD → OUEST, OUEST → NORD, SUD → EST, EST → SUD.
Directions devier(Directions d, Pente pente)
{
    const bool montante = pente == Pente::MONTANTE;
    switch (d) {
    case Directions::NORD: return montante ? Directions::EST : Directions::OUEST;
    case Directions::EST: return montante ? Directions::NORD : Directions::SUD;
    case Directions::SUD: return montante ? Directions::OUEST : Directions::EST;
    case Directions::OUEST: return montante ? Directions::SUD : Directions::NORD;
    }
    return d; // inatteignable
}

// Au-delà de 256 cases × 4 directions pas, le pion est forcément repassé deux fois par la même case dans la
// même direction : son trajet boucle entre des barrières.
constexpr int PAS_MAX = Case::TAILLE * Case::TAILLE * 4;

// Suit le coup case par case ; surSegment(depart, arrivee, direction) est appelé pour chaque segment, y compris
// ceux d'un coup qui se révèle ensuite interdit. Rend la case d'arrivée, ou rien (coup nul, interdit ou bouclé).
template <class SurSegment>
std::optional<Case> parcourir(const Plateau& plateau, const Etat& etat, Coup coup, SurSegment&& surSegment)
{
    const Case origine = etat.position(coup.pion);
    Case c = origine;
    Case debut = origine;
    Directions d = coup.direction;
    for (int pas = 0; !plateau.aMur(c, d); ++pas) {
        if (pas == PAS_MAX)
            return std::nullopt;
        const Case suivante = *c.voisine(d); // le plateau est bordé de murs : la voisine existe
        if (estOccupee(etat, coup.pion, suivante))
            break;
        c = suivante;
        if (const auto diagonale = plateau.diagonale(c); diagonale && diagonale->couleur != coup.pion) {
            surSegment(debut, c, d);
            d = devier(d, diagonale->pente);
            debut = c;
        }
    }
    if (c == origine || plateau.diagonale(c))
        return std::nullopt;
    surSegment(debut, c, d);
    return c;
}

} // namespace

std::vector<Segment> trajet(const Plateau& plateau, const Etat& etat, Coup coup)
{
    std::vector<Segment> segments;
    const auto fin = parcourir(plateau, etat, coup,
                               [&](Case depart, Case a, Directions d) { segments.push_back(Segment{depart, a, d}); });
    if (!fin)
        segments.clear();
    return segments;
}

Glissade glissade(const Plateau& plateau, const Etat& etat, Coup coup)
{
    std::uint8_t axes = 0;
    Directions finale = coup.direction;
    const auto fin = parcourir(plateau, etat, coup, [&](Case, Case, Directions d) {
        axes = static_cast<std::uint8_t>(axes | (estVerticale(d) ? 1 : 2));
        finale = d;
    });
    if (!fin)
        return Glissade{etat.position(coup.pion), 0, coup.direction};
    return Glissade{*fin, axes, finale};
}

Case arrivee(const Plateau& plateau, const Etat& etat, Couleur pion, Directions direction)
{
    return parcourir(plateau, etat, Coup{pion, direction}, [](Case, Case, Directions) {}).value_or(etat.position(pion));
}

Etat jouer(const Plateau& plateau, const Etat& etat, Coup coup)
{
    return etat.deplace(coup.pion, arrivee(plateau, etat, coup.pion, coup.direction));
}

std::vector<Coup> coupsPossibles(const Plateau& plateau, const Etat& etat, const Regles& regles,
                                 std::optional<Coup> dernierCoup)
{
    std::vector<Coup> coups;
    for (int i = 0; i < etat.nbPions(); ++i) {
        const auto pion = static_cast<Couleur>(i);
        for (const Directions d : DIRECTIONS) {
            if (dernierCoup && estRebond(*dernierCoup, Coup{pion, d}) && !regles.rebondAutorise)
                continue;
            if (arrivee(plateau, etat, pion, d) != etat.position(pion))
                coups.push_back(Coup{pion, d});
        }
    }
    return coups;
}

std::vector<Destination> destinationsPossibles(const Plateau& plateau, const Etat& etat, Couleur pion, Case depart)
{
    if (Plateau::estBlocCentral(depart) || estOccupee(etat, pion, depart))
        return {};
    const Etat simule = etat.deplace(pion, depart);
    std::vector<Destination> destinations;
    for (const Directions d : DIRECTIONS) {
        const Case fin = arrivee(plateau, simule, pion, d);
        if (fin != depart)
            destinations.push_back(Destination{d, fin});
    }
    return destinations;
}

} // namespace rr::regles
