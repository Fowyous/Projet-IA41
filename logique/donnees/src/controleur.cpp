#include <rr/donnees/controleur.hpp>

#include <map>
#include <utility>

namespace rr::donnees {

namespace {

constexpr std::size_t NB_CIBLES = 17;

std::string nom(Couleur c)
{
    switch (c) {
    case Couleur::ROUGE: return "ROUGE";
    case Couleur::VERT: return "VERT";
    case Couleur::BLEU: return "BLEU";
    case Couleur::JAUNE: return "JAUNE";
    case Couleur::NOIR: return "NOIR";
    case Couleur::MULTICOLORE: return "MULTICOLORE";
    }
    return "?";
}

std::string nom(Forme f)
{
    switch (f) {
    case Forme::CERCLE: return "CERCLE";
    case Forme::TRIANGLE: return "TRIANGLE";
    case Forme::CARRE: return "CARRE";
    case Forme::HEXAGONE: return "HEXAGONE";
    case Forme::VORTEX: return "VORTEX";
    case Forme::CROIX: return "CROIX";
    case Forme::LUNE: return "LUNE";
    }
    return "?";
}

std::string nom(const Cible& c)
{
    return c.estVortex() ? nom(c.getForme()) : nom(c.getCouleur()) + " " + nom(c.getForme());
}

std::string ou(int x, int y)
{
    return "(" + std::to_string(x) + "," + std::to_string(y) + ")";
}

} // namespace

std::vector<std::string> controler(const Plateaux& plateau)
{
    std::vector<std::string> anomalies;
    const auto cibles = plateau.getCibles();

    if (cibles.size() != NB_CIBLES)
        anomalies.push_back(std::to_string(cibles.size()) + " cibles au lieu de " + std::to_string(NB_CIBLES));

    int vortex = 0;
    std::map<std::pair<Couleur, Forme>, int> symboles;
    for (const CiblePlacee& c : cibles) {
        if (c.cible.estVortex())
            ++vortex;
        else
            ++symboles[{c.cible.getCouleur(), c.cible.getForme()}];
    }
    if (vortex != 1)
        anomalies.push_back(std::to_string(vortex) + " vortex au lieu de 1");
    for (const auto& [symbole, nombre] : symboles)
        if (nombre > 1)
            anomalies.push_back("symbole " + nom(symbole.first) + " " + nom(symbole.second) + " présent " +
                                std::to_string(nombre) + " fois");

    for (const CiblePlacee& c : cibles) {
        if (Plateaux::estBlocCentral(c.x, c.y)) {
            anomalies.push_back("cible " + nom(c.cible) + " en " + ou(c.x, c.y) + " : dans le bloc central");
            continue;
        }
        const Case& ici = plateau.getCase(c.x, c.y);
        const bool vertical = ici.aMur(NORD) || ici.aMur(SUD);
        const bool horizontal = ici.aMur(EST) || ici.aMur(OUEST);
        if (!(vertical && horizontal))
            anomalies.push_back("cible " + nom(c.cible) + " en " + ou(c.x, c.y) + " : pas dans un coin en L");
    }

    for (int y = 0; y < Plateaux::TAILLE; ++y)
        for (int x = 0; x < Plateaux::TAILLE; ++x) {
            const Case& ici = plateau.getCase(x, y);
            if (!ici.getDiagonale())
                continue;
            const std::string texte = "diagonale en " + ou(x, y) + " : ";
            if (Plateaux::estBlocCentral(x, y))
                anomalies.push_back(texte + "dans le bloc central");
            if (ici.getCible())
                anomalies.push_back(texte + "sur la cible " + nom(*ici.getCible()));
        }
    return anomalies;
}

} // namespace rr::donnees
