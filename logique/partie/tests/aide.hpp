#pragma once
// Aides des tests du déroulement : une partie posée sur une position connue, des instants lisibles.

#include <doctest/doctest.h>

#include <rr/donnees/notation.hpp>
#include <rr/partie/partie.hpp>

#include <array>
#include <string>
#include <variant>
#include <vector>

namespace aide {

using namespace rr::partie;
using namespace rr::regles;
using namespace std::chrono_literals;

inline Instant a(Duree d)
{
    return Instant{d};
}

// Une position posée sur les faces livrées, d'après sa notation.
inline rr::donnees::PositionPosee posee(const std::string& notation)
{
    auto r = rr::donnees::poser(std::get<rr::donnees::Position>(rr::donnees::lireNotation(notation)));
    REQUIRE(std::holds_alternative<rr::donnees::PositionPosee>(r));
    return std::get<rr::donnees::PositionPosee>(std::move(r));
}

// Une partie de 1999 posée sur « 1A 2B 3A 4B », pions et première cible imposés.
inline EtatPartie partie(int nbJoueurs = 3, ReglagesChrono chrono = ReglagesChrono::classique(),
                         Edition edition = Edition::E1999)
{
    const std::string texte = edition == Edition::E1999
                                  ? "1999 | 1A 2B 3A 4B | R:4,1 V:12,3 B:0,15 J:9,9 | cible:B-triangle"
                                  : "2013 | 1A 2B 3A 4B | R:4,1 V:12,3 B:0,15 J:9,9 N:5,5 | cible:B-triangle";
    auto reglages = ReglagesPartie::pourEdition(edition, 42);
    reglages.chrono = chrono;
    reglages.depart = posee(texte);
    std::vector<std::string> prenoms;
    for (int i = 0; i < nbJoueurs; ++i)
        prenoms.push_back("J" + std::to_string(i));
    auto r = nouvelle(reglages, prenoms);
    REQUIRE(std::holds_alternative<EtatPartie>(r));
    return std::get<EtatPartie>(std::move(r));
}

// La même partie, mais sur un plateau sans mur intérieur, pion rouge en (3,5), cible rouge en (15,0) :
// « NORD puis EST » la gagne en 2 coups, avec ricochet.
inline EtatPartie partieSimple(int nbJoueurs = 3, ReglagesChrono chrono = ReglagesChrono::classique(),
                               Edition edition = Edition::E1999)
{
    EtatPartie e = partie(nbJoueurs, chrono, edition);
    ConstructeurPlateau c;
    c.ajouterCible(Cible::coloree(Couleur::ROUGE, Forme::CERCLE, Case{15, 0}));
    e.plateau = c.construire();
    std::vector<Case> pions{Case{3, 5}, Case{13, 13}, Case{14, 13}, Case{13, 14}};
    if (edition == Edition::E2013)
        pions.push_back(Case{14, 14});
    e.pions = Etat{pions};
    e.manche.depart = e.pions;
    e.manche.cible = Cible::coloree(Couleur::ROUGE, Forme::CERCLE, Case{15, 0});
    return e;
}

// Applique et exige l'acceptation.
inline EtatPartie ok(const EtatPartie& e, Instant t, const Action& action)
{
    const Resultat r = appliquer(e, t, action);
    REQUIRE_MESSAGE(!r.refus.has_value(), "refus inattendu : ", static_cast<int>(r.refus->code));
    return r.etat;
}

// Applique et exige ce refus ; l'état rendu doit être celui d'avant, échéances traitées comprises.
inline Resultat refuse(const EtatPartie& e, Instant t, const Action& action, CodeRefus code)
{
    const Resultat r = appliquer(e, t, action);
    REQUIRE(r.refus.has_value());
    CHECK(r.refus->code == code);
    return r;
}

const Coup ROUGE_NORD{Couleur::ROUGE, Directions::NORD};
const Coup ROUGE_EST{Couleur::ROUGE, Directions::EST};
const Coup ROUGE_SUD{Couleur::ROUGE, Directions::SUD};
const Coup ROUGE_OUEST{Couleur::ROUGE, Directions::OUEST};

} // namespace aide
