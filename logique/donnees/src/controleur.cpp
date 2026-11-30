#include <rr/donnees/controleur.hpp>

#include <map>
#include <utility>

namespace rr::donnees {

namespace {

using regles::Cible;
using regles::Couleur;
using regles::Directions;
using regles::Forme;

constexpr std::size_t NB_CIBLES = 17;

std::string nom(Couleur c)
{
    switch (c) {
    case Couleur::ROUGE: return "ROUGE";
    case Couleur::VERT: return "VERT";
    case Couleur::BLEU: return "BLEU";
    case Couleur::JAUNE: return "JAUNE";
    case Couleur::NOIR: return "NOIR";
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
    }
    return "?";
}

std::string nom(const Cible& c)
{
    return c.estVortex() ? nom(c.forme()) : nom(*c.couleur()) + " " + nom(c.forme());
}

std::string ou(regles::Case c)
{
    return "(" + std::to_string(c.x()) + "," + std::to_string(c.y()) + ")";
}

} // namespace

std::vector<std::string> controler(const regles::Plateau& plateau)
{
    std::vector<std::string> anomalies;
    const auto cibles = plateau.cibles();

    if (cibles.size() != NB_CIBLES)
        anomalies.push_back(std::to_string(cibles.size()) + " cibles au lieu de " + std::to_string(NB_CIBLES));

    int vortex = 0;
    std::map<std::pair<Couleur, Forme>, int> symboles;
    for (const Cible& c : cibles) {
        if (c.estVortex())
            ++vortex;
        else
            ++symboles[{*c.couleur(), c.forme()}];
    }
    if (vortex != 1)
        anomalies.push_back(std::to_string(vortex) + " vortex au lieu de 1");
    for (const auto& [symbole, nombre] : symboles)
        if (nombre > 1)
            anomalies.push_back("symbole " + nom(symbole.first) + " " + nom(symbole.second) + " présent " +
                                std::to_string(nombre) + " fois");

    for (const Cible& c : cibles) {
        if (regles::Plateau::estBlocCentral(c.position())) {
            anomalies.push_back("cible " + nom(c) + " en " + ou(c.position()) + " : dans le bloc central");
            continue;
        }
        const bool vertical = plateau.aMur(c.position(), Directions::NORD) || plateau.aMur(c.position(), Directions::SUD);
        const bool horizontal = plateau.aMur(c.position(), Directions::EST) || plateau.aMur(c.position(), Directions::OUEST);
        if (!(vertical && horizontal))
            anomalies.push_back("cible " + nom(c) + " en " + ou(c.position()) + " : pas dans un coin en L");
    }

    for (int i = 0; i < regles::Case::TAILLE * regles::Case::TAILLE; ++i) {
        const regles::Case ici = regles::Case::depuisIndex(i);
        if (!plateau.diagonale(ici))
            continue;
        const std::string texte = "diagonale en " + ou(ici) + " : ";
        if (regles::Plateau::estBlocCentral(ici))
            anomalies.push_back(texte + "dans le bloc central");
        for (const Cible& c : cibles)
            if (c.position() == ici)
                anomalies.push_back(texte + "sur la cible " + nom(c));
    }
    return anomalies;
}

} // namespace rr::donnees
