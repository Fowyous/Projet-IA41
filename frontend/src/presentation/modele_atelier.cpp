#include "presentation/modele_atelier.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPointer>
#include <QSaveFile>
#include <QStandardPaths>

#include "presentation/conversions.hpp"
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

QString cheminBibliotheque()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/planches.json");
}

// Format du fichier (décision 37) : la position complète, indépendante du format de référence de la logique.
QJsonObject versJson(const rr::EtatPartie& p)
{
    QJsonArray murs;
    for (std::uint8_t m : p.plateau.murs)
        murs.append(m);
    QJsonArray robots;
    for (const rr::Robot& r : p.robots)
        robots.append(QJsonObject{{"lettre", QString(QChar(rr::lettre(r.couleur)))},
                                  {"colonne", r.position.colonne},
                                  {"ligne", r.position.ligne}});
    QJsonArray diagonales;
    for (const rr::Diagonale& d : p.plateau.diagonales)
        diagonales.append(QJsonObject{{"lettre", QString(QChar(rr::lettre(d.couleur)))},
                                      {"colonne", d.position.colonne},
                                      {"ligne", d.position.ligne},
                                      {"montante", d.montante}});
    return {{"murs", murs},
            {"diagonales", diagonales}, // édition 2013 ; absent ou vide : 1999
            {"robots", robots},
            {"cible", QJsonObject{{"lettre", QString(QChar(rr::lettre(p.cible.couleur)))},
                                  {"forme", nomForme(p.cible.forme)},
                                  {"colonne", p.cible.position.colonne},
                                  {"ligne", p.cible.position.ligne}}}};
}

std::optional<rr::EtatPartie> depuisJson(const QJsonObject& o)
{
    static const QStringList formes{"cercle", "triangle", "carre", "hexagone", "vortex"};
    rr::EtatPartie p;
    const QJsonArray murs = o.value("murs").toArray();
    if (murs.size() != 256)
        return std::nullopt;
    for (int i = 0; i < 256; ++i)
        p.plateau.murs[i] = static_cast<std::uint8_t>(murs[i].toInt());
    for (const QJsonValue& v : o.value("diagonales").toArray()) {
        const QString l = v.toObject().value("lettre").toString();
        const auto c = l.size() == 1 ? rr::couleurDepuisLettre(l[0].toLatin1()) : std::nullopt;
        if (!c)
            return std::nullopt;
        p.plateau.diagonales.push_back({{v.toObject().value("colonne").toInt(-1), v.toObject().value("ligne").toInt(-1)},
                                        *c,
                                        v.toObject().value("montante").toBool()});
    }
    for (const QJsonValue& v : o.value("robots").toArray()) {
        const QString l = v.toObject().value("lettre").toString();
        const auto c = l.size() == 1 ? rr::couleurDepuisLettre(l[0].toLatin1()) : std::nullopt;
        if (!c)
            return std::nullopt;
        p.robots.push_back({*c, {v.toObject().value("colonne").toInt(-1), v.toObject().value("ligne").toInt(-1)}});
    }
    const QJsonObject cible = o.value("cible").toObject();
    const QString l = cible.value("lettre").toString();
    const auto c = l.size() == 1 ? rr::couleurDepuisLettre(l[0].toLatin1()) : std::nullopt;
    const qsizetype f = formes.indexOf(cible.value("forme").toString());
    if (!c || f < 0 || p.robots.empty())
        return std::nullopt;
    p.cible = {*c, static_cast<rr::Forme>(f), {cible.value("colonne").toInt(-1), cible.value("ligne").toInt(-1)}};
    return p;
}

} // namespace

