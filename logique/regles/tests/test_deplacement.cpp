// Déplacement d'un pion (porté de l'ancien moteur, test_deplacement.cpp), et destinationsPossibles
// (nom de l'équipe), corrigé : un pion simulé ailleurs ne se bloque plus contre sa propre case réelle.
#include <doctest/doctest.h>

#include <rr/regles/deplacement.hpp>

#include <algorithm>
#include <array>
#include <optional>
#include <vector>

using namespace rr::regles;

namespace {

// Pion rouge en r ; les trois autres dans un coin, loin des trajets testés.
Etat rougeEn(Case r)
{
    const std::array positions{r, Case{13, 13}, Case{14, 13}, Case{13, 14}};
    return Etat{positions};
}

bool contient(const std::vector<Coup>& coups, Coup c)
{
    return std::ranges::find(coups, c) != coups.end();
}

} // namespace

TEST_CASE("sans obstacle, le pion glisse jusqu'au bord du plateau")
{
    const Plateau p = ConstructeurPlateau{}.construire();
    const Etat e = rougeEn(Case{3, 5});

    CHECK(arrivee(p, e, Couleur::ROUGE, Directions::NORD) == Case{3, 0});
    CHECK(arrivee(p, e, Couleur::ROUGE, Directions::SUD) == Case{3, 15});
    CHECK(arrivee(p, e, Couleur::ROUGE, Directions::EST) == Case{15, 5});
    CHECK(arrivee(p, e, Couleur::ROUGE, Directions::OUEST) == Case{0, 5});
    CHECK(arrivee(p, rougeEn(Case{0, 2}), Couleur::ROUGE, Directions::EST) == Case{15, 2}); // tout le plateau
}

TEST_CASE("un mur arrête le pion sur la case devant le mur")
{
    ConstructeurPlateau c;
    c.ajouterMur(Case{3, 5}, Directions::EST); // sur la case de départ
    c.ajouterMur(Case{3, 9}, Directions::SUD); // plus loin sur le trajet
    c.ajouterMur(Case{0, 5}, Directions::EST); // posé depuis l'autre côté : mur OUEST de (1,5)
    const Plateau p = c.construire();
    const Etat e = rougeEn(Case{3, 5});

    CHECK(arrivee(p, e, Couleur::ROUGE, Directions::EST) == Case{3, 5}); // déplacement nul
    CHECK(arrivee(p, e, Couleur::ROUGE, Directions::SUD) == Case{3, 9});
    CHECK(arrivee(p, e, Couleur::ROUGE, Directions::OUEST) == Case{1, 5});
    CHECK(arrivee(p, rougeEn(Case{3, 0}), Couleur::ROUGE, Directions::NORD) == Case{3, 0}); // contre le bord
}

TEST_CASE("un autre pion arrête le pion sur la case juste avant lui ; il traverse les cibles")
{
    ConstructeurPlateau c;
    c.ajouterCible(Cible::coloree(Couleur::ROUGE, Forme::CERCLE, Case{3, 7})); // une cible n'arrête rien
    const Plateau p = c.construire();
    // rouge (3,5) ; vert plus loin au sud ; bleu collé à l'est ; noir à l'ouest (5 pions)
    const std::array positions{Case{3, 5}, Case{3, 10}, Case{4, 5}, Case{13, 14}, Case{0, 5}};
    const Etat e{positions};

    CHECK(arrivee(p, e, Couleur::ROUGE, Directions::SUD) == Case{3, 9});
    CHECK(arrivee(p, e, Couleur::ROUGE, Directions::EST) == Case{3, 5}); // déplacement nul
    CHECK(arrivee(p, e, Couleur::ROUGE, Directions::OUEST) == Case{1, 5}); // le noir compte aussi
    CHECK(arrivee(p, e, Couleur::VERT, Directions::NORD) == Case{3, 6}); // le rouge arrête le vert
}

TEST_CASE("le bloc central arrête le pion, dans les 4 directions")
{
    const Plateau p = ConstructeurPlateau{}.construire();

    CHECK(arrivee(p, rougeEn(Case{7, 0}), Couleur::ROUGE, Directions::SUD) == Case{7, 6});
    CHECK(arrivee(p, rougeEn(Case{8, 15}), Couleur::ROUGE, Directions::NORD) == Case{8, 9});
    CHECK(arrivee(p, rougeEn(Case{0, 7}), Couleur::ROUGE, Directions::EST) == Case{6, 7});
    CHECK(arrivee(p, rougeEn(Case{15, 8}), Couleur::ROUGE, Directions::OUEST) == Case{9, 8});
}

TEST_CASE("jouer déplace seulement le pion du coup, jusqu'à son arrivée")
{
    const Plateau p = ConstructeurPlateau{}.construire();
    const std::array avant{Case{3, 5}, Case{3, 10}, Case{13, 13}, Case{14, 13}};
    const Etat e{avant};

    const std::array apresRouge{Case{3, 9}, Case{3, 10}, Case{13, 13}, Case{14, 13}};
    CHECK(jouer(p, e, Coup{Couleur::ROUGE, Directions::SUD}) == Etat{apresRouge});

    const std::array apresVert{Case{3, 5}, Case{3, 6}, Case{13, 13}, Case{14, 13}};
    CHECK(jouer(p, e, Coup{Couleur::VERT, Directions::NORD}) == Etat{apresVert});
}

