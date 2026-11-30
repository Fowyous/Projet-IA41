// Jugement d'une solution entière (porté de l'ancien moteur, test_verification.cpp et les cas de
// test_diagonales.cpp qui jugent une solution ; décision B10 : une déviation compte comme ricochet).
#include <doctest/doctest.h>

#include <rr/regles/verification.hpp>

#include <array>
#include <vector>

using namespace rr::regles;

namespace {

// Pion rouge en r ; les trois autres dans un coin, loin des trajets testés.
Etat rougeEn(Case r, Case v = Case{13, 13})
{
    const std::array positions{r, v, Case{14, 13}, Case{13, 14}};
    return Etat{positions};
}

const Regles R1999 = Regles::pourEdition(Edition::E1999);
const Regles R2013 = Regles::pourEdition(Edition::E2013);

// Cible rouge dans le coin nord-est (15,0), où un pion s'arrête sur un plateau sans mur intérieur.
const Cible ROUGE_NE = Cible::coloree(Couleur::ROUGE, Forme::CERCLE, Case{15, 0});
constexpr Diagonale MONTANTE_BLEUE{Pente::MONTANTE, Couleur::BLEU};

} // namespace

TEST_CASE("une solution avec ricochet est VALIDE, rang = nombre de coups")
{
    const Plateau p = ConstructeurPlateau{}.construire();
    const std::vector<Coup> coups{{Couleur::ROUGE, Directions::NORD}, {Couleur::ROUGE, Directions::EST}};
    CHECK(verifier(p, rougeEn(Case{3, 5}), ROUGE_NE, coups, R1999) == Verdict{CodeVerdict::VALIDE, 2});
}

TEST_CASE("le pion de la cible finit ailleurs : CIBLE_NON_ATTEINTE, rang = coups joués")
{
    const Plateau p = ConstructeurPlateau{}.construire();
    const Etat e = rougeEn(Case{3, 5});
    const std::vector<Coup> unCoup{{Couleur::ROUGE, Directions::NORD}}; // s'arrête en (3,0)
    CHECK(verifier(p, e, ROUGE_NE, unCoup, R1999) == Verdict{CodeVerdict::CIBLE_NON_ATTEINTE, 1});
    const std::vector<Coup> deux{{Couleur::ROUGE, Directions::SUD}, {Couleur::ROUGE, Directions::EST}}; // (15,15)
    CHECK(verifier(p, e, ROUGE_NE, deux, R1999) == Verdict{CodeVerdict::CIBLE_NON_ATTEINTE, 2});
}

TEST_CASE("un pion d'une autre couleur qui s'arrête sur la cible rouge ne compte pas")
{
    const Plateau p = ConstructeurPlateau{}.construire();
    const std::vector<Coup> coups{{Couleur::VERT, Directions::NORD}, {Couleur::VERT, Directions::EST}};
    CHECK(verifier(p, rougeEn(Case{3, 5}, Case{2, 8}), ROUGE_NE, coups, R1999) ==
          Verdict{CodeVerdict::CIBLE_NON_ATTEINTE, 2});
}

TEST_CASE("arriver sur la cible sans changer d'axe : SANS_RICOCHET")
{
    const Plateau p = ConstructeurPlateau{}.construire();
    const Etat e = rougeEn(Case{15, 5});
    const std::vector<Coup> direct{{Couleur::ROUGE, Directions::NORD}};
    CHECK(verifier(p, e, ROUGE_NE, direct, R1999) == Verdict{CodeVerdict::SANS_RICOCHET, 1});

    // deux déplacements verticaux ne font pas un ricochet (rebond autorisé pour isoler la règle)
    Regles avecRebond = R1999;
    avecRebond.rebondAutorise = true;
    const std::vector<Coup> memeAxe{{Couleur::ROUGE, Directions::SUD}, {Couleur::ROUGE, Directions::NORD}};
    CHECK(verifier(p, e, ROUGE_NE, memeAxe, avecRebond) == Verdict{CodeVerdict::SANS_RICOCHET, 2});

    // sans l'obligation de ricochet, l'arrivée directe est valide
    Regles sansRicochet = R1999;
    sansRicochet.ricochetObligatoire = false;
    CHECK(verifier(p, e, ROUGE_NE, direct, sansRicochet) == Verdict{CodeVerdict::VALIDE, 1});
}

