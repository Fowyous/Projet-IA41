// Déplacement dévié par les barrières diagonales de 2013 (porté de l'ancien moteur, test_diagonales.cpp ;
// les cas qui jugent une solution entière viendront avec la vérification). Règles : livret 2013.
#include <doctest/doctest.h>

#include <rr/regles/deplacement.hpp>

#include <algorithm>
#include <array>
#include <optional>
#include <vector>

using namespace rr::regles;

namespace {

constexpr Diagonale MONTANTE_BLEUE{Pente::MONTANTE, Couleur::BLEU};      // « / »
constexpr Diagonale DESCENDANTE_BLEUE{Pente::DESCENDANTE, Couleur::BLEU}; // « \ »

// Pion rouge en r, vert en v ; bleu et jaune dans un coin, loin des trajets testés.
Etat rougeEn(Case r, Case v = Case{14, 14})
{
    const std::array positions{r, v, Case{13, 13}, Case{14, 13}};
    return Etat{positions};
}

const Coup ROUGE_N{Couleur::ROUGE, Directions::NORD};

} // namespace

TEST_CASE("le pion de la couleur de la barrière la traverse tout droit")
{
    ConstructeurPlateau c;
    c.ajouterDiagonale(Case{3, 3}, Diagonale{Pente::MONTANTE, Couleur::ROUGE});
    const Plateau p = c.construire();

    CHECK(arrivee(p, rougeEn(Case{3, 5}), Couleur::ROUGE, Directions::NORD) == Case{3, 0});
    CHECK(trajet(p, rougeEn(Case{3, 5}), ROUGE_N) ==
          std::vector<Segment>{{Case{3, 5}, Case{3, 0}, Directions::NORD}});
}

TEST_CASE("un autre pion tourne d'un quart de tour, dans le sens fixé par la pente")
{
    // barrière en (4,4) ; le rouge y entre depuis chaque direction, puis glisse jusqu'au bord
    struct Cas {
        Diagonale diagonale;
        Case depart;
        Directions direction;
        Case attendue;
    };
    const std::array<Cas, 8> cas{{
        {MONTANTE_BLEUE, Case{4, 10}, Directions::NORD, Case{15, 4}},    // « / » : NORD → EST
        {MONTANTE_BLEUE, Case{1, 4}, Directions::EST, Case{4, 0}},       //         EST → NORD
        {MONTANTE_BLEUE, Case{4, 1}, Directions::SUD, Case{0, 4}},       //         SUD → OUEST
        {MONTANTE_BLEUE, Case{6, 4}, Directions::OUEST, Case{4, 15}},    //         OUEST → SUD
        {DESCENDANTE_BLEUE, Case{4, 10}, Directions::NORD, Case{0, 4}},  // « \ » : NORD → OUEST
        {DESCENDANTE_BLEUE, Case{6, 4}, Directions::OUEST, Case{4, 0}},  //         OUEST → NORD
        {DESCENDANTE_BLEUE, Case{4, 1}, Directions::SUD, Case{15, 4}},   //         SUD → EST
        {DESCENDANTE_BLEUE, Case{1, 4}, Directions::EST, Case{4, 15}},   //         EST → SUD
    }};
    for (const Cas& k : cas) {
        CAPTURE(k.depart.x());
        CAPTURE(k.depart.y());
        ConstructeurPlateau c;
        c.ajouterDiagonale(Case{4, 4}, k.diagonale);
        CHECK(arrivee(c.construire(), rougeEn(k.depart), Couleur::ROUGE, k.direction) == k.attendue);
    }
}

TEST_CASE("le trajet d'un coup dévié est fait de ses segments ; la déviation ne coûte pas de coup")
{
    ConstructeurPlateau c;
    c.ajouterDiagonale(Case{3, 3}, MONTANTE_BLEUE); // NORD → EST
    c.ajouterDiagonale(Case{6, 3}, MONTANTE_BLEUE); // EST → NORD : deux barrières de suite
    const Plateau p = c.construire();
    const Etat e = rougeEn(Case{3, 5});

    CHECK(trajet(p, e, ROUGE_N) == std::vector<Segment>{{Case{3, 5}, Case{3, 3}, Directions::NORD},
                                                        {Case{3, 3}, Case{6, 3}, Directions::EST},
                                                        {Case{6, 3}, Case{6, 0}, Directions::NORD}});
    CHECK(jouer(p, e, ROUGE_N).position(Couleur::ROUGE) == Case{6, 0});
}

