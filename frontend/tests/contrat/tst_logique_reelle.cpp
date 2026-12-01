// Tests de l'adaptateur de la vraie logique (jonction) pour ce que la doublure ne fait pas : vrais plateaux, tirage,
// référence (notation avec faces, décision B9 de la logique), validation par codes, coudes de 2013.
#include <QtTest>

#include <algorithm>

#include "adaptateurs/fausse_logique/position_de_test.hpp"
#include "adaptateurs/logique_reelle/logique_reelle.hpp"

using namespace rr;

namespace {

std::int64_t t0()
{
    return 0;
}

LogiqueReelle jeu()
{
    return LogiqueReelle(t0, 7);
}

std::optional<RaisonRefus> raison(const PortJeu& j, const EtatPartie& p)
{
    const auto r = j.validerPosition(p);
    return r ? std::optional{r->raison} : std::nullopt;
}

} // namespace

class TestLogiqueReelle : public QObject {
    Q_OBJECT
private slots:
    void sansPositionImposeeLaPositionDeDepartEstTiree()
    {
        const LogiqueReelle j = jeu();
        const EtatPartie p = j.etat();
        QCOMPARE(p.robots.size(), std::size_t{4});
        QVERIFY(!j.validerPosition(p).has_value());
        QCOMPARE(j.ciblesDuPlateau(p.plateau).size(), std::size_t{17});
    }

    void tirageSurLesVraiesFaces()
    {
        LogiqueReelle j = jeu();
        for (const Edition e : {Edition::E1999, Edition::E2013}) {
            for (int i = 0; i < 20; ++i) {
                const EtatPartie p = j.tirerPosition(e);
                QCOMPARE(p.robots.size(), std::size_t{e == Edition::E1999 ? 4u : 5u});
                QVERIFY(!j.validerPosition(p).has_value());
                const auto cibles = j.ciblesDuPlateau(p.plateau);
                QCOMPARE(cibles.size(), std::size_t{17});
                QCOMPARE(std::ranges::count(cibles, Forme::Vortex, &Cible::forme), 1);
                QVERIFY(std::ranges::find(cibles, p.cible) != cibles.end());
                if (e == Edition::E1999)
                    QVERIFY(p.plateau.diagonales.empty());
            }
        }
    }

    void referenceAllerRetour()
    {
        LogiqueReelle j = jeu();
        for (const Edition e : {Edition::E1999, Edition::E2013}) {
            const EtatPartie p = j.tirerPosition(e);
            const std::string r = j.reference(p);
            QVERIFY2(r.starts_with(e == Edition::E1999 ? "1999 | " : "2013 | "), r.c_str());
            const auto relue = j.lireReference("  " + r + " \n");
            QVERIFY(relue.has_value());
            QVERIFY(*relue == p);
        }
    }

    void referenceDUnPlateauInconnu()
    {
        // Le plateau de la doublure n'est fait d'aucune de nos faces : il n'a pas de référence.
        QCOMPARE(jeu().reference(positionDeTest()), std::string());
    }

    void referenceInvalide()
    {
        const LogiqueReelle j = jeu();
        for (const char* t : {"", "bonjour", "99-12A53CDD-RK53", "1999 | 1A 1B 3A 4B | R:4,1 V:12,3 B:0,15 J:9,9 | cible:B-triangle"})
            QVERIFY2(!j.lireReference(t).has_value(), t);
    }

    void refusParCodes()
    {
        LogiqueReelle j = jeu();
        const EtatPartie depart = j.tirerPosition(Edition::E1999);

        EtatPartie p = depart;
        p.robots[0].position = {16, 3};
        QVERIFY(raison(j, p) == RaisonRefus::HorsPlateau);
        QVERIFY(j.validerPosition(p)->caseEnCause == (Case{16, 3}));

        p = depart;
        p.robots[1].position = {7, 8};
        QVERIFY(raison(j, p) == RaisonRefus::BlocCentral);

        p = depart;
        p.robots[1].position = p.robots[0].position;
        QVERIFY(raison(j, p) == RaisonRefus::CaseOccupee);

        p = depart;
        p.robots.pop_back();
        QVERIFY(raison(j, p) == RaisonRefus::NombreDeRobots);

        p = depart;
        p.cible.position = {0, 0}; // aucune cible de ce plateau à cette case
        QVERIFY(raison(j, p) == RaisonRefus::CibleInconnue);
    }

    void refusSurUneBarriere()
    {
        LogiqueReelle j = jeu();
        for (int i = 0; i < 50; ++i) {
            EtatPartie p = j.tirerPosition(Edition::E2013);
            if (p.plateau.diagonales.empty())
                continue;
            p.robots[4].position = p.plateau.diagonales.front().position;
            QVERIFY(raison(j, p) == RaisonRefus::SurBarriere);
            return;
        }
        QFAIL("aucune position de 2013 avec barrière en 50 tirages");
    }

