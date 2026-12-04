// Copies, mémoire et coups refusés : ce qui faisait planter ou corrompait une partie dans le modèle d'origine.

#include <doctest/doctest.h>

#include "Coup.h"
#include "Jeux.h"
#include "executeurCoups/ExecuteurCoup.h"

#include <chrono>
#include <utility>

namespace {

// Une partie à un joueur, prête à recevoir des annonces.
Jeux partieUnJoueur()
{
    Jeux j;
    j.ajouterJoueur("Alice");
    j.getPlateau().placerCible(3, 4, Cible(Couleur::ROUGE, Forme::LUNE));
    j.prochainTour();
    return j;
}

} // namespace

TEST_CASE("défaut 1 : un coup se copie et se réaffecte")
{
    Joueur alice("Alice"), bruno("Bruno");
    Coup a(alice, 5, std::chrono::seconds{10});
    Coup b(bruno, 7, std::chrono::seconds{20});
    Coup c = a;
    CHECK(c.getJoueur() == alice);
    c = b;
    CHECK(c.getJoueur() == bruno);
    CHECK(c.getNbMouves() == 7);
}

TEST_CASE("un coup refusé par une règle n'est pas appliqué")
{
    Jeux j = partieUnJoueur();
    Joueur& alice = *j.getJoueurs().front();
    ExecuteurCoup executeur;
    Coup premiere(alice, 8, std::chrono::seconds{50});
    REQUIRE(executeur.executer(premiere, j).valide);
    Coup plusHaute(alice, 9, std::chrono::seconds{40});
    const ResultatVerification r = executeur.executer(plusHaute, j);
    CHECK_FALSE(r.valide);
    CHECK(r.regleViolee != nullptr);
    CHECK(j.getCeTour().getNbMouvesAnnonce(alice) == 8);
}

TEST_CASE("un exécuteur copié ou réaffecté garde toutes ses règles")
{
    ExecuteurCoup original;
    ExecuteurCoup affecte;
    affecte = original; // l'ancien operator= oubliait RegleAnnonceUnique
    Jeux j = partieUnJoueur();
    Joueur& alice = *j.getJoueurs().front();
    Coup premiere(alice, 8, std::chrono::seconds{50});
    REQUIRE(affecte.executer(premiere, j).valide);
    Coup plusHaute(alice, 9, std::chrono::seconds{40});
    CHECK_FALSE(affecte.executer(plusHaute, j).valide);
}

TEST_CASE("une partie copiée est indépendante de l'originale")
{
    Jeux original = partieUnJoueur();
    Jeux copie = original;
    Joueur& aliceCopie = *copie.getJoueurs().front();
    copie.getCeTour().ajoutJoueur(aliceCopie, 6);
    CHECK(copie.getCeTour().contientJoueur(aliceCopie));
    CHECK(original.getCeTour().pasMouvesPropose());
    // Les annonces de la copie désignent ses propres joueurs.
    CHECK(copie.getCeTour().getNbMouvesAnnonce(aliceCopie) == 6);
    CHECK(&copie.getGagnant() == &aliceCopie);
    CHECK(&original.getGagnant() == original.getJoueurs().front().get());

    Jeux affectee;
    affectee = std::move(copie);
    CHECK(affectee.getJoueurs().size() == 1);
}
