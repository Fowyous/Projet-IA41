#include "presentation/modele_partie.hpp"

#include <QPointer>

#include "presentation/conversions.hpp"

#include <algorithm>

namespace {

QString nomForme(rr::Forme f)
{
    static const char* const noms[] = {"cercle", "triangle", "carre", "hexagone", "vortex"};
    return QString::fromLatin1(noms[static_cast<int>(f)]);
}

QVariantMap versCarte(rr::Case c) { return {{"colonne", c.colonne}, {"ligne", c.ligne}}; }

QString versTexte(char c) { return QString(QChar(c)); }

QString repere(rr::Case c) { return QChar('A' + c.colonne) + QString::number(c.ligne + 1); }

// Chiffre tapé : touches 0 à 9, ou rangée du haut d'un clavier AZERTY sans majuscule.
int chiffreDepuis(int code, const QString& texte)
{
    if (code >= Qt::Key_0 && code <= Qt::Key_9)
        return code - Qt::Key_0;
    static const QString azerty = QString::fromUtf8("à&é\"'(-è_ç"); // 0 à 9
    const int i = texte.size() == 1 ? azerty.indexOf(texte[0]) : -1;
    return i;
}

bool estEntree(int code) { return code == Qt::Key_Return || code == Qt::Key_Enter; }

} // namespace

