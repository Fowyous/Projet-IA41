// Tests de contrat du déroulement d'une partie (port Jeu), avec une horloge manuelle, sur la doublure puis sur la
// vraie logique. La doublure déroule sa pile dans l'ordre ; la vraie logique tire chaque cible au hasard parmi celles
// du plateau et fait partir le sablier seul après 5 min de réflexion (livrets) : les tests qui en dépendent le disent.
#include <QtTest>

#include <memory>

#include "implementations.hpp"
#include "ports/port_jeu.hpp"

using namespace rr;

class TestPortPartie : public QObject {
    Q_OBJECT

    contrat::Implementation impl_;
    std::int64_t t_ = 0;

    bool logique() const { return impl_ == contrat::Implementation::Logique; }

    std::unique_ptr<PortJeu> creerJeu(std::vector<Cible> pile = pileDeTest(), EtatPartie depart = positionDeTest())
    {
        return contrat::creer(impl_, std::move(depart), std::move(pile), [this] { return t_; });
    }

public:
    explicit TestPortPartie(contrat::Implementation impl) : impl_(impl) { setObjectName(contrat::nom(impl)); }

private:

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

    // Lance une partie, enregistre les annonces {joueur, coups} et fait expirer le sablier.
    void jusquALaDemonstration(PortJeu& jeu, std::vector<std::pair<int, int>> annonces,
                               Prereglage chrono = Prereglage::Classique, int cibles = 0)
    {
        jeu.nouvellePartie(deuxJoueurs(chrono, cibles));
        for (auto [joueur, coups] : annonces)
            jeu.annoncer(joueur, coups, t_++);
        t_ += 61000;
        jeu.actualiser();
    }

    static void solution(PortJeu& jeu)
    {
        jeu.deplacer({Couleur::Rouge, Direction::Est});
        jeu.deplacer({Couleur::Rouge, Direction::Sud});
        jeu.deplacer({Couleur::Rouge, Direction::Ouest});
    }

private slots:
    void init() { t_ = 0; }

    void demonstrationReussieDonneLaCible()
    {
        auto jeu = creerJeu();
        jusquALaDemonstration(*jeu, {{0, 3}});
        solution(*jeu);
        QVERIFY(jeu->manche().phase == Phase::Resultat);
        QCOMPARE(jeu->manche().gagnant.value_or(-1), 0);
        QCOMPARE(jeu->manche().ciblesGagnees, (std::vector<int>{1, 0}));
        QCOMPARE(jeu->manche().coupsJoues, 3); // le bandeau du résultat affiche le nombre de coups de la solution
    }

    void reussirEnMoinsQueLAnnonceCompte()
    {
        auto jeu = creerJeu();
        jusquALaDemonstration(*jeu, {{0, 5}});
        solution(*jeu);
        QCOMPARE(jeu->manche().gagnant.value_or(-1), 0);
    }

    void annonceAtteinteSansReussiteEchoue()
    {
        auto jeu = creerJeu();
        jusquALaDemonstration(*jeu, {{0, 2}, {1, 3}});
        jeu->deplacer({Couleur::Rouge, Direction::Est});
        jeu->deplacer({Couleur::Rouge, Direction::Sud});
        QVERIFY(jeu->manche().phase == Phase::Demonstration);
        QCOMPARE(jeu->manche().demonstrateur.value_or(-1), 1);
        QCOMPARE(jeu->manche().coupsJoues, 0);
        QVERIFY(positionDe(*jeu, Couleur::Rouge) == (Case{2, 1}));
    }

    void abandonPasseAuSuivant()
    {
        auto jeu = creerJeu();
        jusquALaDemonstration(*jeu, {{0, 2}, {1, 3}});
        jeu->abandonnerDemonstration();
        QCOMPARE(jeu->manche().demonstrateur.value_or(-1), 1);
    }

    void personneNeReussitCibleRemiseDansLaPile()
    {
        auto jeu = creerJeu({pileDeTest()[0], pileDeTest()[1]});
        jusquALaDemonstration(*jeu, {{0, 4}});
        jeu->abandonnerDemonstration();
        QVERIFY(jeu->manche().phase == Phase::Resultat);
        QVERIFY(!jeu->manche().gagnant.has_value());
        jeu->mancheSuivante();
        if (logique()) { // tirage au hasard : la cible remise peut ressortir ; le retour en pioche est testé dans la logique
            QCOMPARE(jeu->manche().numero, 2);
            QVERIFY(jeu->manche().phase == Phase::Reflexion);
            return;
        }
        QVERIFY(jeu->etat().cible.forme == Forme::Triangle);
        jeu->annoncer(0, 4, t_++);
        t_ += 61000;
        jeu->actualiser();
        jeu->abandonnerDemonstration();
        jeu->mancheSuivante();
        QVERIFY(jeu->etat().cible.forme == Forme::Carre);
    }

    void demonstrationRapideExpire()
    {
        auto jeu = creerJeu();
        jeu->nouvellePartie(deuxJoueurs(Prereglage::Rapide));
        jeu->annoncer(0, 2, 0);
        jeu->annoncer(1, 3, 1);
        t_ = 30000;
        jeu->actualiser();
        QCOMPARE(jeu->manche().demonstrateur.value_or(-1), 0);
        t_ += 60000;
        jeu->actualiser();
        QCOMPARE(jeu->manche().demonstrateur.value_or(-1), 1);
    }

