// Mise en place d'une partie : position tirée ou imposée, pioche, jetons pour gagner, refus.
#include "aide.hpp"

#include <rr/donnees/validation.hpp>

#include <set>

using namespace aide;

TEST_CASE("une partie commence en RÉFLEXION, manche 1, à l'instant 0, sans annonce ; 16 cibles en pioche")
{
    const EtatPartie e = partie();
    CHECK(e.manche.phase == Phase::REFLEXION);
    CHECK(e.manche.numero == 1);
    CHECK(e.manche.debut == a(0ms));
    CHECK(e.manche.annonces.empty());
    CHECK(e.pioche.size() == 16);
    CHECK(e.joueurs.size() == 3);
    CHECK(e.manche.depart == e.pions);
}

TEST_CASE("position imposée : faces, pions et première cible repris tels quels")
{
    const EtatPartie e = partie();
    CHECK(e.faces == std::array<std::string, 4>{"1A", "2B", "3A", "4B"});
    CHECK(e.pions.position(Couleur::ROUGE) == Case{4, 1});
    REQUIRE(e.manche.cible.couleur().has_value());
    CHECK(*e.manche.cible.couleur() == Couleur::BLEU);
    CHECK(e.manche.cible.forme() == Forme::TRIANGLE);
    CHECK(e.plateau.cibleEn(e.manche.cible.position()) == e.manche.cible);
    for (const Cible& c : e.pioche)
        CHECK_FALSE(c == e.manche.cible);
}

TEST_CASE("tout tiré avec la graine : position valide, même graine même partie, graines différentes parties différentes")
{
    const std::vector<std::string> prenoms{"Alice", "Bruno"};
    for (const Edition edition : {Edition::E1999, Edition::E2013}) {
        const auto r1 = nouvelle(ReglagesPartie::pourEdition(edition, 7), prenoms);
        const auto r2 = nouvelle(ReglagesPartie::pourEdition(edition, 7), prenoms);
        const auto r3 = nouvelle(ReglagesPartie::pourEdition(edition, 8), prenoms);
        REQUIRE(std::holds_alternative<EtatPartie>(r1));
        const EtatPartie& e1 = std::get<EtatPartie>(r1);
        CHECK(e1.pions.nbPions() == Regles::pourEdition(edition).nbPions);
        CHECK_FALSE(rr::donnees::validerPosition(
                        rr::donnees::PositionPosee{e1.reglages.regles, e1.faces, e1.plateau, e1.pions, e1.manche.cible})
                        .has_value());
        CHECK(e1 == std::get<EtatPartie>(r2));
        CHECK_FALSE(e1 == std::get<EtatPartie>(r3));
        // les 17 cibles sont en jeu : la cible courante et 16 en pioche, toutes différentes
        std::set<int> cases{e1.manche.cible.position().index()};
        for (const Cible& c : e1.pioche)
            cases.insert(c.position().index());
        CHECK(cases.size() == 17);
    }
}

TEST_CASE("jetons pour gagner : 8, 6, 5 pour 2, 3, 4 joueurs, toutes les cibles au-delà ou seul, sauf valeur imposée")
{
    CHECK(partie(1).jetonsPourGagner == 17);
    CHECK(partie(2).jetonsPourGagner == 8);
    CHECK(partie(3).jetonsPourGagner == 6);
    CHECK(partie(4).jetonsPourGagner == 5);
    CHECK(partie(5).jetonsPourGagner == 17);
    CHECK(partie(8).jetonsPourGagner == 17);

    auto reglages = ReglagesPartie::pourEdition(Edition::E1999, 1);
    reglages.jetonsPourGagner = 3;
    const auto r = nouvelle(reglages, std::vector<std::string>{"A", "B"});
    REQUIRE(std::holds_alternative<EtatPartie>(r));
    CHECK(std::get<EtatPartie>(r).jetonsPourGagner == 3);
}

TEST_CASE("une partie impossible est refusée, avec un code")
{
    const auto reglages = ReglagesPartie::pourEdition(Edition::E1999, 1);
    const auto refus = [&](const ReglagesPartie& r, std::vector<std::string> prenoms) {
        const auto resultat = nouvelle(r, prenoms);
        REQUIRE(std::holds_alternative<Refus>(resultat));
        return std::get<Refus>(resultat).code;
    };
    CHECK(refus(reglages, {}) == CodeRefus::NB_JOUEURS);
    CHECK(refus(reglages, std::vector<std::string>(9, "X")) == CodeRefus::NB_JOUEURS);
    CHECK(refus(reglages, {"Alice", "  "}) == CodeRefus::PRENOM_VIDE);

    for (const int jetons : {0, 18}) {
        auto r = reglages;
        r.jetonsPourGagner = jetons;
        CHECK(refus(r, {"A", "B"}) == CodeRefus::JETONS_INVALIDES);
    }

    auto r = reglages;
    r.depart = posee("1999 | 1A 2B 3A 4B | R:7,7 V:12,3 B:0,15 J:9,9 | cible:B-triangle");
    CHECK(refus(r, {"A", "B"}) == CodeRefus::DEPART_INVALIDE); // pion dans le bloc central
    r.depart = posee("2013 | 1A 2B 3A 4B | R:4,1 V:12,3 B:0,15 J:9,9 N:5,5 | cible:B-triangle");
    CHECK(refus(r, {"A", "B"}) == CodeRefus::DEPART_INVALIDE); // départ d'une autre édition
}

TEST_CASE("départ sur un plateau quelconque (pas fait de faces) : ses cibles forment la pioche")
{
    ConstructeurPlateau c;
    const Cible rouge = Cible::coloree(Couleur::ROUGE, Forme::CERCLE, Case{15, 0});
    const Cible vert = Cible::coloree(Couleur::VERT, Forme::TRIANGLE, Case{0, 15});
    const Cible vortex = Cible::vortex(Case{10, 10});
    c.ajouterCible(rouge).ajouterCible(vert).ajouterCible(vortex);
    const Regles regles = Regles::pourEdition(Edition::E1999);
    auto reglages = ReglagesPartie::pourEdition(Edition::E1999, 3);
    reglages.depart = rr::donnees::PositionPosee{
        regles, {"", "", "", ""}, c.construire(), Etat{std::array{Case{3, 5}, Case{5, 5}, Case{9, 3}, Case{2, 12}}}, vert};
    const auto r = nouvelle(reglages, std::vector<std::string>{"A", "B"});
    REQUIRE(std::holds_alternative<EtatPartie>(r));
    const EtatPartie& e = std::get<EtatPartie>(r);
    CHECK(e.manche.cible == vert);
    CHECK(e.pioche.size() == 2);
    CHECK(e.pions.position(Couleur::ROUGE) == Case{3, 5});
}

TEST_CASE("réglages par édition : départage et préréglages de chrono")
{
    CHECK(ReglagesPartie::pourEdition(Edition::E1999, 0).departage == Departage::MOINS_DE_JETONS_PUIS_ORDRE);
    CHECK(ReglagesPartie::pourEdition(Edition::E2013, 0).departage == Departage::ORDRE_DES_ANNONCES);
    const ReglagesChrono c = ReglagesChrono::classique();
    CHECK_FALSE(c.plafondReflexion.has_value());
    CHECK(c.sablierAutomatique == Duree{5min});
    CHECK(c.sablier == Duree{60s});
    CHECK_FALSE(c.demonstration.has_value());
    const ReglagesChrono rapide = ReglagesChrono::rapide();
    CHECK(rapide.plafondReflexion == Duree{3min});
    CHECK(rapide.sablier == Duree{30s});
    CHECK(rapide.demonstration == Duree{60s});
}