TEST_CASE("le pion déjà sur la cible doit repartir puis revenir avec ricochet ; 0 coup n'est jamais valide")
{
    const Plateau p = ConstructeurPlateau{}.construire();
    const Etat e = rougeEn(Case{15, 0});
    CHECK(verifier(p, e, ROUGE_NE, std::vector<Coup>{}, R1999) == Verdict{CodeVerdict::SANS_RICOCHET, 0});
    // SUD (15,15), OUEST (0,15), NORD (0,0), EST (15,0)
    const std::vector<Coup> tour{{Couleur::ROUGE, Directions::SUD}, {Couleur::ROUGE, Directions::OUEST},
                                 {Couleur::ROUGE, Directions::NORD}, {Couleur::ROUGE, Directions::EST}};
    CHECK(verifier(p, e, ROUGE_NE, tour, R1999) == Verdict{CodeVerdict::VALIDE, 4});
}

TEST_CASE("des coups après l'arrivée réussie : COUPS_EN_TROP, rang = coup d'arrivée")
{
    const Plateau p = ConstructeurPlateau{}.construire();
    const std::vector<Coup> coups{{Couleur::ROUGE, Directions::NORD}, {Couleur::ROUGE, Directions::EST},
                                  {Couleur::ROUGE, Directions::SUD}};
    CHECK(verifier(p, rougeEn(Case{3, 5}), ROUGE_NE, coups, R1999) == Verdict{CodeVerdict::COUPS_EN_TROP, 2});
}

TEST_CASE("2013, exactement N coups (B11) : arriver avant la fin n'est pas une erreur, il faut y finir")
{
    const Plateau p = ConstructeurPlateau{}.construire();
    // NORD (3,0), EST (15,0) : cible atteinte au coup 2 ; SUD (15,15) ; NORD (15,0) : de retour au coup 4
    const std::vector<Coup> quatre{{Couleur::ROUGE, Directions::NORD}, {Couleur::ROUGE, Directions::EST},
                                   {Couleur::ROUGE, Directions::SUD}, {Couleur::ROUGE, Directions::NORD}};
    CHECK(verifier(p, rougeEn(Case{3, 5}), ROUGE_NE, quatre, R2013) == Verdict{CodeVerdict::VALIDE, 4});
    const std::vector<Coup> trois(quatre.begin(), quatre.begin() + 3); // finit en (15,15)
    CHECK(verifier(p, rougeEn(Case{3, 5}), ROUGE_NE, trois, R2013) == Verdict{CodeVerdict::CIBLE_NON_ATTEINTE, 3});
}

TEST_CASE("un coup qui ne déplace pas son pion : COUP_NUL, rang = ce coup")
{
    const Plateau p = ConstructeurPlateau{}.construire();
    const std::vector<Coup> coups{{Couleur::ROUGE, Directions::NORD}, {Couleur::ROUGE, Directions::NORD},
                                  {Couleur::ROUGE, Directions::EST}};
    CHECK(verifier(p, rougeEn(Case{3, 5}), ROUGE_NE, coups, R1999) == Verdict{CodeVerdict::COUP_NUL, 2});
}

TEST_CASE("un rebond : REBOND_INTERDIT si les règles l'interdisent")
{
    const Plateau p = ConstructeurPlateau{}.construire();
    const Etat e = rougeEn(Case{3, 5});
    const std::vector<Coup> rebond{{Couleur::ROUGE, Directions::NORD}, {Couleur::ROUGE, Directions::SUD}};
    CHECK(verifier(p, e, ROUGE_NE, rebond, R1999) == Verdict{CodeVerdict::REBOND_INTERDIT, 2});
    CHECK(verifier(p, e, ROUGE_NE, rebond, R2013) == Verdict{CodeVerdict::CIBLE_NON_ATTEINTE, 2}); // autorisé
    // un autre pion a bougé entre les deux : ce n'est pas un rebond
    const std::vector<Coup> entrecoupe{{Couleur::ROUGE, Directions::NORD}, {Couleur::VERT, Directions::NORD},
                                       {Couleur::ROUGE, Directions::SUD}};
    CHECK(verifier(p, e, ROUGE_NE, entrecoupe, R1999) == Verdict{CodeVerdict::CIBLE_NON_ATTEINTE, 3});
}

