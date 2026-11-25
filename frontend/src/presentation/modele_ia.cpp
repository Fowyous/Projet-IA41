#include "presentation/modele_ia.hpp"

#include <QLocale>
#include <QPointer>

#include <algorithm>

namespace {

bool phaseDAnnonce(rr::Phase p) { return p == rr::Phase::Reflexion || p == rr::Phase::Sablier; }

} // namespace

ModeleIA::ModeleIA(rr::PortJeu& jeu, rr::PortSolveur& solveur, QObject* parent)
    : QObject(parent), jeu_(jeu), solveur_(solveur)
{
}

ModeleIA::~ModeleIA() { arreterTout(); }

void ModeleIA::definir(const std::vector<std::optional<rr::NiveauIA>>& niveaux, int nombreJoueurs)
{
    arreterTout();
    ias_.clear();
    for (std::size_t j = 0; j < niveaux.size(); ++j)
        if (niveaux[j])
            ias_.push_back({static_cast<int>(j), *niveaux[j]});
    nombreJoueurs_ = nombreJoueurs;
    cleValide_ = false;
    pause_ = false;
    manche_ = {};
    emit changed();
}

void ModeleIA::arreterTout()
{
    ++generation_;
    for (IA& ia : ias_)
        if (ia.recherche) {
            solveur_.arreter(ia.recherche);
            ia.recherche = 0;
        }
}

void ModeleIA::surEtat(const rr::EtatManche& manche, const rr::EtatPartie& depart, bool enPartie)
{
    // Retour en réflexion dans la même manche (« autre cible », qui peut redonner la même cible) :
    // les annonces sont effacées, il faut chercher de nouveau.
    const bool retourEnReflexion = cleValide_ && manche.numero == manche_.numero &&
                                   manche.phase == rr::Phase::Reflexion && manche_.phase != rr::Phase::Reflexion;
    manche_ = manche;
    if (ias_.empty())
        return;
    const bool nouvelleCle =
        !cleValide_ || numero_ != manche.numero || !(cible_ == depart.cible) || retourEnReflexion;
    if (!enPartie || manche.phase == rr::Phase::FinDePartie) {
        arreterTout();
    } else if (nouvelleCle && manche.phase == rr::Phase::Reflexion) {
        arreterTout();
        cleValide_ = true;
        numero_ = manche.numero;
        cible_ = depart.cible;
        pause_ = false;
        for (std::size_t k = 0; k < ias_.size(); ++k)
            lancer(k, depart);
    } else if (!phaseDAnnonce(manche.phase)) {
        for (IA& ia : ias_) // trop tard pour annoncer : les fins déjà reçues restent affichées
            if (ia.recherche)
                ia.horsTemps = true;
        arreterTout();
    }
    if (manche.enPause != pause_) {
        pause_ = manche.enPause;
        for (const IA& ia : ias_)
            if (ia.recherche)
                pause_ ? solveur_.suspendre(ia.recherche) : solveur_.reprendre(ia.recherche);
    }
    // Une solution arrivée pendant la pause est annoncée à la reprise.
    bool annonce = false;
    if (enPartie && !manche.enPause && phaseDAnnonce(manche.phase))
        for (IA& ia : ias_)
            if (ia.aAnnoncer) {
                ia.aAnnoncer = false;
                jeu_.annoncer(ia.joueur, static_cast<int>(ia.fin->solution->coups.size()), jeu_.maintenantMs());
                annonce = true;
            }
    emit changed();
    if (annonce)
        emit aAnnonce();
    demontrer(manche, enPartie); // en dernier : le coup joué ressynchronise tout
}

void ModeleIA::demontrer(const rr::EtatManche& manche, bool enPartie)
{
    const auto d = manche.demonstrateur;
    const auto ia = d ? std::ranges::find(ias_, *d, &IA::joueur) : ias_.end();
    if (!enPartie || manche.phase != rr::Phase::Demonstration || ia == ias_.end() || !ia->fin ||
        !ia->fin->solution) {
        demoJoueur_ = -1;
        return;
    }
    const std::int64_t maintenant = jeu_.maintenantMs();
    if (demoJoueur_ != *d || demoNumero_ != manche.numero) {
        demoJoueur_ = *d;
        demoNumero_ = manche.numero;
        demoPause_ = false;
        prochainMs_ = maintenant + intervalleDemoMs;
    }
    if (manche.enPause) {
        demoPause_ = true;
        return;
    }
    if (demoPause_) { // à la reprise, on laisse le temps de revoir le plan
        demoPause_ = false;
        prochainMs_ = maintenant + intervalleDemoMs;
        return;
    }
    const auto& coups = ia->fin->solution->coups;
    const auto i = static_cast<std::size_t>(manche.coupsJoues);
    if (maintenant < prochainMs_ || i >= coups.size())
        return;
    prochainMs_ = maintenant + intervalleDemoMs;
    emit coupAJouer(QString(QChar(rr::lettre(coups[i].robot))), QString(QChar(rr::lettre(coups[i].direction))));
}