    void coudesDUnCoupDevie()
    {
        // Barrière bleue « / » en (4,4) : le rouge qui monte depuis (4,10) tourne vers l'est et finit au bord.
        EtatPartie p = positionDeTest2013();
        p.plateau = Plateau{};
        p.plateau.diagonales = {Diagonale{{4, 4}, Couleur::Bleu, true}};
        p.robots = {{Couleur::Rouge, {4, 10}}, {Couleur::Vert, {13, 13}}, {Couleur::Bleu, {14, 13}},
                    {Couleur::Jaune, {13, 14}}, {Couleur::Noir, {14, 14}}};
        const auto d = jeu().simulerDepuis(p, {{Couleur::Rouge, Direction::Nord}});
        QCOMPARE(d.size(), std::size_t{1});
        QVERIFY(d[0].arrivee == (Case{15, 4}));
        QCOMPARE(d[0].coudes.size(), std::size_t{1});
        QVERIFY(d[0].coudes[0] == (Case{4, 4}));
    }

    void lePlateauPorteSesCibles()
    {
        LogiqueReelle j = jeu();
        for (const Edition e : {Edition::E1999, Edition::E2013}) {
            const EtatPartie p = j.tirerPosition(e);
            QCOMPARE(p.plateau.cibles.size(), std::size_t{17});
            QVERIFY(j.ciblesDuPlateau(p.plateau) == p.plateau.cibles);
            QVERIFY(*j.lireReference(j.reference(p)) == p);
        }
    }

    void unPlateauModifieNAPasDeReference()
    {
        LogiqueReelle j = jeu();
        const EtatPartie p = j.tirerPosition(Edition::E2013);
        QVERIFY(!j.reference(p).empty());

        EtatPartie murs = p;
        murs.plateau.murs[5 * 16 + 5] ^= mur::Est;
        murs.plateau.murs[5 * 16 + 6] ^= mur::Ouest;
        QCOMPARE(j.reference(murs), std::string());

        EtatPartie cibles = p;
        auto& autre = cibles.plateau.cibles[0] == p.cible ? cibles.plateau.cibles[1] : cibles.plateau.cibles[0];
        autre.position = {0, 0};
        QCOMPARE(j.reference(cibles), std::string());

        EtatPartie barrieres = p;
        barrieres.plateau.diagonales.front().montante = !barrieres.plateau.diagonales.front().montante;
        QCOMPARE(j.reference(barrieres), std::string());
    }

    void plateauLibreValideParLaLogique()
    {
        LogiqueReelle j = jeu();
        const EtatPartie p = j.tirerPosition(Edition::E2013);
        const std::size_t autre = p.plateau.cibles[0] == p.cible ? 1 : 0;

        EtatPartie q = p;
        q.plateau.cibles[autre].position = {7, 8};
        QVERIFY(raison(j, q) == RaisonRefus::CibleDansBlocCentral);
        QVERIFY(j.validerPosition(q)->caseEnCause == (Case{7, 8}));

        q = p;
        q.plateau.cibles[autre].position = p.cible.position;
        QVERIFY(raison(j, q) == RaisonRefus::CiblesSuperposees);

        q = p;
        q.plateau.diagonales.front().position = p.plateau.cibles[autre].position;
        QVERIFY(raison(j, q) == RaisonRefus::CibleSurBarriere);

        q = p;
        q.plateau.diagonales.front().position = {8, 8};
        QVERIFY(raison(j, q) == RaisonRefus::BarriereDansBlocCentral);
    }

    void unMurRetireLaissePasser()
    {
        EtatPartie p = positionDeTest();
        // Le rouge (2,1) vers le sud s'arrête en (2,12) contre le mur nord de (2,13) ; sans ce mur, il va au bord.
        QVERIFY(jeu().simulerDepuis(p, {{Couleur::Rouge, Direction::Sud}})[0].arrivee == (Case{2, 12}));
        p.plateau.murs[12 * 16 + 2] &= static_cast<std::uint8_t>(~mur::Sud);
        p.plateau.murs[13 * 16 + 2] &= static_cast<std::uint8_t>(~mur::Nord);
        QVERIFY(jeu().simulerDepuis(p, {{Couleur::Rouge, Direction::Sud}})[0].arrivee == (Case{2, 15}));
    }

    void partieSurUnVraiPlateau()
    {
        std::int64_t t = 0;
        LogiqueReelle j([&t] { return t; }, 11);
        j.nouvellePartie(Reglages{{"Alice", "Bruno"}, Prereglage::Classique, 0});
        QVERIFY(j.manche().phase == Phase::Reflexion);
        QCOMPARE(j.manche().numero, 1);
        const auto cibles = j.ciblesDuPlateau(j.etat().plateau);
        QCOMPARE(cibles.size(), std::size_t{17});
        QVERIFY(std::ranges::find(cibles, j.etat().cible) != cibles.end());
        t = 1000;
        QVERIFY(j.annoncer(0, 9, 1000) == RefusAnnonce::Aucun);
        QCOMPARE(j.manche().echeanceMs.value_or(-1), std::int64_t{61000});
    }

    void partie2013()
    {
        std::int64_t t = 0;
        LogiqueReelle j([&t] { return t; }, 12);
        Reglages r{{"Alice", "Bruno"}, Prereglage::Classique, 0};
        r.edition = Edition::E2013;
        j.nouvellePartie(r);
        QCOMPARE(j.etat().robots.size(), std::size_t{5});
    }
};

QTEST_GUILESS_MAIN(TestLogiqueReelle)
#include "tst_logique_reelle.moc"