ModeleAtelier::ModeleAtelier(rr::PortJeu& jeu, rr::PortSolveur& solveur, QObject* parent)
    : QObject(parent), jeu_(jeu), solveur_(solveur)
{
    appliquer(jeu_.tirerPosition(rr::Edition::E1999));
    lireBibliotheque();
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

QString ModeleAtelier::edition() const
{
    return position_.plateau.diagonales.empty() ? QStringLiteral("1999") : QStringLiteral("2013");
}

QVariantList ModeleAtelier::diagonales() const { return diagonalesVersQml(position_.plateau); }

QString ModeleAtelier::reference() const { return QString::fromStdString(jeu_.reference(position_)); }

void ModeleAtelier::appliquer(const rr::EtatPartie& p)
{
    arreter(); // toute modification rend le résultat périmé
    position_ = p;
    robots_.mettreAJour(p.robots);
    emit positionChanged();
}

void ModeleAtelier::effacerRefus()
{
    ecrireNotreRefus(nullptr);
}

void ModeleAtelier::ecrireNotreRefus(const char* source, const QVariantMap& c)
{
    if (source == refusSource_ && c == caseRefus_)
        return;
    refusSource_ = source;
    caseRefus_ = c;
    emit refusChanged();
}

namespace {

// La raison d'un refus de la logique, en texte traduit par ModeleAtelier::refus() (décision 40).
const char* texteRefus(rr::RaisonRefus raison)
{
    switch (raison) {
    case rr::RaisonRefus::HorsPlateau: return QT_TRANSLATE_NOOP("ModeleAtelier", "Hors du plateau.");
    case rr::RaisonRefus::BlocCentral: return QT_TRANSLATE_NOOP("ModeleAtelier", "Case du bloc central.");
    case rr::RaisonRefus::CaseOccupee: return QT_TRANSLATE_NOOP("ModeleAtelier", "Case déjà occupée.");
    case rr::RaisonRefus::SurBarriere: return QT_TRANSLATE_NOOP("ModeleAtelier", "Case à barrière diagonale.");
    case rr::RaisonRefus::NombreDeRobots: return QT_TRANSLATE_NOOP("ModeleAtelier", "Nombre de robots incorrect.");
    case rr::RaisonRefus::CibleInconnue: return QT_TRANSLATE_NOOP("ModeleAtelier", "Cible inconnue sur ce plateau.");
    }
    return QT_TRANSLATE_NOOP("ModeleAtelier", "Position refusée.");
}

} // namespace

bool ModeleAtelier::essayer(const rr::EtatPartie& p)
{
    if (p == position_) { // rien ne change : le résultat de l'IA reste valable
        effacerRefus();
        return true;
    }
    if (const auto refus = jeu_.validerPosition(p)) {
        ecrireNotreRefus(texteRefus(refus->raison), refus->caseEnCause ? versCarte(*refus->caseEnCause) : QVariantMap{});
        return false;
    }
    effacerRefus();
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

void ModeleAtelier::tirer(const QString& edition)
{
    const QString e = edition.isEmpty() ? this->edition() : edition;
    deselectionner();
    effacerRefus();
    appliquer(jeu_.tirerPosition(e == QLatin1String("2013") ? rr::Edition::E2013 : rr::Edition::E1999));
}

bool ModeleAtelier::collerReference(const QString& texte)
{
    const auto p = jeu_.lireReference(texte.toStdString());
    if (!p) {
        ecrireNotreRefus(QT_TR_NOOP("Référence illisible."));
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
    if (code == Qt::Key_C) {
        const auto cibles = jeu_.ciblesDuPlateau(position_.plateau);
        if (cibles.empty())
            return false;
        const auto actuelle = std::ranges::find(cibles, position_.cible);
        const auto i = actuelle == cibles.end() ? 0 : (actuelle - cibles.begin() + 1) % cibles.size();
        choisirCible(static_cast<int>(i));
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
    const bool vide = !recherche_ && escalier_.isEmpty() && solution_.isEmpty() && !fin_ &&
                      !sansSolution_ && explorees_ == 0;
    recherche_ = 0;
    explorees_ = 0;
    escalier_.clear();
    solution_.clear();
    fin_.reset();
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
                                                  {"arrivee", versCarte(d.arrivee)},
                                                  {"coudes", coudesVersQml(d.coudes)}});
             }
             fin_ = f;
             emit resolutionChanged();
         }});
    emit resolutionChanged();
}

