#include "presentation/modele_partie.hpp"

#include <QPointer>

#include <algorithm>

namespace {

QString nomForme(rr::Forme f)
{
    static const char* const noms[] = {"cercle", "triangle", "carre", "hexagone", "vortex"};
    return QString::fromLatin1(noms[static_cast<int>(f)]);
}

QVariantMap versCarte(rr::Case c) { return {{"colonne", c.colonne}, {"ligne", c.ligne}}; }

QString versTexte(char c) { return QString(QChar(c)); }

} // namespace

ModelePartie::ModelePartie(rr::PortJeu& jeu, rr::PortSolveur& solveur, QObject* parent)
    : QObject(parent), jeu_(jeu), solveur_(solveur)
{
    lireDepart();
}

void ModelePartie::lireDepart()
{
    depart_ = jeu_.etat();
    robots_.mettreAJour(depart_.robots);
    murs_ = QList<int>(depart_.plateau.murs.begin(), depart_.plateau.murs.end());
    const rr::Cible& c = depart_.cible;
    cible_ = {{"colonne", c.position.colonne}, {"ligne", c.position.ligne},
              {"forme", nomForme(c.forme)}, {"lettre", versTexte(rr::lettre(c.couleur))}};
}

void ModelePartie::setRobotSelectionne(const QString& lettre)
{
    if (lettre.size() != 1 || lettre == selection_)
        return;
    const auto couleur = rr::couleurDepuisLettre(lettre[0].toLatin1());
    const auto& robots = depart_.robots;
    if (!couleur || std::ranges::find(robots, *couleur, &rr::Robot::couleur) == robots.end())
        return;
    selection_ = lettre;
    emit robotSelectionneChanged();
}

void ModelePartie::deplacer(const QString& direction)
{
    if (selection_.isEmpty() || direction.size() != 1)
        return;
    const auto d = rr::directionDepuisLettre(direction[0].toLatin1());
    if (!d)
        return;
    if (!jeu_.deplacer({*rr::couleurDepuisLettre(selection_[0].toLatin1()), *d}))
        return;
    ++nombreCoups_;
    robots_.mettreAJour(jeu_.etat().robots);
    emit etatChanged();
}

void ModelePartie::demanderSolution()
{
    // Le vrai solveur répond plus tard : on ignore une réponse périmée ou arrivée après notre destruction.
    solveur_.resoudre(depart_, [this, ticket = ++demande_, garde = QPointer<ModelePartie>(this)](std::optional<rr::Solution> s) {
        if (!garde || ticket != demande_)
            return;
        solution_.clear();
        if (s) {
            int numero = 0;
            for (const rr::Deplacement& d : jeu_.simuler(s->coups))
                solution_.append(QVariantMap{{"numero", ++numero},
                                             {"lettre", versTexte(rr::lettre(d.robot))},
                                             {"direction", versTexte(rr::lettre(d.direction))},
                                             {"depart", versCarte(d.depart)},
                                             {"arrivee", versCarte(d.arrivee)}});
        }
        emit solutionChanged();
    });
}

void ModelePartie::recommencer()
{
    ++demande_; // une solution demandée avant de recommencer n'est plus valable
    jeu_.recommencer();
    nombreCoups_ = 0;
    lireDepart();
    emit etatChanged();
    if (!solution_.isEmpty()) {
        solution_.clear();
        emit solutionChanged();
    }
}
