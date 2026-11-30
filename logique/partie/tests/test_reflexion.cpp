// Réflexion, annonces et sablier (livrets ; décisions B4).
#include "aide.hpp"

using namespace aide;

TEST_CASE("la première annonce lance le sablier : fin = instant de l'annonce + 60 s (Classique)")
{
    const EtatPartie e = ok(partie(), a(10s), Annoncer{1, 7});
    CHECK(e.manche.phase == Phase::SABLIER);
    CHECK(e.manche.finSablier == a(70s));
    REQUIRE(e.manche.annonces.size() == 1);
    CHECK(e.manche.annonces[0].joueur == 1);
    CHECK(e.manche.annonces[0].nbCoups == 7);
    CHECK(e.manche.annonces[0].instant == a(10s));
}

TEST_CASE("annonces : de 1 à 99, jamais à la hausse pour soi, librement par rapport aux autres")
{
    const EtatPartie e = ok(partie(), a(10s), Annoncer{0, 7});
    SUBCASE("hors limites")
    {
        refuse(e, a(11s), Annoncer{1, 0}, CodeRefus::ANNONCE_HORS_LIMITES);
        refuse(e, a(11s), Annoncer{1, 100}, CodeRefus::ANNONCE_HORS_LIMITES);
    }
    SUBCASE("égale ou plus haute que sa propre annonce : refusée, état inchangé")
    {
        const Resultat r = refuse(e, a(11s), Annoncer{0, 7}, CodeRefus::ANNONCE_PAS_PLUS_BASSE);
        CHECK(r.etat.manche.annonces == e.manche.annonces);
        refuse(e, a(11s), Annoncer{0, 9}, CodeRefus::ANNONCE_PAS_PLUS_BASSE);
    }
    SUBCASE("plus basse : acceptée, gardée avec l'ancienne, sans relancer le sablier")
    {
        const EtatPartie f = ok(e, a(20s), Annoncer{0, 5});
        CHECK(f.manche.annonces.size() == 2);
        CHECK(f.manche.finSablier == a(70s));
    }
    SUBCASE("un autre joueur peut annoncer plus haut que la meilleure annonce")
    {
        ok(e, a(20s), Annoncer{1, 12});
    }
    SUBCASE("joueur inconnu")
    {
        refuse(e, a(20s), Annoncer{3, 5}, CodeRefus::JOUEUR_INCONNU);
        refuse(e, a(20s), Annoncer{-1, 5}, CodeRefus::JOUEUR_INCONNU);
    }
}

TEST_CASE("fin du sablier : la plus petite annonce démontre ; une annonce à l'instant exact de la fin est refusée")
{
    EtatPartie e = ok(partie(), a(10s), Annoncer{0, 9});
    e = ok(e, a(30s), Annoncer{2, 6});
    refuse(e, a(70s), Annoncer{1, 3}, CodeRefus::PHASE_INTERDITE); // l'échéance passe d'abord
    const EtatPartie f = ok(e, a(70s), Tic{});
    CHECK(f.manche.phase == Phase::DEMONSTRATION);
    CHECK(f.manche.annonceurs == std::vector<int>{2, 0});
}

TEST_CASE("le temps ne recule pas : une action datée avant le dernier instant est refusée")
{
    const EtatPartie e = ok(partie(), a(10s), Annoncer{0, 9});
    refuse(e, a(9s), Annoncer{1, 5}, CodeRefus::TEMPS_RECULE);
    ok(e, a(10s), Annoncer{1, 5}); // le même instant est permis
}

TEST_CASE("ordre des démonstrations : plus petite annonce, puis départage de l'édition")
{
    SUBCASE("la plus petite annonce d'abord, quel que soit l'ordre d'arrivée")
    {
        EtatPartie e = ok(partie(), a(1s), Annoncer{0, 9});
        e = ok(e, a(2s), Annoncer{1, 4});
        e = ok(e, a(3s), Annoncer{2, 6});
        CHECK(ok(e, a(61s), Tic{}).manche.annonceurs == std::vector<int>{1, 2, 0});
    }
    SUBCASE("2013 : égalité → la plus ancienne annonce en vigueur")
    {
        EtatPartie e = ok(partie(3, ReglagesChrono::classique(), Edition::E2013), a(1s), Annoncer{2, 5});
        e = ok(e, a(2s), Annoncer{0, 5});
        CHECK(ok(e, a(61s), Tic{}).manche.annonceurs == std::vector<int>{2, 0});
    }
    SUBCASE("l'instant de l'annonce en vigueur compte, pas celui de la première")
    {
        EtatPartie e = ok(partie(3, ReglagesChrono::classique(), Edition::E2013), a(1s), Annoncer{0, 8});
        e = ok(e, a(2s), Annoncer{1, 5});
        e = ok(e, a(3s), Annoncer{0, 5}); // le joueur 0 baisse à 5 après le joueur 1
        CHECK(ok(e, a(61s), Tic{}).manche.annonceurs == std::vector<int>{1, 0});
    }
    SUBCASE("1999 : à égalité, le joueur qui a le moins de jetons passe d'abord")
    {
        EtatPartie e = partie();
        e.joueurs[0].jetons.push_back(e.pioche.back());
        e = ok(e, a(1s), Annoncer{0, 5});
        e = ok(e, a(2s), Annoncer{1, 5});
        CHECK(ok(e, a(61s), Tic{}).manche.annonceurs == std::vector<int>{1, 0});
    }
    SUBCASE("1999 : même nombre de jetons → ordre des annonces")
    {
        EtatPartie e = ok(partie(), a(1s), Annoncer{2, 5});
        e = ok(e, a(2s), Annoncer{1, 5});
        CHECK(ok(e, a(61s), Tic{}).manche.annonceurs == std::vector<int>{2, 1});
    }
    SUBCASE("même instant : l'ordre d'arrivée départage")
    {
        EtatPartie e = ok(partie(), a(1s), Annoncer{1, 5});
        e = ok(e, a(1s), Annoncer{0, 5});
        CHECK(ok(e, a(61s), Tic{}).manche.annonceurs == std::vector<int>{1, 0});
    }
}