TEST_CASE("coupsPossibles exclut les coups nuls et suit l'ordre couleurs puis NORD, EST, SUD, OUEST")
{
    const Plateau p = ConstructeurPlateau{}.construire();
    const Regles r = Regles::pourEdition(Edition::E1999);
    // rouge dans le coin (0,0) : NORD et OUEST nuls ; bleu dans le coin (15,15) : EST et SUD nuls
    const std::array positions{Case{0, 0}, Case{5, 5}, Case{15, 15}, Case{10, 3}};

    const std::vector<Coup> attendus{
        {Couleur::ROUGE, Directions::EST},   {Couleur::ROUGE, Directions::SUD},
        {Couleur::VERT, Directions::NORD},   {Couleur::VERT, Directions::EST},
        {Couleur::VERT, Directions::SUD},    {Couleur::VERT, Directions::OUEST},
        {Couleur::BLEU, Directions::NORD},   {Couleur::BLEU, Directions::OUEST},
        {Couleur::JAUNE, Directions::NORD},  {Couleur::JAUNE, Directions::EST},
        {Couleur::JAUNE, Directions::SUD},   {Couleur::JAUNE, Directions::OUEST},
    };
    CHECK(coupsPossibles(p, Etat{positions}, r, std::nullopt) == attendus);
}

TEST_CASE("coupsPossibles compte le pion noir : 20 coups pour 5 pions libres")
{
    const Plateau p = ConstructeurPlateau{}.construire();
    const std::array positions{Case{2, 3}, Case{4, 5}, Case{11, 2}, Case{13, 12}, Case{3, 13}};
    const std::vector<Coup> coups = coupsPossibles(p, Etat{positions}, Regles::pourEdition(Edition::E2013), std::nullopt);
    CHECK(coups.size() == 20);
    CHECK(coups.back() == Coup{Couleur::NOIR, Directions::OUEST});
}

TEST_CASE("le rebond (même pion, direction opposée, juste après) suit l'option de règle")
{
    const Plateau p = ConstructeurPlateau{}.construire();
    const Etat e = rougeEn(Case{3, 5});
    const Coup rebond{Couleur::ROUGE, Directions::OUEST};
    const Coup rougeVersEst{Couleur::ROUGE, Directions::EST};

    const Regles interdit = Regles::pourEdition(Edition::E1999);
    Regles autorise = interdit;
    autorise.rebondAutorise = true;

    const std::vector<Coup> sansRebond = coupsPossibles(p, e, interdit, rougeVersEst);
    CHECK_FALSE(contient(sansRebond, rebond));
    CHECK(contient(sansRebond, Coup{Couleur::ROUGE, Directions::NORD})); // perpendiculaire : permis
    CHECK(sansRebond.size() == coupsPossibles(p, e, interdit, std::nullopt).size() - 1);
    CHECK(contient(coupsPossibles(p, e, autorise, rougeVersEst), rebond));
    // pas un rebond : premier coup, ou un autre pion a bougé juste avant
    CHECK(contient(coupsPossibles(p, e, interdit, std::nullopt), rebond));
    CHECK(contient(coupsPossibles(p, e, interdit, Coup{Couleur::VERT, Directions::EST}), rebond));
}

TEST_CASE("destinationsPossibles : les arrivées d'un pion depuis sa case, une par direction non nulle")
{
    const Plateau p = ConstructeurPlateau{}.construire();
    const Etat e = rougeEn(Case{3, 5});
    const std::vector<Destination> attendues{{Directions::NORD, Case{3, 0}},
                                             {Directions::EST, Case{15, 5}},
                                             {Directions::SUD, Case{3, 15}},
                                             {Directions::OUEST, Case{0, 5}}};
    CHECK(destinationsPossibles(p, e, Couleur::ROUGE, Case{3, 5}) == attendues);
    // contre le bord : la direction nulle n'est pas rendue
    CHECK(destinationsPossibles(p, e, Couleur::ROUGE, Case{0, 5}).size() == 3);
}

TEST_CASE("destinationsPossibles depuis une case supposée : le pion ne se bloque pas contre sa case réelle")
{
    // Défaut du code de l'équipe (confirmé à l'exécution) : simulé en (0,0) vers l'EST, le pion rouge
    // réellement en (5,0) s'arrêtait en (4,0) contre lui-même.
    const Plateau p = ConstructeurPlateau{}.construire();
    const std::array positions{Case{5, 0}, Case{13, 13}, Case{14, 13}, Case{13, 14}};
    const auto destinations = destinationsPossibles(p, Etat{positions}, Couleur::ROUGE, Case{0, 0});
    const auto versEst = std::ranges::find(destinations, Directions::EST, &Destination::direction);
    REQUIRE(versEst != destinations.end());
    CHECK(versEst->arrivee == Case{15, 0});
}

TEST_CASE("destinationsPossibles : rien depuis une case occupée par un autre pion ou dans le bloc central")
{
    const Plateau p = ConstructeurPlateau{}.construire();
    const Etat e = rougeEn(Case{3, 5});
    CHECK(destinationsPossibles(p, e, Couleur::ROUGE, Case{13, 13}).empty()); // le vert y est
    CHECK(destinationsPossibles(p, e, Couleur::ROUGE, Case{7, 7}).empty());
}