QString ModeleAtelier::preuve() const
{
    return fin_ ? ModeleIA::textePreuve(*fin_) : QString();
}

QStringList ModeleAtelier::planches() const
{
    QStringList l;
    for (const auto& [nom, position] : planches_)
        l.append(nom);
    return l;
}

void ModeleAtelier::lireBibliotheque()
{
    planches_.clear();
    refusees_ = {};
    fichierAbime_ = false;
    QFile f(cheminBibliotheque());
    if (!f.open(QIODevice::ReadOnly))
        return; // pas encore de bibliothèque
    // Un fichier abîmé donne une bibliothèque vide ; il est copié à côté avant d'être réécrit.
    QJsonParseError erreur;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &erreur);
    fichierAbime_ = erreur.error != QJsonParseError::NoError || !doc.isArray();
    for (const QJsonValue& v : doc.array()) {
        const QString nom = v.toObject().value("nom").toString().trimmed();
        const auto p = depuisJson(v.toObject().value("position").toObject());
        if (!nom.isEmpty() && p && !jeu_.validerPosition(*p))
            planches_.append({nom, *p});
        else
            refusees_.append(v); // refusée par la logique (par ex. après la jonction) : cachée, jamais effacée
    }
    std::ranges::stable_sort(planches_, [](const auto& a, const auto& b) {
        return a.first.compare(b.first, Qt::CaseInsensitive) < 0;
    });
}

bool ModeleAtelier::ecrireBibliotheque()
{
    QJsonArray tableau;
    for (const auto& [nom, position] : planches_)
        tableau.append(QJsonObject{{"nom", nom}, {"position", versJson(position)}});
    for (const QJsonValue& v : refusees_)
        tableau.append(v);
    const QString chemin = cheminBibliotheque();
    QDir().mkpath(QFileInfo(chemin).path());
    if (fichierAbime_) {
        QFile::remove(chemin + ".abime");
        QFile::copy(chemin, chemin + ".abime");
        fichierAbime_ = false;
    }
    QSaveFile f(chemin); // écrit à côté puis remplace : jamais de fichier à moitié écrit
    const bool ecrit = f.open(QIODevice::WriteOnly) && f.write(QJsonDocument(tableau).toJson()) >= 0 && f.commit();
    if (!ecrit)
        ecrireNotreRefus(QT_TR_NOOP("Impossible d'enregistrer la bibliothèque."));
    return ecrit;
}

bool ModeleAtelier::enregistrer(const QString& nom)
{
    const QString n = nom.trimmed();
    if (n.isEmpty()) {
        ecrireNotreRefus(QT_TR_NOOP("Donnez un nom à la planche."));
        return false;
    }
    effacerRefus();
    const auto existante = std::ranges::find(planches_, n, &QPair<QString, rr::EtatPartie>::first);
    if (existante != planches_.end())
        existante->second = position_;
    else
        planches_.append({n, position_});
    std::ranges::stable_sort(planches_, [](const auto& a, const auto& b) {
        return a.first.compare(b.first, Qt::CaseInsensitive) < 0;
    });
    emit planchesChanged();
    return ecrireBibliotheque();
}

bool ModeleAtelier::ouvrir(const QString& nom)
{
    const auto planche = std::ranges::find(planches_, nom, &QPair<QString, rr::EtatPartie>::first);
    if (planche == planches_.end())
        return false;
    deselectionner();
    return essayer(planche->second);
}

void ModeleAtelier::supprimer(const QString& nom)
{
    if (planches_.removeIf([&](const auto& p) { return p.first == nom; }) == 0)
        return;
    emit planchesChanged();
    ecrireBibliotheque();
}