TEST_CASE("annoncesEnVigueur : la dernière annonce de chaque joueur, dans l'ordre des démonstrations")
{
    EtatPartie e = partie(); // 1999
    e.joueurs[0].jetons.push_back(e.pioche.back());
    e = ok(e, a(1s), Annoncer{0, 7});
    e = ok(e, a(2s), Annoncer{1, 5});
    e = ok(e, a(3s), Annoncer{0, 5}); // le joueur 0 baisse ; à égalité, il a plus de jetons
    const std::vector<Annonce> v = annoncesEnVigueur(e);
    REQUIRE(v.size() == 2);
    CHECK(v[0].joueur == 1);
    CHECK(v[1].joueur == 0);
    CHECK(v[1].nbCoups == 5);
    CHECK(annoncesEnVigueur(partie()).empty());
}

TEST_CASE("l'instant de l'appui (buzzer) date l'annonce et départage, même s'il précède une annonce déjà validée")
{
    EtatPartie e = ok(partie(3, ReglagesChrono::classique(), Edition::E2013), a(2s), Annoncer{1, 6});
    e = ok(e, a(2s), Annoncer{0, 6, a(1500ms)}); // validée après, mais appuyée avant
    CHECK(e.manche.annonces[1].instant == a(1500ms));
    CHECK(ok(e, a(62s), Tic{}).manche.annonceurs == std::vector<int>{0, 1});

    // la première annonce retourne le sablier à l'instant de l'appui
    const EtatPartie f = ok(partie(), a(5s), Annoncer{0, 7, a(4s)});
    CHECK(f.manche.finSablier == a(64s));
    // un appui « dans le futur » est ramené à l'instant de l'action
    CHECK(ok(partie(), a(5s), Annoncer{0, 7, a(9s)}).manche.annonces[0].instant == a(5s));
}

TEST_CASE("Classique : sablier automatique après 5 min sans annonce ; fini sans annonce, personne n'a réussi")
{
    const EtatPartie e = partie();
    const EtatPartie f = ok(e, a(300s), Tic{});
    CHECK(f.manche.phase == Phase::SABLIER);
    CHECK(f.manche.finSablier == a(360s));
    CHECK(ok(f, a(330s), Annoncer{0, 12}).manche.annonces.size() == 1); // on peut encore annoncer

    // Comme un échec de tous : RÉSULTAT sans gagnant, la cible retourne dans la pioche, on attend « Suivante ».
    const EtatPartie g = ok(f, a(360s), Tic{});
    CHECK(g.manche.phase == Phase::RESULTAT);
    CHECK(!g.manche.gagnant.has_value());
    CHECK(g.pioche.size() == 17);
    CHECK(prochaineEcheance(g) == std::nullopt);

    const EtatPartie h = ok(g, a(370s), Suivante{});
    CHECK(h.manche.phase == Phase::REFLEXION);
    CHECK(h.manche.numero == 2);
    CHECK(h.manche.debut == a(370s));
    CHECK(h.pioche.size() == 16);
}

TEST_CASE("Rapide : 3 min sans annonce → personne n'a réussi ; une annonce lance un sablier de 30 s")
{
    const EtatPartie e = partie(3, ReglagesChrono::rapide());
    const EtatPartie f = ok(e, a(180s), Tic{});
    CHECK(f.manche.phase == Phase::RESULTAT);
    CHECK(!f.manche.gagnant.has_value());
    const EtatPartie g = ok(f, a(190s), Suivante{});
    CHECK(g.manche.numero == 2);
    CHECK(g.manche.debut == a(190s));
    CHECK(ok(g, a(200s), Annoncer{0, 4}).manche.finSablier == a(230s));
}

TEST_CASE("les préréglages attendent les joueurs au résultat ; l'option mancheSuivante enchaîne seule")
{
    CHECK(!ReglagesChrono::classique().mancheSuivante.has_value());
    CHECK(!ReglagesChrono::rapide().mancheSuivante.has_value());
}

TEST_CASE("les échéances tombent à leur propre instant, quel que soit l'instant du Tic")
{
    // Un seul Tic très tard : sablier automatique à 300 s, résultat à 360 s, manche 2 à 375 s, sablier automatique
    // à 675 s qui finira à 735 s.
    ReglagesChrono chrono = ReglagesChrono::classique();
    chrono.mancheSuivante = Duree{15s};
    const EtatPartie f = ok(partie(3, chrono), a(700s), Tic{});
    CHECK(f.manche.numero == 2);
    CHECK(f.manche.debut == a(375s));
    CHECK(f.manche.phase == Phase::SABLIER);
    CHECK(f.manche.finSablier == a(735s));
    CHECK(prochaineEcheance(f) == a(735s));
}