    void robotsRestentEntreDeuxManches()
    {
        auto jeu = creerJeu();
        jusquALaDemonstration(*jeu, {{0, 3}});
        solution(*jeu);
        jeu->mancheSuivante();
        QCOMPARE(jeu->manche().numero, 2);
        QVERIFY(jeu->manche().phase == Phase::Reflexion);
        QVERIFY(positionDe(*jeu, Couleur::Rouge) == (Case{3, 5}));
        if (logique()) // cible tirée au hasard, mais jamais celle qui vient d'être gagnée
            QVERIFY(!(jeu->etat().cible.position == (Case{3, 5})));
        else {
            QVERIFY(jeu->etat().cible.forme == Forme::Triangle);
            QVERIFY(jeu->etat().cible.position == (Case{12, 6}));
        }
    }

    void finQuandUnJoueurAtteintLeNombre()
    {
        auto jeu = creerJeu();
        jusquALaDemonstration(*jeu, {{0, 3}}, Prereglage::Classique, 1);
        solution(*jeu);
        jeu->mancheSuivante();
        QVERIFY(jeu->manche().phase == Phase::FinDePartie);
        QCOMPARE(jeu->manche().gagnant.value_or(-1), 0);
    }

    void pauseFigeLeChrono()
    {
        auto jeu = creerJeu();
        jeu->nouvellePartie(deuxJoueurs());
        t_ = 1000;
        jeu->annoncer(0, 5, 1000); // échéance 61000
        t_ = 11000;
        jeu->mettreEnPause();
        t_ = 100000;
        jeu->actualiser();
        QVERIFY(jeu->manche().phase == Phase::Sablier);
        jeu->reprendre(true);
        QCOMPARE(jeu->manche().echeanceMs.value_or(-1), std::int64_t{150000});
    }

    void autreCibleApresPause()
    {
        auto jeu = creerJeu();
        jeu->nouvellePartie(deuxJoueurs());
        jeu->annoncer(0, 5, 0);
        jeu->mettreEnPause();
        jeu->reprendre(false);
        QVERIFY(jeu->manche().phase == Phase::Reflexion);
        QVERIFY(jeu->manche().annonces.empty());
        if (logique()) { // nouvelle manche, cible au hasard ; sablier automatique 5 min après (livrets)
            QCOMPARE(jeu->manche().numero, 2);
            QCOMPARE(jeu->manche().echeanceMs.value_or(-1), std::int64_t{300000});
        } else {
            QVERIFY(jeu->etat().cible.forme == Forme::Triangle);
            QVERIFY(!jeu->manche().echeanceMs.has_value());
        }
    }

    void pauseEnDemonstrationSansConsequence()
    {
        auto jeu = creerJeu();
        jusquALaDemonstration(*jeu, {{0, 3}, {1, 4}});
        jeu->mettreEnPause();
        jeu->reprendre(false);
        QVERIFY(jeu->manche().phase == Phase::Demonstration);
        QCOMPARE(jeu->manche().demonstrateur.value_or(-1), 0);
        QVERIFY(jeu->etat().cible.forme == Forme::Carre);
    }

    void actionsRefuseesPendantLaPause()
    {
        auto jeu = creerJeu();
        jusquALaDemonstration(*jeu, {{0, 3}});
        jeu->mettreEnPause();
        QVERIFY(jeu->manche().enPause);
        QVERIFY(!jeu->deplacer({Couleur::Rouge, Direction::Est}).has_value());
        auto autre = creerJeu();
        autre->nouvellePartie(deuxJoueurs());
        autre->mettreEnPause();
        QVERIFY(autre->annoncer(0, 5, 0) == RefusAnnonce::PhaseInterdite);
    }

    void finQuandLaPileEstVide()
    {
        if (logique())
            QSKIP("la vraie logique joue toutes les cibles du plateau : la pioche vide est testée dans la logique");
        auto jeu = creerJeu({pileDeTest()[0]});
        jusquALaDemonstration(*jeu, {{0, 3}});
        solution(*jeu);
        jeu->mancheSuivante();
        QVERIFY(jeu->manche().phase == Phase::FinDePartie);
        QCOMPARE(jeu->manche().gagnant.value_or(-1), 0);
    }

    void nouvellePartieCommenceEnReflexion()
    {
        auto jeu = creerJeu();
        jeu->nouvellePartie(deuxJoueurs());
        const EtatManche m = jeu->manche();
        QVERIFY(m.phase == Phase::Reflexion);
        QCOMPARE(m.numero, 1);
        QCOMPARE(m.ciblesGagnees, (std::vector<int>{0, 0}));
        if (logique()) // le sablier part seul après 5 min sans annonce (livrets)
            QCOMPARE(m.echeanceMs.value_or(-1), std::int64_t{300000});
        else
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
        if (logique()) { // livrets : la cible est remélangée et une autre est tirée aussitôt
            QVERIFY(jeu->manche().phase == Phase::Reflexion);
            QCOMPARE(jeu->manche().numero, 2);
            return;
        }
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

int main(int argc, char** argv)
{
    return contrat::executerSurLesDeux<TestPortPartie>(argc, argv);
}
#include "tst_port_partie.moc"
