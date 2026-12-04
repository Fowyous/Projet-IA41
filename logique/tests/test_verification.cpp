// Jugement d'une solution entière hors partie (verifierSolution). Porté des tests de vérification de la logique
// précédente : une déviation par une barrière compte comme ricochet.
#include <doctest/doctest.h>

#include "Verification.h"

#include <vector>

namespace {

// Pion rouge en (rx,ry) ; les trois autres dans un coin, loin des trajets testés.
Plateaux rougeEn(int rx, int ry, int vx = 13, int vy = 13, Plateaux p = Plateaux())
{
    p.placerPion(rx, ry, Pion(Couleur::ROUGE));
    p.placerPion(vx, vy, Pion(Couleur::VERT));
    p.placerPion(14, 13, Pion(Couleur::BLEU));
    p.placerPion(13, 14, Pion(Couleur::JAUNE));
    return p;
}

const Regles R1999 = Regles::pourEdition(Edition::E1999);
const Regles R2013 = Regles::pourEdition(Edition::E2013);

// Cible rouge dans le coin nord-est (15,0), où un pion s'arrête sur un plateau sans mur intérieur.
const CiblePlacee ROUGE_NE{15, 0, Cible(Couleur::ROUGE, Forme::CERCLE)};
const Diagonale MONTANTE_BLEUE{Pente::MONTANTE, Couleur::BLEU};

Verdict v(CodeVerdict code, int rang) { return Verdict{code, rang}; }

} // namespace

TEST_CASE("une solution avec ricochet est VALIDE, rang = nombre de mouvements")
{
    CHECK(verifierSolution(rougeEn(3, 5), ROUGE_NE, {{Couleur::ROUGE, NORD}, {Couleur::ROUGE, EST}}, R1999) ==
          v(CodeVerdict::VALIDE, 2));
}

TEST_CASE("le pion de la cible finit ailleurs : CIBLE_NON_ATTEINTE, rang = mouvements joués")
{
    const Plateaux p = rougeEn(3, 5);
    CHECK(verifierSolution(p, ROUGE_NE, {{Couleur::ROUGE, NORD}}, R1999) == v(CodeVerdict::CIBLE_NON_ATTEINTE, 1));
    CHECK(verifierSolution(p, ROUGE_NE, {{Couleur::ROUGE, SUD}, {Couleur::ROUGE, EST}}, R1999) ==
          v(CodeVerdict::CIBLE_NON_ATTEINTE, 2));
}

TEST_CASE("un pion d'une autre couleur qui s'arrête sur la cible rouge ne compte pas")
{
    CHECK(verifierSolution(rougeEn(3, 5, 2, 8), ROUGE_NE, {{Couleur::VERT, NORD}, {Couleur::VERT, EST}}, R1999) ==
          v(CodeVerdict::CIBLE_NON_ATTEINTE, 2));
}

TEST_CASE("arriver sur la cible sans changer d'axe : SANS_RICOCHET")
{
    const Plateaux p = rougeEn(15, 5);
    CHECK(verifierSolution(p, ROUGE_NE, {{Couleur::ROUGE, NORD}}, R1999) == v(CodeVerdict::SANS_RICOCHET, 1));

    Regles avecRebond = R1999; // deux mouvements verticaux ne font pas un ricochet
    avecRebond.rebondAutorise = true;
    CHECK(verifierSolution(p, ROUGE_NE, {{Couleur::ROUGE, SUD}, {Couleur::ROUGE, NORD}}, avecRebond) ==
          v(CodeVerdict::SANS_RICOCHET, 2));

    Regles sansRicochet = R1999;
    sansRicochet.ricochetObligatoire = false;
    CHECK(verifierSolution(p, ROUGE_NE, {{Couleur::ROUGE, NORD}}, sansRicochet) == v(CodeVerdict::VALIDE, 1));
}

TEST_CASE("le pion déjà sur la cible doit repartir puis revenir avec ricochet ; 0 mouvement n'est jamais valide")
{
    const Plateaux p = rougeEn(15, 0);
    CHECK(verifierSolution(p, ROUGE_NE, {}, R1999) == v(CodeVerdict::SANS_RICOCHET, 0));
    CHECK(verifierSolution(p, ROUGE_NE,
                           {{Couleur::ROUGE, SUD}, {Couleur::ROUGE, OUEST}, {Couleur::ROUGE, NORD},
                            {Couleur::ROUGE, EST}},
                           R1999) == v(CodeVerdict::VALIDE, 4));
}

TEST_CASE("1999 : des mouvements après l'arrivée réussie : COUPS_EN_TROP, rang = mouvement d'arrivée")
{
    CHECK(verifierSolution(rougeEn(3, 5), ROUGE_NE,
                           {{Couleur::ROUGE, NORD}, {Couleur::ROUGE, EST}, {Couleur::ROUGE, SUD}}, R1999) ==
          v(CodeVerdict::COUPS_EN_TROP, 2));
}

