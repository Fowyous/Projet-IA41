// Tests de contrat du port Jeu, hors partie (déplacements, simulation, cible). Ils s'exécutent sur la doublure puis
// sur la vraie logique (jonction) : les mêmes tests s'appliquent aux deux.
#include <QtTest>

#include <memory>

#include "implementations.hpp"
#include "ports/port_jeu.hpp"

using namespace rr;

namespace {

Case positionDe(const PortJeu& jeu, Couleur c)
{
    for (const Robot& r : jeu.etat().robots)
        if (r.couleur == c)
            return r.position;
    return Case{-1, -1};
}

} // namespace

class TestPortJeu : public QObject {
    Q_OBJECT
    contrat::Implementation impl_;
    std::unique_ptr<PortJeu> creerJeu(EtatPartie depart = positionDeTest()) const
    {
        return contrat::creer(impl_, std::move(depart));
    }

public:
    explicit TestPortJeu(contrat::Implementation impl) : impl_(impl) { setObjectName(contrat::nom(impl)); }

private slots:
    void glisseJusquAuBord()
    {
        auto jeu = creerJeu();
        const auto d = jeu->deplacer({Couleur::Rouge, Direction::Est});
        QVERIFY(d.has_value());
        QVERIFY(d->depart == (Case{2, 1}));
        QVERIFY(d->arrivee == (Case{15, 1}));
    }

    void sArreteContreUnMur()
    {
        auto jeu = creerJeu();
        QVERIFY(jeu->deplacer({Couleur::Rouge, Direction::Sud})->arrivee == (Case{2, 12}));
        QVERIFY(jeu->deplacer({Couleur::Vert, Direction::Sud})->arrivee == (Case{5, 11}));
    }

    void sArreteContreUnRobot()
    {
        EtatPartie depart = positionDeTest();
        for (Robot& r : depart.robots)
            if (r.couleur == Couleur::Vert)
                r.position = Case{6, 1};
        auto jeu = creerJeu(depart);
        QVERIFY(jeu->deplacer({Couleur::Rouge, Direction::Est})->arrivee == (Case{5, 1}));
    }

    void coupNulRenvoieRien()
    {
        auto jeu = creerJeu();
        QVERIFY(jeu->deplacer({Couleur::Rouge, Direction::Nord})->arrivee == (Case{2, 0}));
        QVERIFY(!jeu->deplacer({Couleur::Rouge, Direction::Nord}).has_value());
        QVERIFY(positionDe(*jeu, Couleur::Rouge) == (Case{2, 0}));
    }

    void robotAbsentRenvoieRien()
    {
        auto jeu = creerJeu();
        QVERIFY(!jeu->deplacer({Couleur::Noir, Direction::Est}).has_value());
    }

    void cibleAtteinteParLaSolution()
    {
        auto jeu = creerJeu();
        QVERIFY(!jeu->cibleAtteinte());
        jeu->deplacer({Couleur::Rouge, Direction::Est});
        jeu->deplacer({Couleur::Rouge, Direction::Sud});
        jeu->deplacer({Couleur::Rouge, Direction::Ouest});
        QVERIFY(jeu->cibleAtteinte());
        QVERIFY(positionDe(*jeu, Couleur::Rouge) == (Case{3, 5}));
    }

    void deplacerApresCibleAtteinteEstIgnore()
    {
        auto jeu = creerJeu();
        jeu->deplacer({Couleur::Rouge, Direction::Est});
        jeu->deplacer({Couleur::Rouge, Direction::Sud});
        jeu->deplacer({Couleur::Rouge, Direction::Ouest});
        QVERIFY(!jeu->deplacer({Couleur::Bleu, Direction::Ouest}).has_value());
        QVERIFY(positionDe(*jeu, Couleur::Bleu) == (Case{12, 3}));
    }

    void simulerPartDuDepart()
    {
        auto jeu = creerJeu();
        jeu->deplacer({Couleur::Rouge, Direction::Nord});
        const auto d = jeu->simuler({{Couleur::Rouge, Direction::Est}});
        QCOMPARE(d.size(), std::size_t{1});
        QVERIFY(d[0].depart == (Case{2, 1}));
        QVERIFY(d[0].arrivee == (Case{15, 1}));
        QVERIFY(positionDe(*jeu, Couleur::Rouge) == (Case{2, 0})); // simuler ne change pas l'état
    }

    void simulerSArreteAuPremierCoupNul()
    {
        auto jeu = creerJeu();
        const auto d = jeu->simuler({{Couleur::Rouge, Direction::Nord},
                                     {Couleur::Rouge, Direction::Nord},
                                     {Couleur::Rouge, Direction::Est}});
        QCOMPARE(d.size(), std::size_t{1});
        QVERIFY(d[0].arrivee == (Case{2, 0}));
    }

    void recommencerRestaureLeDepart()
    {
        auto jeu = creerJeu();
        jeu->deplacer({Couleur::Rouge, Direction::Est});
        jeu->recommencer();
        QVERIFY(jeu->etat() == positionDeTest());
        QVERIFY(!jeu->cibleAtteinte());
    }

    void lettresEtDirections()
    {
        QCOMPARE(lettre(Couleur::Jaune), 'J');
        QVERIFY(!couleurDepuisLettre('X').has_value());
        QVERIFY(couleurDepuisLettre('N') == Couleur::Noir);
        QVERIFY(directionDepuisLettre('O') == Direction::Ouest);
        QCOMPARE(lettre(Direction::Est), 'E');
    }
};

int main(int argc, char** argv)
{
    return contrat::executerSurLesDeux<TestPortJeu>(argc, argv);
}
#include "tst_port_jeu.moc"
