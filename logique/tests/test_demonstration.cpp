// Démonstration : coups acceptés ou refusés, réussite, échec, joueur suivant (livrets 1999 et 2013). Porté des
// tests du déroulement de la logique précédente.

#include "banc.h"

#include <utility>

namespace {

// Annonces données dans l'ordre (joueur, nombre), une par seconde à partir de 1 s, puis fin du sablier.
void enDemonstration(Banc& b, std::vector<std::pair<int, int>> annonces)
{
    int t = 1;
    for (const auto& [joueur, n] : annonces) {
        b.a(ms{1000 * t++});
        REQUIRE_FALSE(b.annoncer(joueur, n));
    }
    b.a(ms{1000} + b.jeux.getReglagesChrono().sablier);
    REQUIRE(b.etat() == choixRoute);
}

} // namespace

TEST_CASE("1999 : réussite en moins de mouvements que l'annonce : jeton gagné, pions laissés en place")
{
    Banc b;
    enDemonstration(b, {{0, 3}});
    b.a(62s);
    CHECK_FALSE(b.jouer(0, {ROUGE_NORD}));
    CHECK(b.jeux.getDernierTrajet() == std::vector<Segment>{{3, 5, 3, 0, NORD}});
    CHECK_FALSE(b.jouer(0, {ROUGE_EST}));
    CHECK(b.etat() == attendreTour);
    CHECK(b.tour().getGagnant() == b.j[0]);
    CHECK(b.tour().getMouvementsJoues().size() == 2);
    CHECK(b.jeux.getJetons(*b.j[0]) == 1);
    CHECK(b.position(Couleur::ROUGE) == XY{15, 0});
}

TEST_CASE("toute la solution en un seul coup : chaque mouvement est jugé")
{
    Banc b;
    enDemonstration(b, {{0, 3}});
    CHECK_FALSE(b.jouer(0, {ROUGE_NORD, ROUGE_EST}));
    CHECK(b.tour().getGagnant() == b.j[0]);
}

TEST_CASE("coups refusés en démonstration : ni joués ni comptés")
{
    Banc b;
    enDemonstration(b, {{0, 5}});
    CHECK(b.jouer(1, {ROUGE_NORD}) == CodeRegle::PAS_TON_TOUR);
    CHECK(b.jouer(0, {{Couleur::NOIR, NORD}}) == CodeRegle::PION_INCONNU);
    CHECK(b.jouer(0, {}) == CodeRegle::DEPLACEMENT_IMPOSSIBLE);
    REQUIRE_FALSE(b.jouer(0, {ROUGE_NORD}));
    CHECK(b.jouer(0, {ROUGE_NORD}) == CodeRegle::DEPLACEMENT_IMPOSSIBLE); // contre le bord
    CHECK(b.jouer(0, {ROUGE_SUD}) == CodeRegle::REBOND_INTERDIT);         // 1999
    CHECK(b.jouer(0, {ROUGE_OUEST, ROUGE_EST, ROUGE_SUD, ROUGE_OUEST, ROUGE_NORD}) == CodeRegle::MOUVEMENTS_EN_TROP);
    CHECK(b.tour().getMouvementsJoues().size() == 1);
    CHECK(b.annoncer(1, 3) == CodeRegle::PHASE_INTERDITE);
}

TEST_CASE("un chemin hors de la démonstration est refusé")
{
    Banc b;
    CHECK(b.jouer(0, {ROUGE_NORD}) == CodeRegle::PHASE_INTERDITE);
}

TEST_CASE("annonce atteinte sans réussite : échec, pions remis, le joueur suivant démontre et gagne")
{
    Banc b;
    enDemonstration(b, {{0, 1}, {1, 2}});
    REQUIRE(b.ordre() == std::vector<int>{0, 1});
    b.jouer(0, {ROUGE_NORD}); // 1 sur 1, pas sur la cible : échec
    CHECK(b.etat() == choixRoute);
    CHECK(b.ordre() == std::vector<int>{1});
    CHECK(b.tour().getMouvementsJoues().empty());
    CHECK(b.jeux.getPlateau() == b.jeux.getPlateauDebutTour());
    CHECK_FALSE(b.jouer(1, {ROUGE_NORD, ROUGE_EST}));
    CHECK(b.tour().getGagnant() == b.j[1]);
}

TEST_CASE("plus personne après un échec : pions remis, résultat sans gagnant, la cible reste à gagner")
{
    Banc b;
    enDemonstration(b, {{0, 1}});
    b.jouer(0, {ROUGE_NORD});
    CHECK(b.etat() == attendreTour);
    CHECK(b.tour().getGagnant() == nullptr);
    CHECK(b.jeux.getPlateau() == b.jeux.getPlateauDebutTour());
}