TEST_CASE("vortex : n'importe quel pion convient, chacun avec son propre ricochet")
{
    const Plateau p = ConstructeurPlateau{}.construire();
    const Cible vortex = Cible::vortex(Case{15, 0});
    const std::vector<Coup> vert{{Couleur::VERT, Directions::NORD}, {Couleur::VERT, Directions::EST}};
    CHECK(verifier(p, rougeEn(Case{3, 5}, Case{2, 8}), vortex, vert, R1999) == Verdict{CodeVerdict::VALIDE, 2});

    // le rouge fait un ricochet ; le vert monte tout droit sur le vortex : le ricochet du rouge ne compte pas
    const std::vector<Coup> coups{{Couleur::ROUGE, Directions::SUD}, {Couleur::ROUGE, Directions::EST},
                                  {Couleur::VERT, Directions::NORD}};
    CHECK(verifier(p, rougeEn(Case{3, 5}, Case{15, 5}), vortex, coups, R1999) ==
          Verdict{CodeVerdict::SANS_RICOCHET, 3});
}

TEST_CASE("2013 : un coup qui finirait sur une barrière est refusé comme un coup nul")
{
    ConstructeurPlateau c;
    c.ajouterDiagonale(Case{3, 3}, MONTANTE_BLEUE);
    c.ajouterMur(Case{3, 3}, Directions::EST);
    const std::vector<Coup> coups{{Couleur::ROUGE, Directions::NORD}};
    CHECK(verifier(c.construire(), rougeEn(Case{3, 5}), ROUGE_NE, coups, R2013) == Verdict{CodeVerdict::COUP_NUL, 1});
}

TEST_CASE("2013 : une déviation par une barrière compte comme ricochet (décision B10)")
{
    ConstructeurPlateau c;
    c.ajouterDiagonale(Case{3, 3}, MONTANTE_BLEUE); // NORD → EST : le rouge finit en (15,3)
    const Cible cible = Cible::coloree(Couleur::ROUGE, Forme::CERCLE, Case{15, 3});
    const std::vector<Coup> coups{{Couleur::ROUGE, Directions::NORD}};
    CHECK(verifier(c.construire(), rougeEn(Case{3, 5}), cible, coups, R1999) == Verdict{CodeVerdict::VALIDE, 1});
}

TEST_CASE("2013 : le rebond se juge sur la direction d'arrivée du coup précédent")
{
    ConstructeurPlateau c;
    c.ajouterDiagonale(Case{3, 3}, MONTANTE_BLEUE); // NORD → EST : le rouge arrive en (15,3) vers l'EST
    const Plateau p = c.construire();
    const Cible loin = Cible::coloree(Couleur::ROUGE, Forme::CERCLE, Case{0, 0});
    Regles sansRebond = R2013;
    sansRebond.rebondAutorise = false;

    const std::vector<Coup> versOuest{{Couleur::ROUGE, Directions::NORD}, {Couleur::ROUGE, Directions::OUEST}};
    CHECK(verifier(p, rougeEn(Case{3, 5}), loin, versOuest, sansRebond) == Verdict{CodeVerdict::REBOND_INTERDIT, 2});
    const std::vector<Coup> versSud{{Couleur::ROUGE, Directions::NORD}, {Couleur::ROUGE, Directions::SUD}};
    CHECK(verifier(p, rougeEn(Case{3, 5}), loin, versSud, sansRebond) == Verdict{CodeVerdict::CIBLE_NON_ATTEINTE, 2});
}
