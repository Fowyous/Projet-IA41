// Déroulement d'une partie dans la fausse logique (règles : plan de la tranche 1, contraintes globales).
#include <algorithm>

#include "adaptateurs/fausse_logique/fausse_logique.hpp"
#include "adaptateurs/fausse_logique/glissade.hpp"

namespace rr {

namespace {

constexpr std::int64_t seconde = 1000;

} // namespace

std::optional<std::int64_t> FausseLogique::echeance(Phase phase) const
{
    const bool rapide = reglages_.chrono == Prereglage::Rapide;
    switch (phase) {
    case Phase::Reflexion: return rapide ? std::optional(maintenantMs() + 180 * seconde) : std::nullopt;
    case Phase::Sablier: return maintenantMs() + (rapide ? 30 : 60) * seconde;
    case Phase::Demonstration: return rapide ? std::optional(maintenantMs() + 60 * seconde) : std::nullopt;
    default: return std::nullopt;
    }
}

void FausseLogique::nouvellePartie(const Reglages& reglages)
{
    reglages_ = reglages;
    pile_.assign(pileInitiale_.begin(), pileInitiale_.end());
    etat_ = initial_;
    if (!pile_.empty()) {
        etat_.cible = pile_.front();
        pile_.pop_front();
    }
    depart_ = etat_;
    atteinte_ = false;
    enPartie_ = true;
    manche_ = EtatManche{};
    manche_.numero = 1;
    manche_.ciblesGagnees.assign(reglages.joueurs.size(), 0);
    manche_.echeanceMs = echeance(Phase::Reflexion);
}

RefusAnnonce FausseLogique::annoncer(int joueur, int coups, std::int64_t instantMs)
{
    if (!enPartie_ || manche_.enPause || (manche_.phase != Phase::Reflexion && manche_.phase != Phase::Sablier))
        return RefusAnnonce::PhaseInterdite;
    if (joueur < 0 || joueur >= static_cast<int>(reglages_.joueurs.size()))
        return RefusAnnonce::JoueurInconnu;
    if (coups < 1 || coups > 99)
        return RefusAnnonce::NombreInvalide;

    auto& annonces = manche_.annonces;
    auto precedente = std::ranges::find(annonces, joueur, &Annonce::joueur);
    if (precedente != annonces.end()) {
        if (coups > precedente->coups)
            return RefusAnnonce::PlusHaute;
        if (coups == precedente->coups)
            return RefusAnnonce::Aucun; // même annonce : on garde l'instant d'origine
        annonces.erase(precedente);
    }
    annonces.push_back({joueur, coups, instantMs});
    std::ranges::sort(annonces, [](const Annonce& a, const Annonce& b) {
        return a.coups != b.coups ? a.coups < b.coups : a.instantMs < b.instantMs;
    });

    if (manche_.phase == Phase::Reflexion) {
        manche_.phase = Phase::Sablier;
        manche_.echeanceMs = echeance(Phase::Sablier);
    }
    return RefusAnnonce::Aucun;
}

void FausseLogique::actualiser()
{
    if (!enPartie_ || manche_.enPause || !manche_.echeanceMs || maintenantMs() < *manche_.echeanceMs)
        return;
    switch (manche_.phase) {
    case Phase::Reflexion: terminerSansGagnant(); break;
    case Phase::Sablier: commencerDemonstration(0); break;
    case Phase::Demonstration: echouerDemonstration(); break;
    default: break;
    }
}

void FausseLogique::commencerDemonstration(std::size_t rang)
{
    rangDemonstration_ = rang;
    etat_ = depart_;
    manche_.phase = Phase::Demonstration;
    manche_.demonstrateur = manche_.annonces[rang].joueur;
    manche_.coupsJoues = 0;
    manche_.echeanceMs = echeance(Phase::Demonstration);
}

void FausseLogique::terminerSansGagnant()
{
    etat_ = depart_;
    pile_.push_back(etat_.cible); // la cible retourne dans la pile
    manche_.phase = Phase::Resultat;
    manche_.gagnant.reset();
    manche_.demonstrateur.reset();
    manche_.echeanceMs.reset();
}

void FausseLogique::echouerDemonstration()
{
    if (rangDemonstration_ + 1 < manche_.annonces.size())
        commencerDemonstration(rangDemonstration_ + 1); // les robots reviennent au début de la manche
    else
        terminerSansGagnant();
}

void FausseLogique::abandonnerDemonstration()
{
    if (enPartie_ && !manche_.enPause && manche_.phase == Phase::Demonstration)
        echouerDemonstration();
}

std::optional<Deplacement> FausseLogique::deplacerEnPartie(Coup coup)
{
    if (manche_.enPause || manche_.phase != Phase::Demonstration)
        return std::nullopt;
    auto dep = glisser(etat_, coup);
    if (!dep)
        return std::nullopt;
    ++manche_.coupsJoues;
    const int joueur = *manche_.demonstrateur;
    if (dep->robot == etat_.cible.couleur && dep->arrivee == etat_.cible.position) {
        atteinte_ = true;
        manche_.phase = Phase::Resultat;  // les robots restent où ils sont
        manche_.gagnant = joueur;
        ++manche_.ciblesGagnees[static_cast<std::size_t>(joueur)];
        manche_.echeanceMs.reset();
    } else if (manche_.coupsJoues >= manche_.annonces[rangDemonstration_].coups) {
        echouerDemonstration();
    }
    return dep;
}

void FausseLogique::mancheSuivante()
{
    if (!enPartie_ || manche_.enPause || manche_.phase != Phase::Resultat)
        return;
    const auto& gagnees = manche_.ciblesGagnees;
    const bool objectifAtteint = reglages_.ciblesPourGagner > 0 &&
                                 std::ranges::any_of(gagnees, [&](int n) { return n >= reglages_.ciblesPourGagner; });
    if (objectifAtteint || pile_.empty()) {
        manche_.phase = Phase::FinDePartie;
        manche_.gagnant = static_cast<int>(std::ranges::max_element(gagnees) - gagnees.begin());
        return;
    }
    etat_.cible = pile_.front();
    pile_.pop_front();
    depart_ = etat_;
    atteinte_ = false;
    manche_.phase = Phase::Reflexion;
    ++manche_.numero;
    manche_.annonces.clear();
    manche_.demonstrateur.reset();
    manche_.gagnant.reset();
    manche_.coupsJoues = 0;
    manche_.echeanceMs = echeance(Phase::Reflexion);
}

void FausseLogique::mettreEnPause()
{
    if (!enPartie_ || manche_.enPause || manche_.phase == Phase::FinDePartie)
        return;
    manche_.enPause = true;
    debutPause_ = maintenantMs();
}

void FausseLogique::reprendre(bool memeManche)
{
    if (!manche_.enPause)
        return;
    manche_.enPause = false;
    if (manche_.echeanceMs)
        *manche_.echeanceMs += maintenantMs() - debutPause_; // le chrono était arrêté
    if (memeManche || (manche_.phase != Phase::Reflexion && manche_.phase != Phase::Sablier))
        return;
    // Autre cible : on a pu réfléchir pendant la pause (décision 28).
    pile_.push_back(etat_.cible);
    etat_.cible = pile_.front();
    pile_.pop_front();
    depart_ = etat_;
    manche_.phase = Phase::Reflexion;
    manche_.annonces.clear();
    manche_.echeanceMs = echeance(Phase::Reflexion);
}

} // namespace rr
