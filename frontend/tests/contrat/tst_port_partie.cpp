// Tests de contrat du déroulement d'une partie (port Jeu), sur la fausse logique avec une horloge manuelle.
#include <QtTest>

#include <memory>

#include "adaptateurs/fausse_logique/fausse_logique.hpp"
#include "adaptateurs/fausse_logique/position_de_test.hpp"
#include "ports/port_jeu.hpp"

using namespace rr;

class TestPortPartie : public QObject {
    Q_OBJECT

    std::int64_t t_ = 0;

    std::unique_ptr<PortJeu> creerJeu(std::vector<Cible> pile = pileDeTest(), EtatPartie depart = positionDeTest())
    {
        return std::make_unique<FausseLogique>(std::move(depart), std::move(pile), [this] { return t_; });
    }

    static Reglages deuxJoueurs(Prereglage chrono = Prereglage::Classique, int cibles = 0)
    {
        return Reglages{{"Alice", "Bruno"}, chrono, cibles};
    }

    static Case positionDe(const PortJeu& jeu, Couleur c)
    {
        for (const Robot& r : jeu.etat().robots)
            if (r.couleur == c)
                return r.position;
        return Case{-1, -1};
    }

private slots:
    void init() { t_ = 0; }

    void nouvellePartieCommenceEnReflexion()
    {
        auto jeu = creerJeu();
        jeu->nouvellePartie(deuxJoueurs());
        const EtatManche m = jeu->manche();
        QVERIFY(m.phase == Phase::Reflexion);
        QCOMPARE(m.numero, 1);
        QCOMPARE(m.ciblesGagnees, (std::vector<int>{0, 0}));
        QVERIFY(!m.echeanceMs.has_value());
        QVERIFY(jeu->etat().cible.forme == Forme::Carre);
        QVERIFY(jeu->etat().cible.position == (Case{3, 5}));
    }

    void premiereAnnonceLanceLeSablier()
    {
        auto jeu = creerJeu();
        jeu->nouvellePartie(deuxJoueurs());
        t_ = 1000;
        QVERIFY(jeu->annoncer(0, 7, 1000) == RefusAnnonce::Aucun);
        QVERIFY(jeu->manche().phase == Phase::Sablier);
        QCOMPARE(jeu->manche().echeanceMs.value_or(-1), std::int64_t{61000});
    }

    void sablierRapideDure30s()
    {
        auto jeu = creerJeu();
        jeu->nouvellePartie(deuxJoueurs(Prereglage::Rapide));
        jeu->annoncer(0, 7, 0);
        QCOMPARE(jeu->manche().echeanceMs.value_or(-1), std::int64_t{30000});
    }

    void baisserSonAnnonceAutorise()
    {
        auto jeu = creerJeu();
        jeu->nouvellePartie(deuxJoueurs());
        jeu->annoncer(0, 7, 0);
        QVERIFY(jeu->annoncer(0, 5, 10) == RefusAnnonce::Aucun);
        const auto a = jeu->manche().annonces;
        QCOMPARE(a.size(), std::size_t{1});
        QCOMPARE(a[0].coups, 5);
    }

    void monterSonAnnonceRefuse()
    {
        auto jeu = creerJeu();
        jeu->nouvellePartie(deuxJoueurs());
        jeu->annoncer(0, 5, 0);
        QVERIFY(jeu->annoncer(0, 7, 10) == RefusAnnonce::PlusHaute);
        QCOMPARE(jeu->manche().annonces[0].coups, 5);
    }

    void nombreHorsBornesRefuse()
    {
        auto jeu = creerJeu();
        jeu->nouvellePartie(deuxJoueurs());
        QVERIFY(jeu->annoncer(0, 0, 0) == RefusAnnonce::NombreInvalide);
        QVERIFY(jeu->annoncer(0, 100, 0) == RefusAnnonce::NombreInvalide);
        QVERIFY(jeu->manche().annonces.empty());
    }

    void joueurInconnuRefuse()
    {
        auto jeu = creerJeu();
        jeu->nouvellePartie(deuxJoueurs());
        QVERIFY(jeu->annoncer(2, 5, 0) == RefusAnnonce::JoueurInconnu);
    }

    void egaliteDepartageeParLInstantDuBuzzer()
    {
        auto jeu = creerJeu();
        jeu->nouvellePartie(deuxJoueurs());
        jeu->annoncer(1, 6, 2000); // Bruno valide en premier...
        jeu->annoncer(0, 6, 1500); // ... mais Alice avait appuyé sur son buzzer avant
        QCOMPARE(jeu->manche().annonces[0].joueur, 0);
    }

    void finDuSablierLanceLaDemonstration()
    {
        auto jeu = creerJeu();
        jeu->nouvellePartie(deuxJoueurs());
        t_ = 1000;
        jeu->annoncer(0, 7, 1000);
        jeu->annoncer(1, 5, 1200);
        t_ = 61000;
        jeu->actualiser();
        QVERIFY(jeu->manche().phase == Phase::Demonstration);
        QCOMPARE(jeu->manche().demonstrateur.value_or(-1), 1);
    }

    void reflexionRapideSansAnnonceEchoue()
    {
        auto jeu = creerJeu();
        jeu->nouvellePartie(deuxJoueurs(Prereglage::Rapide));
        t_ = 180000;
        jeu->actualiser();
        QVERIFY(jeu->manche().phase == Phase::Resultat);
        QVERIFY(!jeu->manche().gagnant.has_value());
    }

    void deplacerInterditHorsDemonstration()
    {
        auto jeu = creerJeu();
        jeu->nouvellePartie(deuxJoueurs());
        QVERIFY(!jeu->deplacer({Couleur::Rouge, Direction::Est}).has_value());
        QVERIFY(positionDe(*jeu, Couleur::Rouge) == (Case{2, 1}));
    }

    void glissadeSArreteAuBordSansMur()
    {
        EtatPartie sansMurs = positionDeTest();
        sansMurs.plateau = Plateau{};
        auto jeu = creerJeu(pileDeTest(), sansMurs);
        QVERIFY(jeu->deplacer({Couleur::Rouge, Direction::Est})->arrivee == (Case{15, 1}));
    }
};

QTEST_GUILESS_MAIN(TestPortPartie)
#include "tst_port_partie.moc"
