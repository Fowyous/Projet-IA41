// Résultat, manche suivante, fin de partie, pause et arrêt (livrets ; décision B12).
#include "aide.hpp"

using namespace aide;

namespace {

// Partie simple gagnée par le joueur 0 en 2 coups ; RÉSULTAT à 63 s.
EtatPartie apresReussite(int nbJoueurs = 3)
{
    EtatPartie e = partieSimple(nbJoueurs);
    e = ok(e, a(1s), Annoncer{0, 2});
    e = ok(e, a(61s), Tic{});
    e = ok(e, a(62s), Deplacer{0, ROUGE_NORD});
    e = ok(e, a(63s), Deplacer{0, ROUGE_EST});
    REQUIRE(e.manche.phase == Phase::RESULTAT);
    return e;
}

} // namespace

TEST_CASE("RÉSULTAT : manche suivante sur Suivante, ou d'elle-même 15 s après (Classique) ; pions laissés en place")
{
    const EtatPartie e = apresReussite();
    const std::size_t pioche = e.pioche.size();
    SUBCASE("Suivante")
    {
        const EtatPartie f = ok(e, a(64s), Suivante{});
        CHECK(f.manche.phase == Phase::REFLEXION);
        CHECK(f.manche.numero == 2);
        CHECK(f.manche.debut == a(64s));
        CHECK(f.manche.annonces.empty());
        CHECK(f.pions.position(Couleur::ROUGE) == Case{15, 0});
        CHECK(f.manche.depart == f.pions);
        CHECK(f.pioche.size() == pioche - 1);
    }
    SUBCASE("échéance")
    {
        CHECK(ok(e, a(77s), Tic{}).manche.phase == Phase::RESULTAT);
        const EtatPartie f = ok(e, a(78s), Tic{});
        CHECK(f.manche.phase == Phase::REFLEXION);
        CHECK(f.manche.debut == a(78s));
    }
    refuse(e, a(64s), Annoncer{1, 3}, CodeRefus::PHASE_INTERDITE);
}

TEST_CASE("2 joueurs : le 8e jeton termine la partie au passage à la manche suivante, avec le classement")
{
    EtatPartie e = apresReussite(2);
    for (int i = 0; i < 7; ++i) // 7 jetons déjà gagnés avant : celui-ci est le 8e
        e.joueurs[0].jetons.push_back(e.pioche[static_cast<std::size_t>(i)]);
    const EtatPartie f = ok(e, a(64s), Suivante{});
    CHECK(f.manche.phase == Phase::FIN);
    const auto c = classement(f);
    REQUIRE(c.size() == 2);
    CHECK(c[0] == Classement{0, 8, 1});
    CHECK(c[1] == Classement{1, 0, 2});
}

TEST_CASE("pioche vide : fin de partie ; égalité de jetons = victoire partagée (même rang)")
{
    EtatPartie e = apresReussite(5);
    e.pioche.clear();
    e.joueurs[2].jetons = e.joueurs[0].jetons; // 1 jeton chacun pour les joueurs 0 et 2
    const EtatPartie f = ok(e, a(64s), Suivante{});
    CHECK(f.manche.phase == Phase::FIN);
    const auto c = classement(f);
    REQUIRE(c.size() == 5);
    CHECK(c[0] == Classement{0, 1, 1});
    CHECK(c[1] == Classement{2, 1, 1});
    CHECK(c[2] == Classement{1, 0, 3});
}

TEST_CASE("pause pendant le sablier : aucune seconde perdue, échéances décalées de la durée de la pause")
{
    EtatPartie e = ok(partie(), a(10s), Annoncer{0, 5}); // fin du sablier à 70 s
    e = ok(e, a(40s), Pause{});
    CHECK(e.debutPause == a(40s));
    CHECK_FALSE(prochaineEcheance(e).has_value());
    e = ok(e, a(100s), Tic{}); // en pause : rien ne tombe
    CHECK(e.manche.phase == Phase::SABLIER);
    e = ok(e, a(130s), Reprendre{});
    CHECK(e.manche.finSablier == a(160s)); // 70 s + 90 s de pause
    CHECK(ok(e, a(160s), Tic{}).manche.phase == Phase::DEMONSTRATION);
}

TEST_CASE("pause pendant la réflexion : le sablier automatique est décalé lui aussi")
{
    EtatPartie e = ok(partie(), a(100s), Pause{});
    e = ok(e, a(160s), Reprendre{});
    CHECK(prochaineEcheance(e) == a(360s));
}

TEST_CASE("pendant la pause, seuls Reprendre et Terminer sont acceptés")
{
    const EtatPartie e = ok(partie(), a(10s), Pause{});
    refuse(e, a(11s), Annoncer{0, 5}, CodeRefus::EN_PAUSE);
    refuse(e, a(11s), Suivante{}, CodeRefus::EN_PAUSE);
    refuse(e, a(11s), Pause{}, CodeRefus::DEJA_EN_PAUSE);
    refuse(partie(), a(11s), Reprendre{}, CodeRefus::PAS_EN_PAUSE);
    CHECK(ok(e, a(11s), Terminer{}).manche.phase == Phase::FIN);
}

TEST_CASE("reprendre avec une autre cible : en réflexion ou au sablier, la cible retourne dans la pioche")
{
    EtatPartie e = ok(partie(), a(10s), Annoncer{0, 5});
    e = ok(e, a(20s), Pause{});
    const EtatPartie f = ok(e, a(30s), Reprendre{false});
    CHECK(f.manche.phase == Phase::REFLEXION);
    CHECK(f.manche.numero == 2);
    CHECK(f.manche.annonces.empty());
    CHECK(f.manche.debut == a(30s));
    CHECK(f.pioche.size() == 16);
}

TEST_CASE("terminer : fin immédiate avec le classement du moment, dans toute phase ; ensuite tout est refusé")
{
    const EtatPartie e = ok(apresReussite(), a(64s), Terminer{});
    CHECK(e.manche.phase == Phase::FIN);
    CHECK(classement(e)[0] == Classement{0, 1, 1});
    refuse(e, a(65s), Suivante{}, CodeRefus::PARTIE_TERMINEE);
    refuse(e, a(65s), Pause{}, CodeRefus::PARTIE_TERMINEE);
    ok(e, a(65s), Tic{});
    CHECK_FALSE(prochaineEcheance(e).has_value());
}