TEST_CASE("abandon : le joueur suivant prend la main, pions remis")
{
    Banc b;
    enDemonstration(b, {{0, 3}, {1, 4}});
    b.jouer(0, {ROUGE_NORD});
    b.jeux.abandonnerDemonstration();
    CHECK(b.ordre() == std::vector<int>{1});
    CHECK(b.tour().getDemonstrateur() == b.j[1]);
    CHECK(b.jeux.getPlateau() == b.jeux.getPlateauDebutTour());
}

TEST_CASE("Rapide : 60 s de démonstration, comptées depuis le début de chaque démonstration")
{
    Banc b(3, ReglagesChrono::rapide());
    enDemonstration(b, {{0, 3}, {1, 4}});
    const ms debut = *b.tour().getDebutDemonstration();
    CHECK(b.jeux.prochaineEcheance() == debut + ms{60s});
    b.a(debut + ms{60s}); // le premier n'a rien fait : échec ; le second a 60 s à lui
    CHECK(b.ordre() == std::vector<int>{1});
    CHECK(b.jeux.prochaineEcheance() == debut + ms{120s});
}

TEST_CASE("cibles : un pion d'une autre couleur sur la cible ne gagne pas ; le vortex accepte tous les pions")
{
    for (const bool vortex : {false, true}) {
        CAPTURE(vortex);
        Plateaux p;
        p.placerCible(15, 0, vortex ? Cible::vortex(false) : Cible(Couleur::ROUGE, Forme::CERCLE, false));
        p.placerPion(1, 9, Pion(Couleur::ROUGE));
        p.placerPion(3, 6, Pion(Couleur::VERT));
        p.placerPion(14, 13, Pion(Couleur::BLEU));
        p.placerPion(13, 14, Pion(Couleur::JAUNE));
        Banc b(3, ReglagesChrono::classique(), Edition::E1999, p);
        enDemonstration(b, {{0, 2}});
        CHECK_FALSE(b.jouer(0, {{Couleur::VERT, NORD}, {Couleur::VERT, EST}})); // le vert finit en (15,0)
        CHECK(b.etat() == attendreTour);
        CHECK((b.tour().getGagnant() == b.j[0]) == vortex);
    }
}

TEST_CASE("2013, exactement : arrivé trop tôt, le joueur continue et doit finir sur la cible au dernier mouvement")
{
    SUBCASE("il repart et revient pile au 4e mouvement : réussite")
    {
        Banc b(3, ReglagesChrono::classique(), Edition::E2013);
        enDemonstration(b, {{0, 4}});
        b.jouer(0, {ROUGE_NORD, ROUGE_EST}); // sur la cible au 2e : pas encore gagné
        CHECK(b.etat() == choixRoute);
        b.jouer(0, {ROUGE_SUD, ROUGE_NORD}); // le rebond est permis en 2013
        CHECK(b.tour().getGagnant() == b.j[0]);
    }
    SUBCASE("il n'y est plus au dernier mouvement : échec")
    {
        Banc b(3, ReglagesChrono::classique(), Edition::E2013);
        enDemonstration(b, {{0, 3}});
        b.jouer(0, {ROUGE_NORD, ROUGE_EST, ROUGE_SUD});
        CHECK(b.etat() == attendreTour);
        CHECK(b.tour().getGagnant() == nullptr);
    }
    SUBCASE("en 1999, la même arrivée au 2e mouvement gagne aussitôt, le reste du chemin n'est pas joué")
    {
        Banc b;
        enDemonstration(b, {{0, 4}});
        b.jouer(0, {ROUGE_NORD, ROUGE_EST, ROUGE_SUD});
        CHECK(b.tour().getGagnant() == b.j[0]);
        CHECK(b.position(Couleur::ROUGE) == XY{15, 0});
    }
}

TEST_CASE("arrivée sans ricochet : pas de réussite, la démonstration continue")
{
    Banc b(3, ReglagesChrono::classique(), Edition::E1999,
           Banc::avecPion(Banc::plateauDuBanc(Edition::E1999), Couleur::ROUGE, 15, 5));
    enDemonstration(b, {{0, 3}});
    CHECK_FALSE(b.jouer(0, {ROUGE_NORD})); // tout droit sur (15,0)
    CHECK(b.etat() == choixRoute);
    CHECK(b.tour().getMouvementsJoues().size() == 1);
}
