#include "presentation/modele_atelier.hpp"

#include <QPointer>

#include "presentation/modele_ia.hpp"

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

QVariantList versEscalier(const std::vector<rr::Marche>& marches)
{
    QVariantList l;
    for (const rr::Marche& m : marches)
        l.append(QVariantMap{{"profondeur", m.profondeur},
                             {"explorees", static_cast<qlonglong>(m.explorees)},
                             {"terminee", m.terminee}});
    return l;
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
    arreter(); // toute modification rend le résultat périmé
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

void ModeleAtelier::arreter()
{
    ++generation_;
    if (recherche_)
        solveur_.arreter(recherche_);
    const bool vide = !recherche_ && escalier_.isEmpty() && solution_.isEmpty() && preuve_.isEmpty() &&
                      !sansSolution_ && explorees_ == 0;
    recherche_ = 0;
    explorees_ = 0;
    escalier_.clear();
    solution_.clear();
    preuve_.clear();
    sansSolution_ = false;
    if (!vide)
        emit resolutionChanged();
}

void ModeleAtelier::resoudre()
{
    arreter();
    const int generation = generation_;
    const QPointer<ModeleAtelier> garde(this);
    auto valable = [this, garde, generation] { return garde && generation == generation_; };
    recherche_ = solveur_.chercher(
        position_, std::nullopt, // sans handicap (Atelier)
        {[this, valable](const rr::Progres& p) {
             if (!valable())
                 return;
             explorees_ = p.explorees;
             escalier_ = versEscalier(p.marches);
             emit resolutionChanged();
         },
         [this, valable](const rr::FinRecherche& f) {
             if (!valable())
                 return;
             recherche_ = 0;
             escalier_ = versEscalier(f.marches);
             sansSolution_ = !f.solution;
             if (f.solution) {
                 int numero = 0;
                 for (const rr::Deplacement& d : jeu_.simulerDepuis(position_, f.solution->coups))
                     solution_.append(QVariantMap{{"numero", ++numero},
                                                  {"lettre", QString(QChar(rr::lettre(d.robot)))},
                                                  {"direction", QString(QChar(rr::lettre(d.direction)))},
                                                  {"depart", versCarte(d.depart)},
                                                  {"arrivee", versCarte(d.arrivee)}});
             }
             preuve_ = ModeleIA::textePreuve(f);
             emit resolutionChanged();
         }});
    emit resolutionChanged();
}
