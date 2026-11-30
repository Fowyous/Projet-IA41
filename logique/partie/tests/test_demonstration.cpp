// Démonstration : coups acceptés ou refusés, réussite, échec, annonceur suivant (livrets ; décisions B4, B10, B11).
#include "aide.hpp"

using namespace aide;

namespace {

// Partie simple, annonces données dans l'ordre (joueur, coups), sablier fini à 61 s.
EtatPartie enDemonstration(std::vector<std::pair<int, int>> annonces, Edition edition = Edition::E1999,
                           ReglagesChrono chrono = ReglagesChrono::classique())
{
    EtatPartie e = partieSimple(3, chrono, edition);
    int t = 1;
    for (const auto& [joueur, coups] : annonces)
        e = ok(e, a(Duree{t++ * 1000}), Annoncer{joueur, coups});
    e = ok(e, a(Duree{1000 + chrono.sablier.count()}), Tic{});
    REQUIRE(e.manche.phase == Phase::DEMONSTRATION);
    return e;
}

} // namespace

TEST_CASE("1999 : réussite en moins de coups que l'annonce : jeton gagné, pions laissés en place, trajet rendu")
{
    EtatPartie e = enDemonstration({{0, 3}});
    const Resultat r1 = appliquer(e, a(62s), Deplacer{0, ROUGE_NORD});
    REQUIRE_FALSE(r1.refus.has_value());
    CHECK(r1.trajet == std::vector<Segment>{{Case{3, 5}, Case{3, 0}, Directions::NORD}});
    e = ok(r1.etat, a(63s), Deplacer{std::nullopt, ROUGE_EST}); // sans joueur : l'annonceur courant
    CHECK(e.manche.phase == Phase::RESULTAT);
    CHECK(e.manche.gagnant == 0);
    CHECK(e.manche.coups.size() == 2);
    REQUIRE(e.joueurs[0].jetons.size() == 1);
    CHECK(e.joueurs[0].jetons[0] == e.manche.cible);
    CHECK(e.pions.position(Couleur::ROUGE) == Case{15, 0});
}

TEST_CASE("coups refusés en démonstration : ni joués ni comptés")
{
    const EtatPartie e = enDemonstration({{0, 5}});
    SUBCASE("seul l'annonceur courant déplace")
    {
        refuse(e, a(62s), Deplacer{1, ROUGE_NORD}, CodeRefus::PAS_TON_TOUR);
    }
    SUBCASE("pion absent de l'édition (le noir en 1999)")
    {
        refuse(e, a(62s), Deplacer{0, Coup{Couleur::NOIR, Directions::NORD}}, CodeRefus::PION_INCONNU);
    }
    SUBCASE("coup qui ne déplace pas le pion")
    {
        const EtatPartie f = ok(e, a(62s), Deplacer{0, ROUGE_NORD});
        const Resultat r = refuse(f, a(63s), Deplacer{0, ROUGE_NORD}, CodeRefus::DEPLACEMENT_IMPOSSIBLE);
        CHECK(r.etat.manche.coups.size() == 1);
        CHECK(r.trajet.empty());
    }
    SUBCASE("rebond interdit en 1999")
    {
        const EtatPartie f = ok(e, a(62s), Deplacer{0, ROUGE_NORD});
        refuse(f, a(63s), Deplacer{0, ROUGE_SUD}, CodeRefus::REBOND_INTERDIT);
    }
    SUBCASE("hors de la démonstration")
    {
        refuse(partieSimple(), a(1s), Deplacer{0, ROUGE_NORD}, CodeRefus::PHASE_INTERDITE);
    }
}

TEST_CASE("annonce atteinte sans réussite : échec, pions remis au départ, l'annonceur suivant démontre et gagne")
{
    EtatPartie e = enDemonstration({{0, 1}, {1, 2}});
    REQUIRE(e.manche.annonceurs == std::vector<int>{0, 1});
    e = ok(e, a(62s), Deplacer{0, ROUGE_NORD}); // 1 coup sur 1, pas sur la cible : échec
    CHECK(e.manche.phase == Phase::DEMONSTRATION);
    CHECK(e.manche.annonceurs == std::vector<int>{1});
    CHECK(e.manche.coups.empty());
    CHECK(e.pions == e.manche.depart);

    e = ok(e, a(63s), Deplacer{1, ROUGE_NORD});
    e = ok(e, a(64s), Deplacer{1, ROUGE_EST});
    CHECK(e.manche.phase == Phase::RESULTAT);
    CHECK(e.manche.gagnant == 1);
}

TEST_CASE("plus d'annonceur après un échec : pions remis, résultat sans gagnant, la cible retourne dans la pioche")
{
    EtatPartie e = enDemonstration({{0, 1}});
    const std::size_t pioche = e.pioche.size();
    e = ok(e, a(62s), Deplacer{0, ROUGE_NORD});
    CHECK(e.manche.phase == Phase::RESULTAT);
    CHECK_FALSE(e.manche.gagnant.has_value());
    CHECK(e.pions == e.manche.depart);
    CHECK(e.pioche.size() == pioche + 1);
}

