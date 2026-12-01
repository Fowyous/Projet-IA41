// Tests du modèle de vue pendant une partie : joueurs, annonces, temps, routage du clavier.
#include <QSignalSpy>
#include <QtTest>

#include "../commun/planificateur_manuel.hpp"
#include "adaptateurs/fausse_logique/fausse_logique.hpp"
#include "adaptateurs/fausse_logique/faux_solveur.hpp"
#include "adaptateurs/logique_reelle/logique_reelle.hpp"
#include "presentation/bruitages.hpp"
#include "presentation/modele_joueurs.hpp"
#include "presentation/modele_partie.hpp"
#include "presentation/modele_robots.hpp"

using namespace rr;

class TestModeleManche : public QObject {
    Q_OBJECT

    std::int64_t t_ = 0;
    std::unique_ptr<FausseLogique> jeu_;
    PlanificateurManuel temps_;
    FauxSolveur solveur_{temps_.planificateur()};
    std::unique_ptr<ModelePartie> p_;

    QVariant role(int ligne, const char* nom)
    {
        ModeleJoueurs* j = p_->joueurs();
        const int r = j->roleNames().key(nom, -1);
        return j->data(j->index(ligne), r);
    }

    void touche(int code, const QString& texte) { p_->toucheAppuyee(code, texte); }
    void annonce(int code, const QString& buzzer, const QString& chiffres)
    {
        touche(code, buzzer);
        for (QChar c : chiffres)
            touche(Qt::Key_0 + c.digitValue(), QString(c));
        touche(Qt::Key_Return, "\r");
    }

private slots:
    void init()
    {
        t_ = 0;
        jeu_ = std::make_unique<FausseLogique>(positionDeTest(), pileDeTest(), [this] { return t_; });
        p_ = std::make_unique<ModelePartie>(*jeu_, solveur_, false);
        p_->nouvellePartie({"Alice", "Bruno"}, {"S", "L"}, "classique", 0);
    }

    // Sens du dernier déplacement d'un robot (décisions 13 et 39), "" si absent.
    QString sens(const QString& lettre)
    {
        ModeleRobots* r = p_->robots();
        for (int i = 0; i < r->rowCount(); ++i)
            if (r->data(r->index(i), ModeleRobots::Lettre).toString() == lettre)
                return r->data(r->index(i), ModeleRobots::Sens).toString();
        return {};
    }

    void enDemonstration()
    {
        annonce(Qt::Key_S, "s", "5");
        t_ = 61000;
        p_->actualiser();
        QCOMPARE(p_->phase(), QString("demonstration"));
    }

    void sensParDefautNord()
    {
        for (const char* l : {"R", "V", "B", "J"})
            QCOMPARE(sens(l), QString("N"));
    }

    void sensSuitLeDernierCoup()
    {
        enDemonstration();
        touche(Qt::Key_R, "r");
        touche(Qt::Key_Right, "");
        QCOMPARE(sens("R"), QString("E"));
        touche(Qt::Key_Down, "");
        QCOMPARE(sens("R"), QString("S"));
        QCOMPARE(sens("V"), QString("N"));
    }

    void sensGardeApresRetour()
    {
        enDemonstration();
        touche(Qt::Key_R, "r");
        touche(Qt::Key_Right, "");
        touche(Qt::Key_Down, "");
        p_->abandonner(); // échec : les robots reviennent à leur place
        QCOMPARE(sens("R"), QString("S"));
    }

    void sensRepartANordANouvellePartie()
    {
        // Revue : « Rejouer » ou une nouvelle partie repart avec l'œil vers le haut.
        enDemonstration();
        touche(Qt::Key_R, "r");
        touche(Qt::Key_Right, "");
        QCOMPARE(sens("R"), QString("E"));
        p_->nouvellePartie({"Alice", "Bruno"}, {"S", "L"}, "classique", 0);
        QCOMPARE(sens("R"), QString("N"));
    }