TEST_CASE("2013, exactement N mouvements : arriver avant la fin n'est pas une erreur, il faut y finir")
{
    const std::vector<Mouvement> quatre{
        {Couleur::ROUGE, NORD}, {Couleur::ROUGE, EST}, {Couleur::ROUGE, SUD}, {Couleur::ROUGE, NORD}};
    CHECK(verifierSolution(rougeEn(3, 5), ROUGE_NE, quatre, R2013) == v(CodeVerdict::VALIDE, 4));
    const std::vector<Mouvement> trois(quatre.begin(), quatre.begin() + 3); // finit en (15,15)
    CHECK(verifierSolution(rougeEn(3, 5), ROUGE_NE, trois, R2013) == v(CodeVerdict::CIBLE_NON_ATTEINTE, 3));
}

TEST_CASE("un mouvement qui ne déplace pas son pion : COUP_NUL ; un pion absent : PION_INCONNU")
{
    CHECK(verifierSolution(rougeEn(3, 5), ROUGE_NE,
                           {{Couleur::ROUGE, NORD}, {Couleur::ROUGE, NORD}, {Couleur::ROUGE, EST}}, R1999) ==
          v(CodeVerdict::COUP_NUL, 2));
    CHECK(verifierSolution(rougeEn(3, 5), ROUGE_NE, {{Couleur::ROUGE, NORD}, {Couleur::NOIR, EST}}, R1999) ==
          v(CodeVerdict::PION_INCONNU, 2));
}

TEST_CASE("un rebond : REBOND_INTERDIT si les règles l'interdisent")
{
    const Plateaux p = rougeEn(3, 5);
    const std::vector<Mouvement> rebond{{Couleur::ROUGE, NORD}, {Couleur::ROUGE, SUD}};
    CHECK(verifierSolution(p, ROUGE_NE, rebond, R1999) == v(CodeVerdict::REBOND_INTERDIT, 2));
    CHECK(verifierSolution(p, ROUGE_NE, rebond, R2013) == v(CodeVerdict::CIBLE_NON_ATTEINTE, 2));
    // un autre pion a bougé entre les deux : ce n'est pas un rebond
    CHECK(verifierSolution(p, ROUGE_NE, {{Couleur::ROUGE, NORD}, {Couleur::VERT, NORD}, {Couleur::ROUGE, SUD}},
                           R1999) == v(CodeVerdict::CIBLE_NON_ATTEINTE, 3));
}

TEST_CASE("vortex : n'importe quel pion convient, chacun avec son propre ricochet")
{
    const CiblePlacee vortex{15, 0, Cible::vortex()};
    CHECK(verifierSolution(rougeEn(3, 5, 2, 8), vortex, {{Couleur::VERT, NORD}, {Couleur::VERT, EST}}, R1999) ==
          v(CodeVerdict::VALIDE, 2));
    // le rouge fait un ricochet ; le vert monte tout droit sur le vortex : le ricochet du rouge ne compte pas
    CHECK(verifierSolution(rougeEn(3, 5, 15, 5), vortex,
                           {{Couleur::ROUGE, SUD}, {Couleur::ROUGE, EST}, {Couleur::VERT, NORD}},
                           R1999) == v(CodeVerdict::SANS_RICOCHET, 3));
}

TEST_CASE("2013 : un mouvement qui finirait sur une barrière est refusé comme un coup nul")
{
    Plateaux p;
    p.ajouterDiagonale(3, 3, MONTANTE_BLEUE);
    p.ajouterMur(3, 3, EST);
    CHECK(verifierSolution(rougeEn(3, 5, 13, 13, p), ROUGE_NE, {{Couleur::ROUGE, NORD}}, R2013) ==
          v(CodeVerdict::COUP_NUL, 1));
}

TEST_CASE("2013 : une déviation par une barrière compte comme ricochet")
{
    Plateaux p;
    p.ajouterDiagonale(3, 3, MONTANTE_BLEUE); // NORD → EST : le rouge finit en (15,3)
    const CiblePlacee cible{15, 3, Cible(Couleur::ROUGE, Forme::CERCLE)};
    CHECK(verifierSolution(rougeEn(3, 5, 13, 13, p), cible, {{Couleur::ROUGE, NORD}}, R1999) ==
          v(CodeVerdict::VALIDE, 1));
}

TEST_CASE("2013 : le rebond se juge sur la direction d'arrivée du mouvement précédent")
{
    Plateaux p;
    p.ajouterDiagonale(3, 3, MONTANTE_BLEUE); // NORD → EST : le rouge arrive en (15,3) vers l'EST
    const Plateaux depart = rougeEn(3, 5, 13, 13, p);
    const CiblePlacee loin{0, 0, Cible(Couleur::ROUGE, Forme::CERCLE)};
    Regles sansRebond = R2013;
    sansRebond.rebondAutorise = false;
    CHECK(verifierSolution(depart, loin, {{Couleur::ROUGE, NORD}, {Couleur::ROUGE, OUEST}}, sansRebond) ==
          v(CodeVerdict::REBOND_INTERDIT, 2));
    CHECK(verifierSolution(depart, loin, {{Couleur::ROUGE, NORD}, {Couleur::ROUGE, SUD}}, sansRebond) ==
          v(CodeVerdict::CIBLE_NON_ATTEINTE, 2));
}
