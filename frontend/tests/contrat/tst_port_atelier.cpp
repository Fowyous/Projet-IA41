// Tests de contrat du port Jeu pour l'Atelier (décision 24), sur la fausse logique.
#include <QtTest>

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
            QVERIFY(jeu.tirerPosition() == recherchesDeTest()[k].depart);
        QVERIFY(jeu.tirerPosition() == recherchesDeTest()[0].depart);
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
        QCOMPARE(jeu.reference(positionDeTest()), std::string("12A53CDD-RK53"));
        for (const RechercheEnregistree& r : recherchesDeTest()) {
            const auto relue = jeu.lireReference(jeu.reference(r.depart));
            QVERIFY(relue.has_value());
            QVERIFY(*relue == r.depart);
        }
    }

    void referenceToleranteALaCasse()
    {
        const auto relue = FausseLogique().lireReference("  12a53cdd-rk53 ");
        QVERIFY(relue.has_value());
        QVERIFY(*relue == positionDeTest());
    }

    void referenceInvalide()
    {
        FausseLogique jeu;
        for (const char* t : {"", "bonjour", "12A53CDD", "12A53CDD-RK5", "12A53CDD-QK53", "12A53CDZ-RK53"})
            QVERIFY2(!jeu.lireReference(t).has_value(), t);
    }

    void ciblesDuPlateau()
    {
        QVERIFY(FausseLogique().ciblesDuPlateau(positionDeTest().plateau) == pileDeTest());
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