    void sensSuitLaCouleurPasLaPosition()
    {
        // Revue : si la logique renvoie les robots dans un autre ordre, l'œil reste au même robot.
        ModeleRobots m;
        m.mettreAJour({{Couleur::Rouge, {0, 0}}, {Couleur::Vert, {1, 0}}});
        m.orienter(Couleur::Rouge, Direction::Est);
        m.mettreAJour({{Couleur::Vert, {1, 0}}, {Couleur::Rouge, {0, 0}}});
        QCOMPARE(m.data(m.index(0), ModeleRobots::Lettre).toString(), QString("V"));
        QCOMPARE(m.data(m.index(0), ModeleRobots::Sens).toString(), QString("N"));
        QCOMPARE(m.data(m.index(1), ModeleRobots::Sens).toString(), QString("E"));
    }

    void sensGardeEntreLesManches()
    {
        enDemonstration();
        touche(Qt::Key_R, "r");
        touche(Qt::Key_Right, "");
        touche(Qt::Key_Down, "");
        touche(Qt::Key_Left, ""); // réussi en 3
        QCOMPARE(p_->phase(), QString("resultat"));
        p_->mancheSuivante();
        QCOMPARE(sens("R"), QString("O"));
    }

    void nouvellePartieRemplitLesJoueurs()
    {
        QCOMPARE(p_->joueurs()->rowCount(), 2);
        QCOMPARE(role(0, "prenom").toString(), QString("Alice"));
        QCOMPARE(role(1, "touche").toString(), QString("L"));
        QCOMPARE(role(0, "cibles").toInt(), 0);
        QCOMPARE(p_->phase(), QString("reflexion"));
    }

    void ciblesDuPlateauEnPartie()
    {
        const QVariantList cibles = p_->cibles();
        QCOMPARE(cibles.size(), 17);
        int choisies = 0;
        for (const QVariant& v : cibles)
            if (v.toMap().value("choisie").toBool()) {
                ++choisies;
                QCOMPARE(v.toMap().value("colonne").toInt(), 3);
                QCOMPARE(v.toMap().value("ligne").toInt(), 5);
            }
        QCOMPARE(choisies, 1);
        QVERIFY(p_->diagonales().isEmpty());
    }

    void cibleChoisieSuitLaManche()
    {
        p_->mettreEnPause();
        p_->reprendre(false); // autre cible : le triangle jaune
        int choisies = 0;
        for (const QVariant& v : p_->cibles())
            if (v.toMap().value("choisie").toBool()) {
                ++choisies;
                QCOMPARE(v.toMap().value("forme").toString(), QString("triangle"));
            }
        QCOMPARE(choisies, 1);
    }

    void nouvellePartieAvecIA()
    {
        p_->nouvellePartie({"Alice", QString::fromUtf8("IA · moyen")}, {"S", ""}, "classique", 0, {"", "moyen"});
        QVERIFY(!role(0, "estIA").toBool());
        QVERIFY(role(1, "estIA").toBool());
        p_->ouvrirSaisie(1); // l'IA n'a pas de saisie
        QCOMPARE(p_->saisiesOuvertes(), QList<int>{});
        QVERIFY(!p_->toucheAppuyee(Qt::Key_L, "l"));
        annonce(Qt::Key_S, "s", "7");
        QCOMPARE(role(0, "annonce").toInt(), 7);
    }

    void buzzerPuisChiffresPuisEntreeAnnonce()
    {
        annonce(Qt::Key_S, "s", "7");
        QCOMPARE(role(0, "annonce").toInt(), 7);
        QCOMPARE(role(0, "rang").toInt(), 1);
        QCOMPARE(p_->phase(), QString("sablier"));
        QCOMPARE(p_->tempsRestantMs(), 60000);
    }

    void instantPrisAuBuzzerPasALaValidation()
    {
        t_ = 1000;
        touche(Qt::Key_S, "s");            // Alice appuie la première
        t_ = 2000;
        annonce(Qt::Key_L, "l", "6");      // Bruno annonce 6 tout de suite
        t_ = 3000;
        touche(Qt::Key_6, "6");            // Alice tape ensuite 6
        touche(Qt::Key_Return, "\r");
        QCOMPARE(role(0, "rang").toInt(), 1);
        QCOMPARE(role(1, "rang").toInt(), 2);
    }

    void deuxSaisiesEnParallele()
    {
        touche(Qt::Key_S, "s");
        touche(Qt::Key_L, "l");
        touche(Qt::Key_5, "5");
        touche(Qt::Key_Return, "\r");
        QCOMPARE(role(1, "annonce").toInt(), 5);
        QCOMPARE(role(0, "annonce").toInt(), 0);
        QCOMPARE(role(0, "saisie").toString(), QString(""));
        touche(Qt::Key_8, "8");            // va maintenant à la saisie encore ouverte d'Alice
        QCOMPARE(role(0, "saisie").toString(), QString("8"));
    }

