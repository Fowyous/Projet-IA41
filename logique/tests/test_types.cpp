// Types du jeu et mise en place d'une partie : ce que couvraient les tests de case, cible, directions, règles et
// nouvelle partie de la logique précédente, sur les classes du modèle.
#include <doctest/doctest.h>

#include "Cible.h"
#include "Directions.h"
#include "Jeux.h"
#include "Regles.h"

#include <stdexcept>

using namespace std::chrono_literals;

TEST_CASE("une cible colorée n'accepte que le pion de sa couleur ; le vortex accepte tous les pions, noir compris")
{
    const Cible rouge(Couleur::ROUGE, Forme::CERCLE);
    CHECK(rouge.accepte(Couleur::ROUGE));
    CHECK_FALSE(rouge.accepte(Couleur::VERT));
    CHECK_FALSE(rouge.estVortex());
    for (const Couleur c : COULEURS_PIONS)
        CHECK(Cible::vortex().accepte(c));
    CHECK(rouge.memeSymbole(Cible(Couleur::ROUGE, Forme::CERCLE, false))); // le drapeau « but » n'y compte pas
    CHECK_FALSE(rouge == Cible(Couleur::ROUGE, Forme::CERCLE, false));
}

TEST_CASE("l'ordre des couleurs des pions suit le frontend : rouge, vert, bleu, jaune, noir")
{
    CHECK(COULEURS_PIONS == std::array{Couleur::ROUGE, Couleur::VERT, Couleur::BLEU, Couleur::JAUNE, Couleur::NOIR});
}

TEST_CASE("directions : l'opposée, verticale ou horizontale, ordre NORD, EST, SUD, OUEST")
{
    CHECK(opposee(NORD) == SUD);
    CHECK(opposee(EST) == OUEST);
    CHECK(opposee(SUD) == NORD);
    CHECK(opposee(OUEST) == EST);
    CHECK(estVerticale(NORD));
    CHECK(estVerticale(SUD));
    CHECK_FALSE(estVerticale(EST));
    CHECK(TOUTES_LES_DIRECTIONS == std::array{NORD, EST, SUD, OUEST});
}

TEST_CASE("règles par édition (livrets 1999 et 2013)")
{
    const Regles r1999 = Regles::pourEdition(Edition::E1999);
    CHECK(r1999.nbPions == 4);
    CHECK(r1999.ricochetObligatoire);
    CHECK_FALSE(r1999.rebondAutorise);
    CHECK_FALSE(r1999.coupsExacts);
    CHECK(r1999.departageParJetons);

    const Regles r2013 = Regles::pourEdition(Edition::E2013);
    CHECK(r2013.nbPions == 5);
    CHECK(r2013.ricochetObligatoire);
    CHECK(r2013.rebondAutorise);
    CHECK(r2013.coupsExacts);
    CHECK_FALSE(r2013.departageParJetons);
}

TEST_CASE("préréglages du chrono : Classique et Rapide")
{
    const ReglagesChrono c = ReglagesChrono::classique();
    CHECK_FALSE(c.plafondReflexion.has_value());
    CHECK(c.sablierAutomatique == std::chrono::milliseconds{5min});
    CHECK(c.sablier == std::chrono::milliseconds{60s});
    CHECK_FALSE(c.demonstration.has_value());

    const ReglagesChrono r = ReglagesChrono::rapide();
    CHECK(r.plafondReflexion == std::chrono::milliseconds{3min});
    CHECK(r.sablier == std::chrono::milliseconds{30s});
    CHECK(r.demonstration == std::chrono::milliseconds{60s});
}

TEST_CASE("une partie impossible est refusée : nom vide, nom déjà pris, aucun joueur")
{
    Jeux jeux;
    CHECK_THROWS_AS(jeux.prochainTour(), std::logic_error);
    CHECK_THROWS(jeux.ajouterJoueur("   "));
    jeux.ajouterJoueur("Alice");
    CHECK_THROWS_AS(jeux.ajouterJoueur("Alice"), std::invalid_argument);
    CHECK(jeux.getJoueurs().size() == 1);
}
