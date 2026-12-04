// Choix du nombre de mouvements : annonces et sablier (livrets 1999 et 2013). Porté des tests du déroulement de la
// logique précédente.

#include "banc.h"

TEST_CASE("le premier tour commence en choix du nombre de mouvements, sablier non retourné")
{
    Banc b;
    CHECK(b.tour().getNbTour() == 1);
    CHECK(b.etat() == choixNombreMouves);
    CHECK_FALSE(b.tour().sablierCommence());
    CHECK(b.tour().getBut().memeSymbole(Cible(Couleur::ROUGE, Forme::CERCLE)));
    CHECK(b.jeux.getPlateau().getCase(15, 0).getCible()->estBut());
}

TEST_CASE("la première annonce retourne le sablier : fin = instant de l'annonce + 60 s (Classique)")
{
    Banc b;
    b.a(10s);
    CHECK_FALSE(b.annoncer(1, 7));
    CHECK(b.tour().getFinSablier() == ms{70s});
    REQUIRE(b.tour().getAnnonces().size() == 1);
    CHECK(b.tour().getNbMouvesAnnonce(*b.j[1]) == 7);
    CHECK(b.tour().getAnnonces()[0].instant == ms{10s});
}

TEST_CASE("annonces : de 1 à 99, jamais à la hausse pour soi, librement par rapport aux autres")
{
    Banc b;
    b.a(10s);
    REQUIRE_FALSE(b.annoncer(0, 7));
    b.a(11s);
    CHECK(b.annoncer(1, 0) == CodeRegle::ANNONCE_HORS_LIMITES);
    CHECK(b.annoncer(1, 100) == CodeRegle::ANNONCE_HORS_LIMITES);
    CHECK(b.annoncer(0, 7) == CodeRegle::ANNONCE_PAS_PLUS_BASSE);
    CHECK(b.annoncer(0, 9) == CodeRegle::ANNONCE_PAS_PLUS_BASSE);
    CHECK(b.tour().getNbMouvesAnnonce(*b.j[0]) == 7);
    b.a(20s);
    CHECK_FALSE(b.annoncer(0, 5)); // plus basse : remplace l'ancienne, sans relancer le sablier
    CHECK(b.tour().getNbMouvesAnnonce(*b.j[0]) == 5);
    CHECK(b.tour().getAnnonces().size() == 1);
    CHECK(b.tour().getFinSablier() == ms{70s});
    CHECK_FALSE(b.annoncer(1, 12)); // un autre joueur peut annoncer plus haut
}

TEST_CASE("un joueur d'une autre partie est refusé, même s'il porte le même nom")
{
    Banc b;
    Joueur intrus("J0");
    Coup c(intrus, 5, 0s);
    CHECK(b.executer(c) == CodeRegle::JOUEUR_INCONNU);
}

TEST_CASE("fin du sablier : la plus petite annonce démontre ; une annonce à l'instant de la fin est refusée")
{
    Banc b;
    b.a(10s);
    b.annoncer(0, 9);
    b.a(30s);
    b.annoncer(2, 6);
    *b.temps = ms{70s};                                       // sans avancerEtatTour : l'exécuteur le fait
    CHECK(b.annoncer(1, 3) == CodeRegle::PHASE_INTERDITE);
    CHECK(b.etat() == choixRoute);
    CHECK(b.ordre() == std::vector<int>{2, 0});
    CHECK(b.tour().getDemonstrateur() == b.j[2]);
    CHECK(b.j[2]->getEtat() == choixRoute);
    CHECK(b.j[0]->getEtat() == attendreTour);
}

