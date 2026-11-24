#include "presentation/modele_atelier.hpp"

#include <QPoint>

#include <algorithm>

namespace {

QString nomForme(rr::Forme f)
{
    static const char* const noms[] = {"cercle", "triangle", "carre", "hexagone", "vortex"};
    return QString::fromLatin1(noms[static_cast<int>(f)]);
}

QVariantMap versCarte(rr::Case c) { return {{"colonne", c.colonne}, {"ligne", c.ligne}}; }

QVariantMap versCible(const rr::Cible& c)
{
    QVariantMap m = versCarte(c.position);
    m.insert("forme", nomForme(c.forme));
    m.insert("lettre", QString(QChar(rr::lettre(c.couleur))));
    return m;
}

} // namespace

ModeleAtelier::ModeleAtelier(rr::PortJeu& jeu, rr::PortSolveur& solveur, QObject* parent)
    : QObject(parent), jeu_(jeu), solveur_(solveur)
{
    appliquer(jeu_.tirerPosition());
}

QList<int> ModeleAtelier::murs() const
{
    return QList<int>(position_.plateau.murs.begin(), position_.plateau.murs.end());
}

QVariantMap ModeleAtelier::cible() const { return versCible(position_.cible); }

QVariantList ModeleAtelier::cibles() const
{
    QVariantList l;
    int i = 0;
    for (const rr::Cible& c : jeu_.ciblesDuPlateau(position_.plateau)) {
        QVariantMap m = versCible(c);
        m.insert("index", i++);
        m.insert("choisie", c == position_.cible);
        l.append(m);
    }
    return l;
}

QString ModeleAtelier::reference() const { return QString::fromStdString(jeu_.reference(position_)); }

void ModeleAtelier::appliquer(const rr::EtatPartie& p)
{
    position_ = p;
    robots_.mettreAJour(p.robots);
    emit positionChanged();
}

void ModeleAtelier::ecrireRefus(const QString& raison, const QVariantMap& c)
{
    if (raison == refus_ && c == caseRefus_)
        return;
    refus_ = raison;
    caseRefus_ = c;
    emit refusChanged();
}

bool ModeleAtelier::essayer(const rr::EtatPartie& p)
{
    if (const auto refus = jeu_.validerPosition(p)) {
        ecrireRefus(QString::fromStdString(refus->raison),
                    refus->caseEnCause ? versCarte(*refus->caseEnCause) : QVariantMap{});
        return false;
    }
    ecrireRefus({});
    appliquer(p);
    return true;
}

void ModeleAtelier::deselectionner()
{
    if (selection_.isEmpty() && curseur_.isEmpty())
        return;
    selection_.clear();
    curseur_.clear();
    emit selectionChanged();
}

void ModeleAtelier::tirer()
{
    deselectionner();
    ecrireRefus({});
    appliquer(jeu_.tirerPosition());
}

bool ModeleAtelier::collerReference(const QString& texte)
{
    const auto p = jeu_.lireReference(texte.toStdString());
    if (!p) {
        ecrireRefus(tr("Référence illisible."));
        return false;
    }
    deselectionner();
    return essayer(*p);
}

void ModeleAtelier::choisirRobot(const QString& lettre)
{
    if (lettre == selection_) {
        deselectionner();
        return;
    }
    const auto couleur = lettre.size() == 1 ? rr::couleurDepuisLettre(lettre[0].toLatin1()) : std::nullopt;
    if (!couleur || std::ranges::find(position_.robots, *couleur, &rr::Robot::couleur) == position_.robots.end())
        return;
    selection_ = lettre;
    curseur_.clear();
    emit selectionChanged();
}

bool ModeleAtelier::placerRobot(const QString& lettre, int colonne, int ligne)
{
    const auto couleur = lettre.size() == 1 ? rr::couleurDepuisLettre(lettre[0].toLatin1()) : std::nullopt;
    rr::EtatPartie p = position_;
    const auto robot = couleur ? std::ranges::find(p.robots, *couleur, &rr::Robot::couleur) : p.robots.end();
    if (robot == p.robots.end())
        return false;
    robot->position = {colonne, ligne};
    if (!essayer(p))
        return false;
    deselectionner();
    return true;
}

bool ModeleAtelier::cliquerCase(int colonne, int ligne)
{
    return !selection_.isEmpty() && placerRobot(selection_, colonne, ligne);
}

void ModeleAtelier::choisirCible(int index)
{
    const auto cibles = jeu_.ciblesDuPlateau(position_.plateau);
    if (index < 0 || index >= static_cast<int>(cibles.size()))
        return;
    rr::EtatPartie p = position_;
    p.cible = cibles[index];
    essayer(p);
}

bool ModeleAtelier::toucheAppuyee(int code, const QString& texte)
{
    static const QHash<int, QPoint> fleches{{Qt::Key_Left, {-1, 0}}, {Qt::Key_Right, {1, 0}},
                                            {Qt::Key_Up, {0, -1}},   {Qt::Key_Down, {0, 1}}};
    const QString t = texte.toUpper();
    if (t.size() == 1) {
        const auto couleur = rr::couleurDepuisLettre(t[0].toLatin1());
        const auto robot = couleur ? std::ranges::find(position_.robots, *couleur, &rr::Robot::couleur)
                                   : position_.robots.end();
        if (robot != position_.robots.end()) {
            selection_ = t;
            curseur_ = versCarte(robot->position);
            emit selectionChanged();
            return true;
        }
    }
    if (fleches.contains(code) && !curseur_.isEmpty()) {
        const QPoint d = fleches.value(code);
        curseur_ = versCarte({std::clamp(curseur_.value("colonne").toInt() + d.x(), 0, 15),
                              std::clamp(curseur_.value("ligne").toInt() + d.y(), 0, 15)});
        emit selectionChanged();
        return true;
    }
    if ((code == Qt::Key_Return || code == Qt::Key_Enter) && !curseur_.isEmpty()) {
        placerRobot(selection_, curseur_.value("colonne").toInt(), curseur_.value("ligne").toInt());
        return true;
    }
    if (code == Qt::Key_Escape && !selection_.isEmpty()) {
        deselectionner();
        return true;
    }
    return false;
}
