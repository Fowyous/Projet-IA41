// Résultat, tour suivant, fin de partie, pause et arrêt (livrets 1999 et 2013). Porté des tests du déroulement de la
// logique précédente.

#include "banc.h"

namespace {

// Le joueur 0 gagne le premier tour en 2 mouvements ; résultat à 61 s.
void apresReussite(Banc& b)
{
    b.a(1s);
    REQUIRE_FALSE(b.annoncer(0, 2));
    b.a(61s);
    REQUIRE_FALSE(b.jouer(0, {ROUGE_NORD, ROUGE_EST}));
    REQUIRE(b.etat() == attendreTour);
}

} // namespace

TEST_CASE("résultat : tour suivant sur demande, pions laissés en place ; sinon le résultat reste affiché")
{
    Banc b;
    apresReussite(b);
    CHECK_FALSE(b.jeux.prochaineEcheance().has_value());
    b.a(1000s);
    CHECK(b.etat() == attendreTour);
    CHECK(b.annoncer(1, 3) == CodeRegle::PHASE_INTERDITE);
    CHECK(b.jeux.tourSuivant());
    CHECK(b.etat() == choixNombreMouves);
    CHECK(b.tour().getNbTour() == 2);
    CHECK(b.tour().getDebutTour() == ms{1000s});
    CHECK(b.tour().pasMouvesPropose());
    CHECK(b.position(Couleur::ROUGE) == XY{15, 0});
    CHECK(b.jeux.getPlateauDebutTour() == b.jeux.getPlateau());
    // La cible gagnée ne revient pas.
    CHECK_FALSE(b.tour().getBut().memeSymbole(Cible(Couleur::ROUGE, Forme::CERCLE)));
    CHECK_FALSE(b.jeux.tourSuivant()); // seulement depuis le résultat
}

TEST_CASE("option tourSuivant : le tour suivant commence seul après le délai")
{
    ReglagesChrono chrono = ReglagesChrono::classique();
    chrono.tourSuivant = ms{15s};
    Banc b(3, chrono);
    apresReussite(b);
    b.a(76s);
    CHECK(b.tour().getNbTour() == 2);
    CHECK(b.tour().getDebutTour() == ms{76s});
}

TEST_CASE("jetons pour gagner : 8, 6 ou 5 pour 2, 3 ou 4 joueurs, sinon toutes les cibles ; réglable")
{
    CHECK(Banc(2).jeux.getJetonsPourGagner() == 8);
    CHECK(Banc(3).jeux.getJetonsPourGagner() == 6);
    CHECK(Banc(4).jeux.getJetonsPourGagner() == 5);
    CHECK(Banc(5).jeux.getJetonsPourGagner() == 17);
    Banc b(2);
    b.jeux.setJetonsPourGagner(1);
    apresReussite(b);
    CHECK(b.jeux.tourSuivant());
    CHECK(b.jeux.estTerminee());
    const std::vector<Classement> c = b.jeux.classement();
    REQUIRE(c.size() == 2);
    CHECK(c[0].joueur == b.j[0]);
    CHECK(c[0].jetons == 1);
    CHECK(c[0].rang == 1);
    CHECK(c[1].rang == 2);
}

TEST_CASE("toutes les cibles gagnées : fin de partie ; égalité de jetons = victoire partagée (même rang)")
{
    Plateaux p;
    p.placerCible(15, 0, Cible(Couleur::ROUGE, Forme::CERCLE, false));
    p.placerPion(3, 5, Pion(Couleur::ROUGE));
    p.placerPion(13, 13, Pion(Couleur::VERT));
    p.placerPion(14, 13, Pion(Couleur::BLEU));
    p.placerPion(13, 14, Pion(Couleur::JAUNE));
    Banc b(3, ReglagesChrono::classique(), Edition::E1999, p);
    apresReussite(b);
    CHECK(b.jeux.tourSuivant());
    CHECK(b.jeux.estTerminee());
    CHECK(b.jeux.getGagnants() == std::vector<const Joueur*>{b.j[0]});

    Banc vide(3);
    vide.jeux.terminer();
    CHECK(vide.jeux.getGagnants().size() == 3); // 0 jeton chacun : victoire partagée
    CHECK(vide.jeux.classement()[2].rang == 1);
}

TEST_CASE("pause pendant le sablier : aucune seconde perdue, échéances décalées de la durée de la pause")
{
    Banc b;
    b.a(10s);
    b.annoncer(0, 5); // fin du sablier à 70 s
    b.a(40s);
    b.jeux.mettreEnPause();
    CHECK(b.jeux.estEnPause());
    CHECK_FALSE(b.jeux.prochaineEcheance().has_value());
    b.a(100s); // en pause : rien ne tombe
    CHECK(b.etat() == choixNombreMouves);
    b.a(130s);
    b.jeux.reprendre();
    CHECK(b.jeux.prochaineEcheance() == ms{70s}); // temps de la partie : 90 s de pause retirées
    b.a(159s);
    CHECK(b.etat() == choixNombreMouves);
    b.a(160s);
    CHECK(b.etat() == choixRoute);
}

TEST_CASE("pendant la pause, aucun coup n'est accepté ; terminer reste possible")
{
    Banc b;
    b.a(10s);
    b.jeux.mettreEnPause();
    CHECK(b.annoncer(0, 5) == CodeRegle::EN_PAUSE);
    CHECK_FALSE(b.jeux.tourSuivant());
    b.jeux.terminer();
    CHECK(b.jeux.estTerminee());
}

TEST_CASE("reprendre avec une autre cible : pendant le choix du nombre, un nouveau tour commence")
{
    Banc b;
    b.a(10s);
    b.annoncer(0, 5);
    b.a(20s);
    b.jeux.mettreEnPause();
    b.a(30s);
    b.jeux.reprendre(false);
    CHECK(b.etat() == choixNombreMouves);
    CHECK(b.tour().getNbTour() == 2);
    CHECK(b.tour().pasMouvesPropose());
    CHECK(b.tour().getDebutTour() == ms{20s}); // temps de la partie : la pause n'y compte pas
}

TEST_CASE("terminer : fin immédiate ; ensuite tout coup est refusé et le temps n'a plus d'effet")
{
    Banc b;
    apresReussite(b);
    b.jeux.terminer();
    CHECK(b.jeux.classement()[0].joueur == b.j[0]);
    CHECK(b.annoncer(1, 3) == CodeRegle::PARTIE_TERMINEE);
    CHECK_FALSE(b.jeux.tourSuivant());
    CHECK_FALSE(b.jeux.prochaineEcheance().has_value());
}

TEST_CASE("getGagnant (d'origine) : le premier en tête, le premier de la liste à égalité")
{
    Banc b;
    CHECK(&b.jeux.getGagnant() == b.j[0]);
    apresReussite(b);
    b.jeux.tourSuivant();
    CHECK(&b.jeux.getGagnant() == b.j[0]);
}
