// Tests du modèle de vue de la préparation (décision 22).
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include "presentation/modele_preparation.hpp"

class TestModelePreparation : public QObject {
    Q_OBJECT

    QTemporaryDir dossier_;

    static QString erreur(ModelePreparation& m, int ligne)
    {
        return m.data(m.index(ligne), m.roleNames().key("erreur")).toString();
    }

private slots:
    void initTestCase()
    {
        QVERIFY(dossier_.isValid());
        // Les réglages des tests vont dans un dossier temporaire, jamais dans ceux de l'utilisateur.
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, dossier_.path());
    }

    void init() { QSettings(QSettings::IniFormat, QSettings::UserScope, "RasendeRoboter", "Frontend").clear(); }

    void defautDeuxJoueursClassique()
    {
        ModelePreparation m;
        QCOMPARE(m.rowCount(), 2);
        QCOMPARE(m.chrono(), QString("classique"));
        QCOMPARE(m.ciblesPourGagner(), 8);
        QVERIFY(!m.valide());
    }

    void ciblesSuiventLeNombreDeJoueurs()
    {
        ModelePreparation m;
        m.ajouterJoueur();
        QCOMPARE(m.ciblesPourGagner(), 6);
        m.ajouterJoueur();
        QCOMPARE(m.ciblesPourGagner(), 5);
        m.ajouterJoueur();
        QCOMPARE(m.ciblesPourGagner(), 0);
    }

    void ciblesModifieesNeSuiventPlus()
    {
        ModelePreparation m;
        m.setCiblesPourGagner(3);
        m.ajouterJoueur();
        QCOMPARE(m.ciblesPourGagner(), 3);
    }

    void huitJoueursAuPlus()
    {
        ModelePreparation m;
        for (int i = 0; i < 7; ++i)
            m.ajouterJoueur();
        QCOMPARE(m.rowCount(), 8);
        m.retirerJoueur(0);
        m.retirerJoueur(0);
        for (int i = 0; i < 6; ++i)
            m.retirerJoueur(0);
        QCOMPARE(m.rowCount(), 1); // jamais moins d'un joueur
    }

    void peutAjouterEstNotifie()
    {
        ModelePreparation m;
        for (int i = 0; i < 6; ++i)
            m.ajouterJoueur();
        QVERIFY(!m.peutAjouter());
        QSignalSpy spy(&m, &ModelePreparation::changed);
        m.retirerJoueur(0);
        QVERIFY(m.peutAjouter());
        QVERIFY(spy.count() >= 1);
    }

    void modificateurSeulIgnore()
    {
        // Maj, Ctrl, Alt… seuls (constaté au vrai clavier : Maj+Tab affichait une erreur).
        ModelePreparation m;
        m.attribuerTouche(0, Qt::Key_S, "s");
        for (int code : {Qt::Key_Shift, Qt::Key_Control, Qt::Key_Alt, Qt::Key_AltGr, Qt::Key_Meta, Qt::Key_CapsLock}) {
            QCOMPARE(m.attribuerTouche(0, code, ""), QString());
            QCOMPARE(erreur(m, 0), QString());
            QCOMPARE(m.touches().at(0), QString("S"));
        }
    }

    void ajouterIASansPrenomNiTouche()
    {
        ModelePreparation m;
        m.retirerJoueur(1);
        m.setPrenom(0, "Alice");
        m.attribuerTouche(0, Qt::Key_S, "s");
        m.ajouterIA();
        QCOMPARE(m.rowCount(), 2);
        QVERIFY(m.data(m.index(1), m.roleNames().key("estIA")).toBool());
        QCOMPARE(m.data(m.index(1), m.roleNames().key("niveau")).toString(), QString("moyen"));
        QVERIFY2(m.valide(), qPrintable(m.raisonInvalide()));
        QCOMPARE(m.niveaux(), (QStringList{"", "moyen"}));
        QCOMPARE(m.touches(), (QStringList{"S", ""}));
    }

    void auMoinsUnHumain()
    {
        ModelePreparation m;
        m.retirerJoueur(1);
        m.ajouterIA();
        m.retirerJoueur(0);
        QCOMPARE(m.rowCount(), 1);
        QVERIFY(!m.valide());
        QCOMPARE(m.raisonInvalide(), QString::fromUtf8("Il faut au moins un joueur humain."));
    }

    void nomsDesIA()
    {
        ModelePreparation m;
        m.retirerJoueur(1);
        m.setPrenom(0, "Alice");
        m.ajouterIA();
        QCOMPARE(m.prenoms(), (QStringList{"Alice", QString::fromUtf8("IA · moyen")}));
        m.ajouterIA();
        m.setNiveau(2, "facile");
        QCOMPARE(m.prenoms(),
                 (QStringList{"Alice", QString::fromUtf8("IA 1 · moyen"), QString::fromUtf8("IA 2 · facile")}));
        m.setNiveau(2, "absurde"); // ignoré
        QCOMPARE(m.niveaux().at(2), QString("facile"));
    }

    void preparerPourContreIA()
    {
        ModelePreparation m;
        m.preparerPour(true);
        QCOMPARE(m.niveaux(), (QStringList{"", "", "moyen"}));
        m.preparerPour(true); // déjà une IA : rien de plus
        QCOMPARE(m.rowCount(), 3);
        m.preparerPour(false);
        QCOMPARE(m.niveaux(), (QStringList{"", ""}));
    }

    void niveauxMemorises()
    {
        {
            ModelePreparation m;
            m.setPrenom(0, "Alice");
            m.attribuerTouche(0, Qt::Key_S, "s");
            m.retirerJoueur(1);
            m.ajouterIA();
            m.setNiveau(1, "difficile");
            m.memoriser();
        }
        ModelePreparation relu;
        QCOMPARE(relu.niveaux(), (QStringList{"", "difficile"}));
        QVERIFY(relu.valide());
    }

    void toucheEnDoubleRefusee()
    {
        ModelePreparation m;
        m.setPrenom(0, "Alice");
        QCOMPARE(m.attribuerTouche(0, Qt::Key_S, "s"), QString());
        const QString raison = m.attribuerTouche(1, Qt::Key_S, "s");
        QVERIFY2(raison.startsWith(QString::fromUtf8("Touche déjà prise")), qPrintable(raison));
        QCOMPARE(erreur(m, 1), raison);
        QCOMPARE(m.touches().at(1), QString());
    }

    void toucheReserveeRefusee()
    {
        ModelePreparation m;
        const QString reservee = QString::fromUtf8("Touche réservée au jeu.");
        QCOMPARE(m.attribuerTouche(0, Qt::Key_Return, "\r"), reservee);
        QCOMPARE(m.attribuerTouche(0, Qt::Key_Escape, ""), reservee);
        QCOMPARE(m.attribuerTouche(0, Qt::Key_Up, ""), reservee);
        QCOMPARE(m.attribuerTouche(0, Qt::Key_5, "5"), reservee);
        QCOMPARE(m.attribuerTouche(0, Qt::Key_Eacute, QString::fromUtf8("é")), reservee); // « 2 » en AZERTY
    }

    void valideQuandToutEstRempli()
    {
        ModelePreparation m;
        m.setPrenom(0, "Alice");
        m.setPrenom(1, "Bruno");
        m.attribuerTouche(0, Qt::Key_S, "s");
        QVERIFY(!m.valide());
        QVERIFY(!m.raisonInvalide().isEmpty());
        m.attribuerTouche(1, Qt::Key_L, "l");
        QVERIFY(m.valide());
        QCOMPARE(m.raisonInvalide(), QString());
        QCOMPARE(m.touches(), (QStringList{"S", "L"}));
    }

    void memoriseEtRelit()
    {
        {
            ModelePreparation m;
            m.setPrenom(0, "Alice");
            m.setPrenom(1, "Bruno");
            m.attribuerTouche(0, Qt::Key_S, "s");
            m.attribuerTouche(1, Qt::Key_L, "l");
            m.setChrono("rapide");
            m.memoriser();
        }
        ModelePreparation relu;
        QCOMPARE(relu.prenoms(), (QStringList{"Alice", "Bruno"}));
        QCOMPARE(relu.touches(), (QStringList{"S", "L"}));
        QCOMPARE(relu.chrono(), QString("rapide"));
        QVERIFY(relu.valide());
    }

    void editionChoisieEtMemorisee()
    {
        {
            ModelePreparation m;
            QCOMPARE(m.edition(), QString("1999"));
            QSignalSpy change(&m, &ModelePreparation::changed);
            m.setEdition("2013");
            QCOMPARE(change.count(), 1);
            m.setEdition("2020"); // inconnue : ignorée
            QCOMPARE(m.edition(), QString("2013"));
            m.memoriser();
        }
        QCOMPARE(ModelePreparation().edition(), QString("2013"));
    }
};

QTEST_GUILESS_MAIN(TestModelePreparation)
#include "tst_modele_preparation.moc"