TEST_CASE("un coup qui finirait sur une case à barrière est interdit, comme un coup nul (livret 2013)")
{
    SUBCASE("dévié contre un mur juste après la barrière")
    {
        ConstructeurPlateau c;
        c.ajouterDiagonale(Case{3, 3}, MONTANTE_BLEUE);
        c.ajouterMur(Case{3, 3}, Directions::EST);
        const Plateau p = c.construire();
        CHECK(arrivee(p, rougeEn(Case{3, 5}), Couleur::ROUGE, Directions::NORD) == Case{3, 5});
        CHECK(trajet(p, rougeEn(Case{3, 5}), ROUGE_N).empty());
    }
    SUBCASE("dévié contre un pion juste après la barrière")
    {
        ConstructeurPlateau c;
        c.ajouterDiagonale(Case{3, 3}, MONTANTE_BLEUE);
        const Plateau p = c.construire();
        const Etat e = rougeEn(Case{3, 5}, Case{4, 3});
        CHECK(arrivee(p, e, Couleur::ROUGE, Directions::NORD) == Case{3, 5});
        CHECK(trajet(p, e, ROUGE_N).empty());
        const auto possibles = coupsPossibles(p, e, Regles::pourEdition(Edition::E2013), std::nullopt);
        CHECK(std::ranges::find(possibles, ROUGE_N) == possibles.end());
    }
    SUBCASE("le pion de sa couleur arrêté sur sa propre barrière")
    {
        ConstructeurPlateau c;
        c.ajouterDiagonale(Case{3, 0}, Diagonale{Pente::MONTANTE, Couleur::ROUGE});
        CHECK(arrivee(c.construire(), rougeEn(Case{3, 5}), Couleur::ROUGE, Directions::NORD) == Case{3, 5});
    }
}

TEST_CASE("la case de départ du pion ne l'arrête pas quand son trajet dévié y repasse")
{
    // rouge (3,5) NORD ; (3,2) « \ » NORD → OUEST ; (1,2) « / » OUEST → SUD ; (1,5) « \ » SUD → EST ;
    // repasse en (3,5) ; le vert en (6,5) l'arrête en (5,5)
    ConstructeurPlateau c;
    c.ajouterDiagonale(Case{3, 2}, DESCENDANTE_BLEUE);
    c.ajouterDiagonale(Case{1, 2}, MONTANTE_BLEUE);
    c.ajouterDiagonale(Case{1, 5}, DESCENDANTE_BLEUE);
    CHECK(arrivee(c.construire(), rougeEn(Case{3, 5}, Case{6, 5}), Couleur::ROUGE, Directions::NORD) == Case{5, 5});
}

TEST_CASE("un trajet qui boucle entre barrières est refusé au lieu de tourner sans fin")
{
    // rouge (3,5) EST ; (6,5) « / » ; (6,2) « \ » ; (1,2) « / » ; (1,5) « \ » ; puis de nouveau (6,5)
    ConstructeurPlateau c;
    c.ajouterDiagonale(Case{6, 5}, MONTANTE_BLEUE);
    c.ajouterDiagonale(Case{6, 2}, DESCENDANTE_BLEUE);
    c.ajouterDiagonale(Case{1, 2}, MONTANTE_BLEUE);
    c.ajouterDiagonale(Case{1, 5}, DESCENDANTE_BLEUE);
    const Plateau p = c.construire();
    CHECK(arrivee(p, rougeEn(Case{3, 5}), Couleur::ROUGE, Directions::EST) == Case{3, 5});
    CHECK(trajet(p, rougeEn(Case{3, 5}), Coup{Couleur::ROUGE, Directions::EST}).empty());
}

TEST_CASE("rebond : il se juge sur la direction d'arrivée du coup précédent (coupsPossibles)")
{
    ConstructeurPlateau c;
    c.ajouterDiagonale(Case{3, 3}, MONTANTE_BLEUE); // NORD → EST : le rouge arrive en (15,3) vers l'EST
    const Plateau p = c.construire();
    Regles sansRebond = Regles::pourEdition(Edition::E2013);
    sansRebond.rebondAutorise = false;
    const Etat apres = jouer(p, rougeEn(Case{3, 5}), ROUGE_N);
    const auto possibles = coupsPossibles(p, apres, sansRebond, Coup{Couleur::ROUGE, Directions::EST});
    CHECK(std::ranges::find(possibles, Coup{Couleur::ROUGE, Directions::OUEST}) == possibles.end());
}

TEST_CASE("glissade résume un coup sans ses segments : arrivée, axes parcourus, direction finale")
{
    ConstructeurPlateau c;
    c.ajouterDiagonale(Case{3, 3}, MONTANTE_BLEUE); // NORD → EST
    c.ajouterMur(Case{5, 5}, Directions::SUD);
    const Plateau p = c.construire();
    const Etat e = rougeEn(Case{3, 5});

    CHECK(glissade(p, e, ROUGE_N) == Glissade{Case{15, 3}, 3, Directions::EST}); // dévié : 2 axes
    CHECK(glissade(p, e, Coup{Couleur::ROUGE, Directions::OUEST}) == Glissade{Case{0, 5}, 2, Directions::OUEST});
    CHECK(glissade(p, rougeEn(Case{5, 5}), Coup{Couleur::ROUGE, Directions::SUD}) ==
          Glissade{Case{5, 5}, 0, Directions::SUD}); // nul
}
