// Tests de contrat du port Jeu pour l'Atelier (décision 24), sur la fausse logique.
#include <QtTest>

#include <algorithm>

#include "adaptateurs/fausse_logique/fausse_logique.hpp"
#include "adaptateurs/fausse_logique/position_de_test.hpp"

using namespace rr;

class TestPortAtelier : public QObject {
    Q_OBJECT

    static void verifierRefus(const PortJeu& jeu, const EtatPartie& p, const char* raison, std::optional<Case> c)
    {
        const auto refus = jeu.validerPosition(p);
        QVERIFY(refus.has_value());
        QCOMPARE(refus->raison, std::string(raison));
        QVERIFY(refus->caseEnCause == c);
    }

private slots:
    void tirageParcourtLesPositionsConnues()
    {
        FausseLogique jeu;
        for (std::size_t k = 0; k < 4; ++k)
            QVERIFY(jeu.tirerPosition(Edition::E1999) == recherchesDeTest()[k].depart);
        QVERIFY(jeu.tirerPosition(Edition::E1999) == recherchesDeTest()[0].depart);
    }

    void positionDeTestValide() { QVERIFY(!FausseLogique().validerPosition(positionDeTest()).has_value()); }

    void refusHorsPlateau()
    {
        EtatPartie p = positionDeTest();
        p.robots[0].position = {16, 3};
        verifierRefus(FausseLogique(), p, "Hors du plateau.", Case{16, 3});
    }

    void refusBlocCentral()
    {
        EtatPartie p = positionDeTest();
        p.robots[1].position = {7, 8};
        verifierRefus(FausseLogique(), p, "Case du bloc central.", Case{7, 8});
    }

    void refusCaseOccupee()
    {
        EtatPartie p = positionDeTest();
        p.robots[1].position = p.robots[0].position;
        verifierRefus(FausseLogique(), p, "Case déjà occupée.", Case{2, 1});
    }

    void refusCibleInconnue()
    {
        EtatPartie p = positionDeTest();
        p.cible = {Couleur::Vert, Forme::Triangle, {0, 0}};
        verifierRefus(FausseLogique(), p, "Cible inconnue sur ce plateau.", std::nullopt);
    }

    void referenceAllerRetour()
    {
        FausseLogique jeu;
        QCOMPARE(jeu.reference(positionDeTest()), std::string("99-12A53CDD-RK53"));
        for (const RechercheEnregistree& r : recherchesDeTest()) {
            const auto relue = jeu.lireReference(jeu.reference(r.depart));
            QVERIFY(relue.has_value());
            QVERIFY(*relue == r.depart);
        }
    }

    void referenceToleranteALaCasse()
    {
        const auto relue = FausseLogique().lireReference("  99-12a53cdd-rk53 ");
        QVERIFY(relue.has_value());
        QVERIFY(*relue == positionDeTest());
    }

    void referenceInvalide()
    {
        FausseLogique jeu;
        for (const char* t : {"", "bonjour", "12A53CDD", "12A53CDD-RK5", "12A53CDD-QK53", "12A53CDZ-RK53", "42-12A53CDD-RK53",
                              "13-12A53CDD-RK53"})
            QVERIFY2(!jeu.lireReference(t).has_value(), t);
    }

    void ciblesDuPlateau()
    {
        QVERIFY(FausseLogique().ciblesDuPlateau(positionDeTest().plateau) == ciblesDeTest());
    }

    void pileDeLaPartieJouable()
    {
        // Revue : la pile de jeu de la doublure ne contient que des cibles qu'elle sait jouer
        // (une recherche enregistrée chacune, pas de vortex) ; sinon une partie « jusqu'à épuisement » ne finit pas.
        const auto pile = pileDeTest();
        QCOMPARE(pile.size(), recherchesDeTest().size());
        QVERIFY(std::ranges::none_of(pile, [](const Cible& c) { return c.forme == Forme::Vortex; }));
        for (std::size_t k = 0; k < pile.size(); ++k)
            QVERIFY(pile[k] == ciblesDeTest()[k]);
    }