    void chiffresAzertySansMajuscule()
    {
        touche(Qt::Key_S, "s");
        touche(Qt::Key_Eacute, QString::fromUtf8("é")); // touche « 2 » d'un clavier AZERTY, sans majuscule
        QCOMPARE(role(0, "saisie").toString(), QString("2"));
    }

    void refusAfficheUnMessage()
    {
        annonce(Qt::Key_S, "s", "5");
        annonce(Qt::Key_S, "s", "7");
        QCOMPARE(p_->message(), QString("On ne peut que baisser son annonce."));
        QCOMPARE(role(0, "annonce").toInt(), 5);
    }

    void lettreRobotEnDemonstration()
    {
        annonce(Qt::Key_S, "s", "3");
        t_ = 61000;
        p_->actualiser();
        QCOMPARE(p_->phase(), QString("demonstration"));
        QCOMPARE(p_->demonstrateur(), 0);
        touche(Qt::Key_R, "r");
        touche(Qt::Key_Right, "");
        const QVariantList n = p_->nomenclature();
        QCOMPARE(n.size(), 1);
        const QVariantMap coup = n[0].toMap();
        QCOMPARE(coup.value("numero").toInt(), 1);
        QCOMPARE(coup.value("lettre").toString(), QString("R"));
        QCOMPARE(coup.value("direction").toString(), QString("E"));
        QCOMPARE(coup.value("arrivee").toString(), QString("P2"));
    }

    void tempsRestantDecroit()
    {
        annonce(Qt::Key_S, "s", "5");
        t_ = 15000;
        p_->actualiser();
        QCOMPARE(p_->tempsRestantMs(), 45000);
    }

    void cibleNotifieeALaMancheSuivante()
    {
        annonce(Qt::Key_S, "s", "3");
        t_ = 61000;
        p_->actualiser();
        touche(Qt::Key_R, "r");
        touche(Qt::Key_Right, "");
        touche(Qt::Key_Down, "");
        touche(Qt::Key_Left, "");
        QCOMPARE(p_->phase(), QString("resultat"));
        QCOMPARE(p_->gagnant(), 0);
        QSignalSpy spy(p_.get(), &ModelePartie::etatChanged);
        touche(Qt::Key_Return, "\r");
        QCOMPARE(p_->cible().value("forme").toString(), QString("triangle"));
        QVERIFY(spy.count() >= 1);
        QCOMPARE(role(0, "cibles").toInt(), 1);
    }

    void classementTrieParCibles()
    {
        annonce(Qt::Key_L, "l", "3");      // Bruno gagne la première manche
        t_ = 61000;
        p_->actualiser();
        touche(Qt::Key_R, "r");
        touche(Qt::Key_Right, "");
        touche(Qt::Key_Down, "");
        touche(Qt::Key_Left, "");
        const QVariantList c = p_->classement();
        QCOMPARE(c.size(), 2);
        QCOMPARE(c[0].toMap().value("prenom").toString(), QString("Bruno"));
        QCOMPARE(c[0].toMap().value("cibles").toInt(), 1);
        QCOMPARE(c[1].toMap().value("prenom").toString(), QString("Alice"));
        QCOMPARE(c[1].toMap().value("rang").toInt(), 2);
    }

    void autreCibleChangeLaCibleAffichee()
    {
        annonce(Qt::Key_S, "s", "5");
        QSignalSpy spy(p_.get(), &ModelePartie::etatChanged);
        p_->mettreEnPause();
        p_->reprendre(false);
        QCOMPARE(p_->cible().value("forme").toString(), QString("triangle"));
        QVERIFY(spy.count() >= 1);
    }

    void reappuyerNeChangePasLInstant()
    {
        t_ = 1000;
        touche(Qt::Key_S, "s");
        touche(Qt::Key_5, "5");
        t_ = 3000;
        annonce(Qt::Key_L, "l", "5");
        t_ = 4000;
        touche(Qt::Key_S, "s");            // nouvel appui (ou répétition de la touche) : rien ne doit changer
        QCOMPARE(role(0, "saisie").toString(), QString("5"));
        touche(Qt::Key_Return, "\r");
        QCOMPARE(role(0, "rang").toInt(), 1);
    }