ModelePartie::ModelePartie(rr::PortJeu& jeu, rr::PortSolveur& solveur, bool horlogeAutomatique, QObject* parent)
    : QObject(parent), jeu_(jeu), solveur_(solveur), horlogeAutomatique_(horlogeAutomatique)
{
    minuterie_.setInterval(100);
    connect(&minuterie_, &QTimer::timeout, this, &ModelePartie::actualiser);
    connect(&ia_, &ModeleIA::aAnnonce, this, &ModelePartie::synchroniser);
    connect(&ia_, &ModeleIA::coupAJouer, this, &ModelePartie::jouerCoupIA);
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

QString ModelePartie::phase() const
{
    if (!enPartie_)
        return {};
    static const char* const noms[] = {"reflexion", "sablier", "demonstration", "resultat", "fin"};
    return QString::fromLatin1(noms[static_cast<int>(manche_.phase)]);
}

int ModelePartie::annonceDemonstrateur() const
{
    const auto& a = manche_.annonces;
    const auto it = std::ranges::find(a, demonstrateur(), &rr::Annonce::joueur);
    return it == a.end() ? 0 : it->coups;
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
    if (!d || (demoParLIA() && !coupDeLIA_))           // pendant la démonstration de l'IA, elle seule joue
        return;
    const auto dep = jeu_.deplacer({*rr::couleurDepuisLettre(selection_[0].toLatin1()), *d});
    if (!dep)
        return;
    robots_.orienter(dep->robot, dep->direction); // l'œil capteur regarde le sens du dernier coup
    if (!enPartie_) {
        ++nombreCoups_;
        robots_.mettreAJour(jeu_.etat().robots);
        emit etatChanged();
        return;
    }
    nomenclature_.append(QVariantMap{{"numero", static_cast<int>(nomenclature_.size()) + 1},
                                     {"lettre", versTexte(rr::lettre(dep->robot))},
                                     {"direction", versTexte(rr::lettre(dep->direction))},
                                     {"arrivee", repere(dep->arrivee)}});
    synchroniser();
}

void ModelePartie::demanderSolution()
{
    // Le vrai solveur répond plus tard : on ignore une réponse périmée ou arrivée après notre destruction.
    solveur_.resoudre(depart_, [this, ticket = ++demande_, garde = QPointer<ModelePartie>(this)](std::optional<rr::Solution> s) {
        if (!garde || ticket != demande_)
            return;
        solution_.clear();
        solutionOptimale_ = s && s->optimale;
        if (s) {
            int numero = 0;
            for (const rr::Deplacement& d : jeu_.simuler(s->coups))
                solution_.append(QVariantMap{{"numero", ++numero},
                                             {"lettre", versTexte(rr::lettre(d.robot))},
                                             {"direction", versTexte(rr::lettre(d.direction))},
                                             {"depart", versCarte(d.depart)},
                                             {"arrivee", versCarte(d.arrivee)},
                                             {"coudes", coudesVersQml(d.coudes)}});
        }
        emit solutionChanged();
        emit etatChanged(); // le verdict en dépend, et la réponse peut arriver après le début du résultat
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

void ModelePartie::nouvellePartie(const QStringList& prenoms, const QStringList& touches, const QString& chrono,
                                  int ciblesPourGagner, const QStringList& niveaux, const QString& edition)
{
    rr::Reglages r;
    r.edition = edition == QLatin1String("2013") ? rr::Edition::E2013 : rr::Edition::E1999;
    for (const QString& p : prenoms)
        r.joueurs.push_back(p.toStdString());
    r.chrono = chrono == QLatin1String("rapide") ? rr::Prereglage::Rapide : rr::Prereglage::Classique;
    r.ciblesPourGagner = ciblesPourGagner;
    if (!niveaux.isEmpty())
        for (qsizetype i = 0; i < prenoms.size(); ++i) {
            const QString n = niveaux.value(i);
            r.niveauxIA.push_back(n == QLatin1String("facile")      ? std::optional(rr::NiveauIA::Facile)
                                  : n == QLatin1String("moyen")     ? std::optional(rr::NiveauIA::Moyen)
                                  : n == QLatin1String("difficile") ? std::optional(rr::NiveauIA::Difficile)
                                                                    : std::nullopt);
        }
    jeu_.nouvellePartie(r);

    enPartie_ = true;
    const qsizetype n = prenoms.size();
    saisies_ = QStringList(n);
    saisieOuverte_ = QList<bool>(n, false);
    instants_ = QList<qint64>(n, 0);
    ordreSaisies_.clear();
    nomenclature_.clear();
    selection_.clear();
    emit robotSelectionneChanged();
    ecrireMessage({});
    joueurs_.definir(prenoms, touches, niveaux);
    robots_.reinitialiserSens(); // une nouvelle partie repart avec l'œil vers le haut
    ia_.definir(r.niveauxIA, static_cast<int>(prenoms.size()));
    manche_ = {};
    lireDepart();
    synchroniser();
    emit etatChanged();
    if (horlogeAutomatique_)
        minuterie_.start();
}

void ModelePartie::actualiser()
{
    if (!enPartie_)
        return;
    jeu_.actualiser();
    synchroniser();
}

QVariantList ModelePartie::cibles() const
{
    QVariantList l;
    for (const rr::Cible& c : jeu_.ciblesDuPlateau(depart_.plateau)) {
        QVariantMap m = versCarte(c.position);
        m.insert("forme", nomForme(c.forme));
        m.insert("lettre", versTexte(rr::lettre(c.couleur)));
        m.insert("choisie", c == depart_.cible);
        l.append(m);
    }
    return l;
}

QVariantList ModelePartie::diagonales() const { return diagonalesVersQml(depart_.plateau); }

bool ModelePartie::demoParLIA() const
{
    return enPartie_ && manche_.phase == rr::Phase::Demonstration && manche_.demonstrateur &&
           ia_.estIA(*manche_.demonstrateur);
}

void ModelePartie::jouerCoupIA(const QString& robot, const QString& direction)
{
    coupDeLIA_ = true;
    setRobotSelectionne(robot);
    deplacer(direction);
    coupDeLIA_ = false;
}

QString ModelePartie::verdict() const
{
    if (!enPartie_ || manche_.phase != rr::Phase::Resultat || !manche_.gagnant || !solutionOptimale_ ||
        solution_.isEmpty())
        return {};
    if (nomenclature_.size() <= solution_.size())
        return tr("Optimal ✓");
    return tr("Optimum : %n coup(s)", "", static_cast<int>(solution_.size()));
}

void ModelePartie::quitterPartie()
{
    enPartie_ = false;
    minuterie_.stop();
    ia_.arreterTout();
    emit etatChanged();
}

QVariantList ModelePartie::classement() const
{
    const std::vector<int>& cibles = manche_.ciblesGagnees;
    std::vector<int> ordre(cibles.size());
    for (std::size_t i = 0; i < ordre.size(); ++i)
        ordre[i] = static_cast<int>(i);
    std::ranges::stable_sort(ordre, [&](int a, int b) { return cibles[a] > cibles[b]; });
    QVariantList l;
    for (int j : ordre) {
        const int devant = static_cast<int>(std::ranges::count_if(cibles, [&](int n) { return n > cibles[j]; }));
        l.append(QVariantMap{{"rang", devant + 1}, {"prenom", joueurs_.prenom(j)}, {"cibles", cibles[j]}});
    }
    return l;
}

void ModelePartie::synchroniser()
{
    const rr::EtatManche avant = manche_;
    manche_ = jeu_.manche();
    const rr::EtatPartie etat = jeu_.etat();

    // Nouvelle manche, ou nouvelle cible après une pause (« autre cible ») : nouveau départ.
    if (manche_.numero != avant.numero || !(etat.cible == depart_.cible)) {
        lireDepart();
        demanderSolution();                              // pour le verdict et le tracé de l'IA au résultat
    }
    if (manche_.numero != avant.numero || manche_.phase != avant.phase)
        ecrireMessage({});                               // un refus ne vaut que dans la phase où il a eu lieu
    // Nouveau démonstrateur ou nouvelle manche : la nomenclature repart de zéro.
    if (manche_.numero != avant.numero || (manche_.phase == rr::Phase::Demonstration &&
                                           (avant.phase != rr::Phase::Demonstration ||
                                            manche_.demonstrateur != avant.demonstrateur)))
        nomenclature_.clear();
    // Hors réflexion et sablier, les saisies en cours n'ont plus de sens.
    if (!saisieAutorisee() && !ordreSaisies_.isEmpty()) {
        saisies_.fill(QString());
        saisieOuverte_.fill(false);
        ordreSaisies_.clear();
        emit saisiesChanged();
    }

    robots_.mettreAJour(etat.robots);
    joueurs_.mettreAJour(manche_, saisies_);
    ia_.surEtat(manche_, depart_, enPartie_);

    int temps = -1;
    if (manche_.echeanceMs)
        temps = static_cast<int>(std::max<std::int64_t>(0, *manche_.echeanceMs - jeu_.maintenantMs()));
    if (manche_.enPause)
        temps = tempsRestant_;                           // le chrono est arrêté
    if (temps != tempsRestant_) {
        tempsRestant_ = temps;
        emit tempsChanged();
    }
    if (!(manche_ == avant))
        emit etatChanged();
    if (manche_.phase == rr::Phase::FinDePartie)
        minuterie_.stop();
}

void ModelePartie::ecrireMessage(const QString& m)
{
    if (m == message_)
        return;
    message_ = m;
    emit messageChanged();
}

bool ModelePartie::saisieAutorisee() const
{
    return enPartie_ && !manche_.enPause &&
           (manche_.phase == rr::Phase::Reflexion || manche_.phase == rr::Phase::Sablier);
}

int ModelePartie::saisieOuverte() const { return ordreSaisies_.isEmpty() ? -1 : ordreSaisies_.last(); }

void ModelePartie::signalerSaisies()
{
    joueurs_.mettreAJour(manche_, saisies_);
    emit saisiesChanged();
}

void ModelePartie::ouvrirSaisie(int joueur)
{
    if (!saisieAutorisee() || joueur < 0 || joueur >= saisies_.size() || joueurs_.estIA(joueur))
        return;                                          // une IA annonce par sa recherche, pas au clavier
    if (saisieOuverte_[joueur])
        return;                                          // déjà ouverte : on garde l'heure du premier appui et les chiffres
    instants_[joueur] = jeu_.maintenantMs();             // l'heure de l'appui départage les égalités
    saisies_[joueur].clear();
    saisieOuverte_[joueur] = true;
    ordreSaisies_.append(joueur);
    signalerSaisies();
}

void ModelePartie::saisirChiffre(int joueur, int chiffre)
{
    if (!saisieAutorisee() || joueur < 0 || joueur >= saisies_.size() || !saisieOuverte_[joueur])
        return;
    if (chiffre < 0 || chiffre > 9 || saisies_[joueur].size() >= 2)
        return;
    saisies_[joueur].append(QString::number(chiffre));
    joueurs_.mettreAJour(manche_, saisies_);
}

void ModelePartie::effacerChiffre(int joueur)
{
    if (joueur < 0 || joueur >= saisies_.size() || !saisieOuverte_[joueur])
        return;
    saisies_[joueur].chop(1);
    joueurs_.mettreAJour(manche_, saisies_);
}

void ModelePartie::validerSaisie(int joueur)
{
    if (!saisieAutorisee() || joueur < 0 || joueur >= saisies_.size() || !saisieOuverte_[joueur])
        return;
    const int coups = saisies_[joueur].toInt();
    saisies_[joueur].clear();
    saisieOuverte_[joueur] = false;
    ordreSaisies_.removeAll(joueur);
    emit saisiesChanged();
    switch (jeu_.annoncer(joueur, coups, instants_[joueur])) {
    case rr::RefusAnnonce::Aucun: ecrireMessage({}); break;
    case rr::RefusAnnonce::PlusHaute: ecrireMessage(tr("On ne peut que baisser son annonce.")); break;
    case rr::RefusAnnonce::NombreInvalide: ecrireMessage(tr("Annonce de 1 à 99 coups.")); break;
    case rr::RefusAnnonce::PhaseInterdite:
    case rr::RefusAnnonce::JoueurInconnu: ecrireMessage(tr("Ce n'est pas le moment d'annoncer.")); break;
    }
    synchroniser();
}

void ModelePartie::abandonner()
{
    if (demoParLIA())                                    // seule l'IA joue sa démonstration
        return;
    jeu_.abandonnerDemonstration();
    synchroniser();
}

void ModelePartie::mancheSuivante()
{
    jeu_.mancheSuivante();
    synchroniser();
}

void ModelePartie::mettreEnPause()
{
    jeu_.mettreEnPause();
    synchroniser();
}

void ModelePartie::reprendre(bool memeManche)
{
    jeu_.reprendre(memeManche);
    synchroniser();
}

bool ModelePartie::toucheAppuyee(int code, const QString& texte)
{
    if (code == Qt::Key_Escape && enPartie_) {
        manche_.enPause ? reprendre(true) : mettreEnPause();
        return true;
    }
    if (enPartie_ && manche_.enPause)
        return false;

    if (saisieAutorisee()) {
        const QString t = texte.toUpper();
        for (int j = 0; j < saisies_.size(); ++j)
            if (!t.isEmpty() && t == joueurs_.touche(j)) {
                ouvrirSaisie(j);
                return true;
            }
        const int ouverte = saisieOuverte();
        if (ouverte < 0)
            return false;
        if (const int c = chiffreDepuis(code, texte); c >= 0) {
            saisirChiffre(ouverte, c);
            return true;
        }
        if (code == Qt::Key_Backspace) {
            effacerChiffre(ouverte);
            return true;
        }
        if (estEntree(code)) {
            validerSaisie(ouverte);
            return true;
        }
        return false;
    }

    if (enPartie_ && manche_.phase == rr::Phase::Resultat && estEntree(code)) {
        mancheSuivante();
        return true;
    }

    // Démonstration, ou hors partie : choix du robot et déplacements (sauf si l'IA démontre).
    if (!enPartie_ || (manche_.phase == rr::Phase::Demonstration && !demoParLIA())) {
        static const QHash<int, QString> robots{{Qt::Key_R, "R"}, {Qt::Key_V, "V"}, {Qt::Key_B, "B"},
                                                {Qt::Key_J, "J"}, {Qt::Key_N, "N"}};
        static const QHash<int, QString> directions{{Qt::Key_Up, "N"}, {Qt::Key_Right, "E"},
                                                    {Qt::Key_Down, "S"}, {Qt::Key_Left, "O"}};
        if (robots.contains(code)) {
            setRobotSelectionne(robots.value(code));
            return true;
        }
        if (directions.contains(code)) {
            deplacer(directions.value(code));
            return true;
        }
    }
    return false;
}