    void plateauComplet1999()
    {
        // Décision 38 : notre plateau complet, 17 cibles dans des coins de murs.
        const EtatPartie p = positionDeTest();
        const auto cibles = FausseLogique().ciblesDuPlateau(p.plateau);
        QCOMPARE(cibles.size(), std::size_t{17});
        QCOMPARE(std::ranges::count(cibles, Forme::Vortex, &Cible::forme), 1);
        for (Couleur c : {Couleur::Rouge, Couleur::Vert, Couleur::Bleu, Couleur::Jaune})
            QCOMPARE(std::ranges::count_if(cibles, [&](const Cible& x) { return x.couleur == c && x.forme != Forme::Vortex; }), 4);
        for (const Cible& c : cibles) {
            const auto m = p.plateau.murs[c.position.ligne * 16 + c.position.colonne];
            QVERIFY2((m & (mur::Nord | mur::Sud)) && (m & (mur::Est | mur::Ouest)), "cible hors d'un coin de murs");
        }
        QVERIFY(p.plateau.diagonales.empty());
        // Règles de notre plateau (décision 38, plan de la tranche 4).
        for (int k = 0; k < 16; ++k) {
            QVERIFY(std::ranges::count_if(cibles, [&](const Cible& c) { return c.position.ligne == k; }) <= 2);
            QVERIFY(std::ranges::count_if(cibles, [&](const Cible& c) { return c.position.colonne == k; }) <= 2);
        }
        for (const Cible& c : cibles)
            QVERIFY(!(c.position.colonne >= 6 && c.position.colonne <= 9 && c.position.ligne >= 6 && c.position.ligne <= 9));
        for (const Diagonale& d : positionDeTest2013().plateau.diagonales) {
            QCOMPARE(p.plateau.murs[d.position.ligne * 16 + d.position.colonne], std::uint8_t{0});
            QVERIFY(std::ranges::none_of(cibles, [&](const Cible& c) { return c.position == d.position; }));
        }
    }

    void plateau2013()
    {
        const EtatPartie p = positionDeTest2013();
        QCOMPARE(p.robots.size(), std::size_t{5});
        QVERIFY(std::ranges::find(p.robots, Couleur::Noir, &Robot::couleur) != p.robots.end());
        QCOMPARE(p.plateau.diagonales.size(), std::size_t{4});
        for (Couleur c : {Couleur::Rouge, Couleur::Vert, Couleur::Bleu, Couleur::Jaune})
            QCOMPARE(std::ranges::count(p.plateau.diagonales, c, &Diagonale::couleur), 1);
        QVERIFY(!FausseLogique().validerPosition(p).has_value());
        QCOMPARE(FausseLogique().ciblesDuPlateau(p.plateau).size(), std::size_t{17});
    }

    void tirage2013()
    {
        FausseLogique jeu;
        const EtatPartie p = jeu.tirerPosition(Edition::E2013);
        QCOMPARE(p.robots.size(), std::size_t{5});
        QCOMPARE(p.plateau.diagonales.size(), std::size_t{4});
    }

    void referenceAvecEdition()
    {
        FausseLogique jeu;
        const std::string r = jeu.reference(positionDeTest2013());
        QVERIFY2(r.starts_with("13-"), r.c_str());
        const auto relue = jeu.lireReference(r);
        QVERIFY(relue.has_value());
        QVERIFY(*relue == positionDeTest2013());
    }

    void referenceAncienneLisible()
    {
        // Le format de la tranche 3 (sans préfixe d'édition) reste lisible, comme du 1999.
        const auto relue = FausseLogique().lireReference("12A53CDD-RK53");
        QVERIFY(relue.has_value());
        QVERIFY(*relue == positionDeTest());
    }

    void deplacementsSansCoude()
    {
        // Décision 38 : la doublure ne dévie aucun robot, donc aucun coude.
        for (const RechercheEnregistree& r : recherchesDeTest())
            for (const Deplacement& d : FausseLogique(r.depart).simuler(r.solution.coups))
                QVERIFY(d.coudes.empty());
    }

    void simulerDepuisUnePositionDonnee()
    {
        FausseLogique jeu;
        const EtatPartie avant = jeu.etat();
        const RechercheEnregistree& r = recherchesDeTest()[1];
        const auto deplacements = jeu.simulerDepuis(r.depart, r.solution.coups);
        QCOMPARE(deplacements.size(), r.solution.coups.size());
        QVERIFY(deplacements.back().robot == Couleur::Jaune);
        QVERIFY(deplacements.back().arrivee == (Case{12, 6}));
        QVERIFY(jeu.etat() == avant);
    }
};

QTEST_GUILESS_MAIN(TestPortAtelier)
#include "tst_port_atelier.moc"