TEST_CASE("abandon : seul l'annonceur courant abandonne, l'annonceur suivant prend la main")
{
    EtatPartie e = enDemonstration({{0, 3}, {1, 4}});
    e = ok(e, a(62s), Deplacer{0, ROUGE_NORD});
    refuse(e, a(63s), Abandonner{1}, CodeRefus::PAS_TON_TOUR);
    e = ok(e, a(63s), Abandonner{0});
    CHECK(e.manche.annonceurs == std::vector<int>{1});
    CHECK(e.pions == e.manche.depart);
    CHECK(e.manche.coups.empty());
}

TEST_CASE("Rapide : 60 s de démonstration, comptées depuis le début de chaque démonstration")
{
    EtatPartie e = enDemonstration({{0, 3}, {1, 4}}, Edition::E1999, ReglagesChrono::rapide());
    const Instant debut = e.manche.finSablier.value();
    CHECK(e.manche.finDemo == debut + Duree{60s});
    e = ok(e, debut + Duree{60s}, Tic{}); // le premier n'a rien fait : échec, le second a 60 s à lui
    CHECK(e.manche.annonceurs == std::vector<int>{1});
    CHECK(e.manche.finDemo == debut + Duree{120s});
}

TEST_CASE("cibles : un pion d'une autre couleur sur la cible ne gagne pas ; le vortex accepte tous les pions")
{
    SUBCASE("pion d'une autre couleur")
    {
        EtatPartie e = enDemonstration({{0, 2}});
        e.pions = e.pions.deplace(Couleur::VERT, Case{3, 6}).deplace(Couleur::ROUGE, Case{1, 9});
        e.manche.depart = e.pions;
        e = ok(e, a(62s), Deplacer{0, Coup{Couleur::VERT, Directions::NORD}}); // (3,0)
        e = ok(e, a(63s), Deplacer{0, Coup{Couleur::VERT, Directions::EST}});  // (15,0), cible rouge
        CHECK(e.manche.phase == Phase::RESULTAT);
        CHECK_FALSE(e.manche.gagnant.has_value());
    }
    SUBCASE("vortex")
    {
        EtatPartie e = enDemonstration({{0, 2}});
        e.manche.cible = Cible::vortex(Case{15, 0});
        e.pions = e.pions.deplace(Couleur::VERT, Case{3, 6}).deplace(Couleur::ROUGE, Case{1, 9});
        e.manche.depart = e.pions;
        e = ok(e, a(62s), Deplacer{0, Coup{Couleur::VERT, Directions::NORD}});
        e = ok(e, a(63s), Deplacer{0, Coup{Couleur::VERT, Directions::EST}});
        CHECK(e.manche.gagnant == 0);
    }
}

TEST_CASE("2013, exactement : arrivé trop tôt, le joueur continue et doit finir sur la cible au N-ième coup (B11)")
{
    SUBCASE("il repart et revient pile au 4e coup : réussite")
    {
        EtatPartie e = enDemonstration({{0, 4}}, Edition::E2013);
        e = ok(e, a(62s), Deplacer{0, ROUGE_NORD});
        e = ok(e, a(63s), Deplacer{0, ROUGE_EST}); // sur la cible au 2e coup : pas encore gagné
        CHECK(e.manche.phase == Phase::DEMONSTRATION);
        e = ok(e, a(64s), Deplacer{0, ROUGE_SUD});  // (15,15)
        e = ok(e, a(65s), Deplacer{0, ROUGE_NORD}); // (15,0) au 4e coup ; le rebond est permis en 2013
        CHECK(e.manche.phase == Phase::RESULTAT);
        CHECK(e.manche.gagnant == 0);
    }
    SUBCASE("il n'y est plus au dernier coup : échec")
    {
        EtatPartie e = enDemonstration({{0, 3}}, Edition::E2013);
        e = ok(e, a(62s), Deplacer{0, ROUGE_NORD});
        e = ok(e, a(63s), Deplacer{0, ROUGE_EST});
        e = ok(e, a(64s), Deplacer{0, ROUGE_SUD});
        CHECK(e.manche.phase == Phase::RESULTAT);
        CHECK_FALSE(e.manche.gagnant.has_value());
    }
    SUBCASE("en 1999, la même arrivée au 2e coup gagne aussitôt")
    {
        EtatPartie e = enDemonstration({{0, 4}});
        e = ok(e, a(62s), Deplacer{0, ROUGE_NORD});
        e = ok(e, a(63s), Deplacer{0, ROUGE_EST});
        CHECK(e.manche.gagnant == 0);
    }
}

TEST_CASE("arrivée sans ricochet : pas de réussite, la démonstration continue")
{
    EtatPartie e = enDemonstration({{0, 3}});
    e.pions = e.pions.deplace(Couleur::ROUGE, Case{15, 5});
    e.manche.depart = e.pions;
    e = ok(e, a(62s), Deplacer{0, ROUGE_NORD}); // tout droit sur (15,0)
    CHECK(e.manche.phase == Phase::DEMONSTRATION);
    CHECK(e.manche.coups.size() == 1);
}
