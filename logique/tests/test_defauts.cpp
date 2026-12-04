// Les 8 défauts relevés à l'exécution dans le modèle d'origine (commit 4c45315). Chaque test décrit le
// comportement attendu ; il échouait sur le code d'origine.

#include <doctest/doctest.h>

#include "Jeux.h"
#include "Joueur.h"
#include "Plateaux.h"
#include "PointsJoueurs.h"
#include "Tour.h"

#include <stdexcept>

TEST_CASE("défaut 2 : personne n'a annoncé, donc pasMouvesPropose() est vrai")
{
    Tour t(Cible(Couleur::ROUGE, Forme::LUNE));
    CHECK(t.pasMouvesPropose());
    Joueur alice("Alice");
    t.ajoutJoueur(alice, 7);
    CHECK_FALSE(t.pasMouvesPropose());
}

TEST_CASE("défaut 3 : le tour reste en choix du nombre de mouvements tant que le sablier n'est pas écoulé")
{
    Tour t(Cible(Couleur::ROUGE, Forme::LUNE));
    t.commencerHorloge();
    t.getTempsEcoule();
    CHECK(t.getEtat() == choixNombreMouves);
}

TEST_CASE("défaut 4 : à égalité d'annonce, le premier qui a annoncé passe en premier")
{
    Joueur alice("Alice"), bruno("Bruno");
    Tour t(Cible(Couleur::ROUGE, Forme::LUNE));
    t.ajoutJoueur(alice, 7);
    t.ajoutJoueur(bruno, 7);
    t.prochainJoueur(); // retire le premier de la file
    CHECK_FALSE(t.contientJoueur(alice));
    CHECK(t.contientJoueur(bruno));
}

TEST_CASE("défaut 5 : une victoire vaut un point")
{
    Joueur alice("Alice");
    PointsJoueurs p;
    p.sauvegardePoints(1, alice);
    CHECK(p.getReussiteTotal(alice) == 1);
}

TEST_CASE("défaut 6 : simulé ailleurs, un pion ne se bloque pas sur sa propre case réelle")
{
    Plateaux p;
    const Pion rouge(Couleur::ROUGE);
    p.placerPion(5, 0, rouge);
    bool trouve = false;
    for (const Destination& d : p.destinationsPossibles(rouge, 0, 0))
        if (d.direction == EST) {
            trouve = true;
            CHECK(d.x == 15);
        }
    CHECK(trouve);
}

TEST_CASE("défaut 7 : on peut ajouter des joueurs et commencer un tour")
{
    Jeux j;
    j.ajouterJoueur("Alice");
    j.getPlateau().placerCible(3, 4, Cible(Couleur::ROUGE, Forme::LUNE));
    CHECK_NOTHROW(j.prochainTour());
}
