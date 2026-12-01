// Atelier de la fausse logique (doublure, décision 35) : tirage dans les positions connues, validation
// simple, et une référence propre à la doublure (le vrai format sera celui de l'équipe logique).
#include <algorithm>
#include <cctype>
#include <cstdio>

#include "adaptateurs/fausse_logique/fausse_logique.hpp"

namespace rr {

namespace {

constexpr char formes[] = {'C', 'T', 'K', 'H', 'X'}; // cercle, triangle, carré, hexagone, vortex

bool surLePlateau(Case c) { return c.colonne >= 0 && c.colonne < 16 && c.ligne >= 0 && c.ligne < 16; }
bool dansLeBloc(Case c) { return c.colonne >= 7 && c.colonne <= 8 && c.ligne >= 7 && c.ligne <= 8; }

int hex(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return -1;
}

std::optional<int> octet(const std::string& t, std::size_t i)
{
    const int a = hex(t[i]), b = hex(t[i + 1]);
    if (a < 0 || b < 0)
        return std::nullopt;
    return a * 16 + b;
}

Case versCase(int index) { return {index % 16, index / 16}; }

} // namespace

EtatPartie FausseLogique::tirerPosition(Edition edition)
{
    if (edition == Edition::E2013)
        return positionDeTest2013(); // une seule position 2013 dans la doublure
    const auto& r = recherchesDeTest();
    const EtatPartie p = r[tirage_ % r.size()].depart;
    ++tirage_;
    return p;
}

std::optional<RefusPosition> FausseLogique::validerPosition(const EtatPartie& p) const
{
    for (const Robot& r : p.robots)
        if (!surLePlateau(r.position))
            return RefusPosition{RaisonRefus::HorsPlateau, r.position};
    for (const Robot& r : p.robots)
        if (dansLeBloc(r.position))
            return RefusPosition{RaisonRefus::BlocCentral, r.position};
    for (std::size_t i = 1; i < p.robots.size(); ++i)
        for (std::size_t j = 0; j < i; ++j)
            if (p.robots[i].position == p.robots[j].position)
                return RefusPosition{RaisonRefus::CaseOccupee, p.robots[i].position};
    const auto cibles = ciblesDuPlateau(p.plateau);
    if (std::ranges::find(cibles, p.cible) == cibles.end())
        return RefusPosition{RaisonRefus::CibleInconnue, std::nullopt};
    return std::nullopt;
}

std::string FausseLogique::reference(const EtatPartie& p) const
{
    if (p.plateau != positionDeTest().plateau && p.plateau != positionDeTest2013().plateau)
        return {}; // plateau modifié dans l'Atelier : pas de référence
    std::string t = p.plateau.diagonales.empty() ? "99-" : "13-";
    char tampon[3];
    for (const Robot& r : p.robots) {
        std::snprintf(tampon, sizeof tampon, "%02X", (r.position.ligne * 16 + r.position.colonne) & 0xFF);
        t += tampon;
    }
    t += '-';
    t += lettre(p.cible.couleur);
    t += formes[static_cast<int>(p.cible.forme)];
    std::snprintf(tampon, sizeof tampon, "%02X", (p.cible.position.ligne * 16 + p.cible.position.colonne) & 0xFF);
    t += tampon;
    return t;
}

std::optional<EtatPartie> FausseLogique::lireReference(const std::string& texte) const
{
    std::string t;
    for (char c : texte)
        if (!std::isspace(static_cast<unsigned char>(c)))
            t += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    // Préfixe d'édition « 99- » ou « 13- » ; sans préfixe (format de la tranche 3) : 1999.
    bool e2013 = false;
    if (t.size() > 3 && t[2] == '-') {
        if (t.starts_with("13-"))
            e2013 = true;
        else if (!t.starts_with("99-"))
            return std::nullopt;
        t = t.substr(3);
    }
    const std::size_t robots = e2013 ? 5 : 4;
    const std::size_t tiret = 2 * robots;
    if (t.size() != tiret + 5 || t[tiret] != '-')
        return std::nullopt;
    static constexpr Couleur ordre[] = {Couleur::Rouge, Couleur::Vert, Couleur::Bleu, Couleur::Jaune, Couleur::Noir};
    EtatPartie p{e2013 ? positionDeTest2013().plateau : positionDeTest().plateau, {}, {}};
    for (std::size_t k = 0; k < robots; ++k) {
        const auto o = octet(t, 2 * k);
        if (!o)
            return std::nullopt;
        p.robots.push_back({ordre[k], versCase(*o)});
    }
    const auto couleur = couleurDepuisLettre(t[tiret + 1]);
    const auto forme = std::ranges::find(formes, t[tiret + 2]);
    const auto o = octet(t, tiret + 3);
    if (!couleur || forme == std::end(formes) || !o)
        return std::nullopt;
    p.cible = {*couleur, static_cast<Forme>(forme - std::begin(formes)), versCase(*o)};
    return p;
}

std::vector<Cible> FausseLogique::ciblesDuPlateau(const Plateau& plateau) const
{
    if (!plateau.cibles.empty())
        return plateau.cibles;
    return plateau.murs == positionDeTest().plateau.murs ? ciblesDeTest() : std::vector<Cible>{};
}

} // namespace rr