void ModeleIA::lancer(std::size_t k, const rr::EtatPartie& depart)
{
    IA& ia = ias_[k];
    ia.explorees = 0;
    ia.fin.reset();
    ia.aAnnoncer = false;
    ia.horsTemps = false;
    const QPointer<ModeleIA> garde(this);
    const int generation = generation_;
    auto valable = [this, garde, generation, k] { return garde && generation == generation_ && ias_[k].recherche; };
    ia.recherche = solveur_.chercher(
        depart, std::optional(ia.niveau),
        {[this, valable, k](const rr::Progres& p) {
             if (!valable())
                 return;
             ias_[k].explorees = p.explorees;
             emit changed();
         },
         [this, valable, k](const rr::FinRecherche& f) {
             if (valable())
                 terminer(k, f);
         }});
}

void ModeleIA::terminer(std::size_t k, const rr::FinRecherche& fin)
{
    IA& ia = ias_[k];
    ia.recherche = 0;
    ia.fin = fin;
    if (fin.solution && manche_.enPause)
        ia.aAnnoncer = true; // la réponse était déjà en route : on l'annonce à la reprise
    else if (fin.solution) // un refus (trop tard, phase passée) est ignoré : l'IA n'a simplement pas annoncé
        jeu_.annoncer(ia.joueur, static_cast<int>(fin.solution->coups.size()), jeu_.maintenantMs());
    emit changed();
    emit aAnnonce();
}

QVariantList ModeleIA::etats() const
{
    QVariantList l;
    for (int j = 0; j < nombreJoueurs_; ++j) {
        const auto ia = std::ranges::find(ias_, j, &IA::joueur);
        if (ia == ias_.end()) {
            l.append(QVariantMap{{"estIA", false}});
            continue;
        }
        l.append(QVariantMap{{"estIA", true},
                             {"cherche", ia->recherche != 0},
                             {"explorees", static_cast<qlonglong>(ia->explorees)},
                             {"sansSolution", ia->fin.has_value() && !ia->fin->solution},
                             {"horsTemps", ia->horsTemps}});
    }
    return l;
}

const ModeleIA::IA* ModeleIA::meilleure() const
{
    const IA* choix = nullptr;
    std::size_t rang = SIZE_MAX;
    for (const IA& ia : ias_) {
        if (!ia.fin || !ia.fin->solution)
            continue;
        const auto& a = manche_.annonces;
        const auto it = std::ranges::find(a, ia.joueur, &rr::Annonce::joueur);
        const std::size_t r = it == a.end() ? SIZE_MAX - 1 : static_cast<std::size_t>(it - a.begin());
        if (!choix || r < rang) {
            choix = &ia;
            rang = r;
        }
    }
    return choix;
}

bool ModeleIA::horsTemps() const
{
    return !meilleure() && std::ranges::any_of(ias_, &IA::horsTemps);
}

bool ModeleIA::escalierVisible() const
{
    const IA* ia = meilleure();
    if (!ia)
        return false;
    const auto& a = manche_.annonces;
    return std::ranges::find(a, ia->joueur, &rr::Annonce::joueur) != a.end() || !phaseDAnnonce(manche_.phase);
}

QVariantList ModeleIA::escalier() const
{
    QVariantList l;
    if (!escalierVisible())
        return l;
    for (const rr::Marche& m : meilleure()->fin->marches)
        l.append(QVariantMap{{"profondeur", m.profondeur},
                             {"explorees", static_cast<qlonglong>(m.explorees)},
                             {"terminee", m.terminee}});
    return l;
}

QString ModeleIA::preuve() const
{
    const IA* ia = meilleure();
    if (!ia || manche_.phase != rr::Phase::Resultat)
        return {};
    return textePreuve(*ia->fin);
}

QString ModeleIA::textePreuve(const rr::FinRecherche& fin)
{
    if (!fin.solution || !fin.solution->optimale)
        return {};
    std::int64_t total = 0;
    for (const rr::Marche& m : fin.marches)
        total += m.explorees;
    const QLocale langue; // format des nombres de la langue choisie (décision 40)
    return tr("Aucune solution en moins de %n coup(s) · %1 positions · %2 s · %3", "",
              static_cast<int>(fin.solution->coups.size()))
        .arg(langue.toString(static_cast<qlonglong>(total)))
        .arg(langue.toString(fin.dureeMs / 1000.0, 'f', 1))
        .arg(QString::fromStdString(fin.solveur));
}
