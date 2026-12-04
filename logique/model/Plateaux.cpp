#include "Plateaux.h"

#include <stdexcept>

namespace {
struct Pas {
    int dx;
    int dy;
    Directions opposee;
};

Pas pasPour(Directions direction) {
    switch (direction) {
        case NORD:  return { 0, -1, SUD};
        case EST:   return { 1,  0, OUEST};
        case SUD:   return { 0,  1, NORD};
        case OUEST: return {-1,  0, EST};
    }
    throw std::invalid_argument("Direction inconnue.");
}

// « / » : NORD → EST, EST → NORD, SUD → OUEST, OUEST → SUD ; « \ » : NORD → OUEST, OUEST → NORD, SUD → EST, EST → SUD.
Directions devier(Directions d, Pente pente) {
    const bool montante = pente == Pente::MONTANTE;
    switch (d) {
        case NORD:  return montante ? EST : OUEST;
        case EST:   return montante ? NORD : SUD;
        case SUD:   return montante ? OUEST : EST;
        case OUEST: return montante ? SUD : NORD;
    }
    return d; // inatteignable
}

// Au-delà de 256 cases × 4 directions pas, le pion est forcément repassé deux fois par la même case dans la même
// direction : son trajet tourne en rond entre des barrières.
constexpr int PAS_MAX = Plateaux::TAILLE * Plateaux::TAILLE * 4;
}

Plateaux::Plateaux() {
    for (int y = 0; y < TAILLE; ++y) {
        for (int x = 0; x < TAILLE; ++x) {
            Case& cellule = caseEn(x, y);
            cellule = Case(x, y);
            cellule.murs[NORD] = (y == 0);
            cellule.murs[SUD] = (y == TAILLE - 1);
            cellule.murs[OUEST] = (x == 0);
            cellule.murs[EST] = (x == TAILLE - 1);
        }
    }
    // Bloc central fermé de tous côtés ; la pose des deux côtés le ferme aussi vu de l'extérieur.
    for (int y = 7; y <= 8; ++y) {
        for (int x = 7; x <= 8; ++x) {
            for (Directions d : TOUTES_LES_DIRECTIONS) {
                ajouterMur(x, y, d);
            }
        }
    }
}

const Case& Plateaux::getCase(int x, int y) const {
    return cases.at(static_cast<std::size_t>(y)).at(static_cast<std::size_t>(x));
}

void Plateaux::ajouterMur(int x, int y, Directions direction) {
    Case& cellule = caseEn(x, y);
    const Pas pas = pasPour(direction);
    if (cellule.aMur(direction)) {
        return;  // Inclut les bords, qui n'ont pas de case voisine.
    }
    Case& voisine = caseEn(x + pas.dx, y + pas.dy);
    cellule.murs[direction] = true;
    voisine.murs[pas.opposee] = true;
}

void Plateaux::placerCible(int x, int y, Cible cible) {
    caseEn(x, y).cible = cible;
}

void Plateaux::retirerCible(int x, int y) {
    caseEn(x, y).cible.reset();
}

void Plateaux::ajouterDiagonale(int x, int y, Diagonale diagonale) {
    caseEn(x, y).diagonale = diagonale;
}

std::vector<CiblePlacee> Plateaux::getCibles() const {
    std::vector<CiblePlacee> cibles;
    for (const auto& ligne : cases) {
        for (const Case& cellule : ligne) {
            if (cellule.cible) {
                cibles.push_back({cellule.getX(), cellule.getY(), *cellule.cible});
            }
        }
    }
    return cibles;
}

const Case* Plateaux::trouverPion(Couleur couleur) const {
    for (const auto& ligne : cases) {
        for (const Case& cellule : ligne) {
            if (cellule.pion && cellule.pion->getCouleur() == couleur) {
                return &cellule;
            }
        }
    }
    return nullptr;
}

std::vector<Pion> Plateaux::getPions() const {
    std::vector<Pion> pions;
    for (Couleur couleur : COULEURS_PIONS) {
        if (trouverPion(couleur)) {
            pions.emplace_back(couleur);
        }
    }
    return pions;
}

bool Plateaux::placerPion(int x, int y, Pion pion) {
    Case& cellule = caseEn(x, y);
    if (cellule.contientPion() || trouverPion(pion.getCouleur()) || estBlocCentral(x, y) ||
        cellule.contientDiagonale()) {
        return false;
    }
    cellule.pion = pion;
    return true;
}

bool Plateaux::retirerPion(Couleur couleur) {
    const Case* cellule = trouverPion(couleur);
    if (!cellule) {
        return false;
    }
    caseEn(cellule->getX(), cellule->getY()).pion.reset();
    return true;
}

template <class SurSegment>
bool Plateaux::glisser(int x, int y, Directions direction, const Case* ignoree, std::optional<Couleur> couleur,
                       SurSegment&& surSegment) const {
    int cx = x;
    int cy = y;
    int debutX = x;
    int debutY = y;
    Directions d = direction;
    for (int pas = 0; !getCase(cx, cy).aMur(d); ++pas) {
        if (pas == PAS_MAX) {
            return false;
        }
        const Pas p = pasPour(d);
        const Case& suivante = getCase(cx + p.dx, cy + p.dy);
        if (suivante.contientPion() && &suivante != ignoree) {
            break;
        }
        cx = suivante.getX();
        cy = suivante.getY();
        const auto& diagonale = suivante.getDiagonale();
        if (diagonale && (!couleur || diagonale->couleur != *couleur)) {
            surSegment(Segment{debutX, debutY, cx, cy, d});
            d = devier(d, diagonale->pente);
            debutX = cx;
            debutY = cy;
        }
    }
    if ((cx == x && cy == y) || getCase(cx, cy).contientDiagonale()) {
        return false; // aucun mouvement, ou arrêt sur une barrière : interdit
    }
    surSegment(Segment{debutX, debutY, cx, cy, d});
    return true;
}

std::vector<Segment> Plateaux::trajet(const Pion& pion, Directions direction) const {
    const Case* depart = trouverPion(pion.getCouleur());
    if (!depart) {
        return {};
    }
    std::vector<Segment> segments;
    if (!glisser(depart->getX(), depart->getY(), direction, depart, pion.getCouleur(),
                 [&](const Segment& s) { segments.push_back(s); })) {
        segments.clear();
    }
    return segments;
}

bool Plateaux::deplacer(Pion pion, Directions direction) {
    const std::vector<Segment> segments = trajet(pion, direction);
    if (segments.empty()) {
        return false;
    }
    retirerPion(pion.getCouleur());
    caseEn(segments.back().arriveeX, segments.back().arriveeY).pion = pion;
    return true;
}

std::vector<Destination> Plateaux::destinationsPossibles(int x, int y) const{
    return destinationsDepuis(x, y, nullptr, std::nullopt);
}

std::vector<Destination> Plateaux::destinationsPossibles(const Pion& pion, int x, int y) const{
    return destinationsDepuis(x, y, trouverPion(pion.getCouleur()), pion.getCouleur());
}

std::vector<Destination> Plateaux::destinationsDepuis(int x, int y, const Case* ignoree,
                                                      std::optional<Couleur> couleur) const{
    std::array<Directions, 4> directions = {Directions::NORD, Directions::SUD, Directions::OUEST, Directions::EST};
    std::vector<Destination> resultats;

    for (Directions direction : directions){
        Segment dernier{x, y, x, y, direction};
        if (glisser(x, y, direction, ignoree, couleur, [&](const Segment& s) { dernier = s; })){
            resultats.push_back({direction, dernier.arriveeX, dernier.arriveeY});
        }
    }
    return resultats;

}