TEST_CASE("ordre des démonstrations : plus petite annonce, puis départage de l'édition")
{
    SUBCASE("la plus petite annonce d'abord, quel que soit l'ordre d'arrivée")
    {
        Banc b;
        b.a(1s); b.annoncer(0, 9);
        b.a(2s); b.annoncer(1, 4);
        b.a(3s); b.annoncer(2, 6);
        CHECK(b.ordre() == std::vector<int>{1, 2, 0});
    }
    SUBCASE("2013 : égalité → la plus ancienne annonce en vigueur")
    {
        Banc b(3, ReglagesChrono::classique(), Edition::E2013);
        b.a(1s); b.annoncer(2, 5);
        b.a(2s); b.annoncer(0, 5);
        CHECK(b.ordre() == std::vector<int>{2, 0});
    }
    SUBCASE("l'instant de l'annonce en vigueur compte, pas celui de la première")
    {
        Banc b(3, ReglagesChrono::classique(), Edition::E2013);
        b.a(1s); b.annoncer(0, 8);
        b.a(2s); b.annoncer(1, 5);
        b.a(3s); b.annoncer(0, 5);
        CHECK(b.ordre() == std::vector<int>{1, 0});
    }
    SUBCASE("1999 : à égalité, le joueur qui a le moins de jetons passe d'abord")
    {
        Banc b;
        // Le joueur 0 gagne le premier tour.
        b.a(1s); b.annoncer(0, 2);
        b.a(61s);
        b.jouer(0, {ROUGE_NORD, ROUGE_EST});
        REQUIRE(b.jeux.getJetons(*b.j[0]) == 1);
        b.jeux.tourSuivant();
        b.a(62s); b.annoncer(0, 5);
        b.a(63s); b.annoncer(1, 5);
        CHECK(b.ordre() == std::vector<int>{1, 0});
    }
    SUBCASE("1999 : même nombre de jetons → ordre des annonces")
    {
        Banc b;
        b.a(1s); b.annoncer(2, 5);
        b.a(2s); b.annoncer(1, 5);
        CHECK(b.ordre() == std::vector<int>{2, 1});
    }
    SUBCASE("même instant : l'ordre d'arrivée départage")
    {
        Banc b;
        b.a(1s); b.annoncer(1, 5); b.annoncer(0, 5);
        CHECK(b.ordre() == std::vector<int>{1, 0});
    }
}

TEST_CASE("l'instant de l'appui (buzzer) date l'annonce, jamais dans le futur")
{
    Banc b(3, ReglagesChrono::classique(), Edition::E2013);
    b.a(2s);
    b.annoncer(1, 6);
    b.annoncer(0, 6, ms{1500});    // validée après, mais appuyée avant
    CHECK(b.ordre() == std::vector<int>{0, 1});

    Banc c;
    c.a(5s);
    c.annoncer(0, 7, ms{4s});      // le sablier part de l'appui
    CHECK(c.tour().getFinSablier() == ms{64s});
    Banc d;
    d.a(5s);
    d.annoncer(0, 7, ms{9s});      // un appui « dans le futur » est ramené à maintenant
    CHECK(d.tour().getAnnonces()[0].instant == ms{5s});
}

TEST_CASE("Classique : sablier automatique après 5 min sans annonce ; fini sans annonce, personne n'a réussi")
{
    Banc b;
    b.a(300s);
    CHECK(b.tour().sablierCommence());
    CHECK(b.tour().getFinSablier() == ms{360s});
    b.a(330s);
    CHECK_FALSE(b.annoncer(0, 12)); // on peut encore annoncer
    Banc c;
    c.a(360s);
    CHECK(c.etat() == attendreTour);
    CHECK(c.tour().getGagnant() == nullptr);
    CHECK_FALSE(c.jeux.prochaineEcheance().has_value()); // on attend tourSuivant()
    c.a(370s);
    CHECK(c.jeux.tourSuivant());
    CHECK(c.tour().getNbTour() == 2);
    CHECK(c.tour().getDebutTour() == ms{370s});
}

TEST_CASE("Rapide : 3 min sans annonce → personne n'a réussi ; une annonce lance un sablier de 30 s")
{
    Banc b(3, ReglagesChrono::rapide());
    b.a(180s);
    CHECK(b.etat() == attendreTour);
    CHECK(b.tour().getGagnant() == nullptr);
    b.a(190s);
    b.jeux.tourSuivant();
    b.a(200s);
    b.annoncer(0, 4);
    CHECK(b.tour().getFinSablier() == ms{230s});
}

TEST_CASE("les échéances tombent à leur propre instant, même si avancerEtatTour est appelé tard")
{
    // Sablier automatique à 300 s, résultat à 360 s, tour 2 à 375 s, sablier automatique à 675 s (fin à 735 s).
    ReglagesChrono chrono = ReglagesChrono::classique();
    chrono.tourSuivant = ms{15s};
    Banc b(3, chrono);
    b.a(700s);
    CHECK(b.tour().getNbTour() == 2);
    CHECK(b.tour().getDebutTour() == ms{375s});
    CHECK(b.tour().getFinSablier() == ms{735s});
    CHECK(b.jeux.prochaineEcheance() == ms{735s});
}