    void saisiesOuvertesSuiventLesSaisies()
    {
        touche(Qt::Key_S, "s");
        QCOMPARE(p_->saisiesOuvertes(), (QList<int>{0}));
        touche(Qt::Key_5, "5");
        touche(Qt::Key_Return, "\r");
        QVERIFY(p_->saisiesOuvertes().isEmpty());
    }

    void messageEffaceAuChangementDePhase()
    {
        annonce(Qt::Key_S, "s", "5");
        annonce(Qt::Key_S, "s", "7");
        QVERIFY(!p_->message().isEmpty());
        t_ = 61000;
        p_->actualiser();
        QCOMPARE(p_->phase(), QString("demonstration"));
        QCOMPARE(p_->message(), QString());
    }

    void echapMetEnPause()
    {
        touche(Qt::Key_Escape, "");
        QVERIFY(p_->enPause());
        touche(Qt::Key_Escape, "");
        QVERIFY(!p_->enPause());
    }

    void toucheInconnueNonPrise()
    {
        QVERIFY(!p_->toucheAppuyee(Qt::Key_X, "x"));
    }

    void bruitagesSuiventLaPartie()
    {
        // Décision 27 : les bruitages naissent des événements de la partie, un seul son par changement.
        QStringList joues;
        Bruitages b(*p_, [&joues](const QString& son) { joues << son; });
        annonce(Qt::Key_S, "s", "5");
        annonce(Qt::Key_L, "l", "4");
        t_ = 61000;
        p_->actualiser(); // fin du sablier : Bruno (4) démontre
        touche(Qt::Key_R, "r");
        touche(Qt::Key_Right, "");
        p_->abandonner(); // Bruno échoue : Alice démontre
        touche(Qt::Key_R, "r");
        touche(Qt::Key_Right, "");
        touche(Qt::Key_Down, "");
        touche(Qt::Key_Left, ""); // la solution : réussite
        QCOMPARE(joues, (QStringList{"annonce", "annonce", "demonstration", "coup", "echec", "coup", "coup", "reussite"}));
    }

    void musiqueSeulementHorsPartie()
    {
        // Musique des menus (comme dans les jeux de foot) : elle accompagne l'accueil et les réglages, se tait pendant
        // la partie (pause comprise), revient à la fin de partie et quand on quitte.
        p_->quitterPartie();
        QList<bool> etats;
        MusiqueDesMenus m(*p_, [&etats](bool joue) { etats << joue; });
        QCOMPARE(etats, QList<bool>{true}); // dès l'accueil
        p_->nouvellePartie({"Alice", "Bruno"}, {"S", "L"}, "classique", 1);
        QCOMPARE(etats, (QList<bool>{true, false}));
        annonce(Qt::Key_S, "s", "5");
        p_->mettreEnPause(); // la pause ne la relance pas
        p_->reprendre(true);
        t_ = 61000;
        p_->actualiser();
        touche(Qt::Key_R, "r");
        touche(Qt::Key_Right, "");
        touche(Qt::Key_Down, "");
        touche(Qt::Key_Left, ""); // la manche gagnée : 1 cible pour gagner
        p_->mancheSuivante();     // fin de partie
        QCOMPARE(p_->phase(), QString("fin"));
        QCOMPARE(etats, (QList<bool>{true, false, true}));
        p_->quitterPartie();
        QCOMPARE(etats, (QList<bool>{true, false, true})); // déjà en route : rien de plus
    }

    void editionTransmiseALaLogique()
    {
        LogiqueReelle logique([this] { return t_; }, 3);
        ModelePartie p(logique, solveur_, false);
        p.nouvellePartie({"Alice", "Bruno"}, {"S", "L"}, "classique", 0, {}, "2013");
        QCOMPARE(p.robots()->rowCount(), 5);
        p.nouvellePartie({"Alice", "Bruno"}, {"S", "L"}, "classique", 0, {}, "1999");
        QCOMPARE(p.robots()->rowCount(), 4);
    }
};

QTEST_GUILESS_MAIN(TestModeleManche)
#include "tst_modele_manche.moc"
