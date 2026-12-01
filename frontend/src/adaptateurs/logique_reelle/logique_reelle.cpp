#include "adaptateurs/logique_reelle/logique_reelle.hpp"

#include <algorithm>
#include <cctype>

#include <rr/donnees/assembleur.hpp>
#include <rr/donnees/notation.hpp>
#include <rr/donnees/validation.hpp>
#include <rr/regles/deplacement.hpp>
#include <rr/regles/verification.hpp>

namespace rr {

namespace {

// Mêmes ordres des deux côtés (ils servent d'index) : la conversion est un simple changement de type.
static_assert(static_cast<int>(Couleur::Noir) == static_cast<int>(regles::Couleur::NOIR));
static_assert(static_cast<int>(Forme::Vortex) == static_cast<int>(regles::Forme::VORTEX));
static_assert(static_cast<int>(Direction::Ouest) == static_cast<int>(regles::Directions::OUEST));

regles::Couleur versLogique(Couleur c) { return static_cast<regles::Couleur>(c); }
Couleur versFrontend(regles::Couleur c) { return static_cast<Couleur>(c); }
regles::Directions versLogique(Direction d) { return static_cast<regles::Directions>(d); }
Direction versFrontend(regles::Directions d) { return static_cast<Direction>(d); }
regles::Coup versLogique(Coup c) { return regles::Coup{versLogique(c.robot), versLogique(c.direction)}; }
regles::Edition versLogique(Edition e) { return e == Edition::E2013 ? regles::Edition::E2013 : regles::Edition::E1999; }

bool estValide(Case c) { return regles::Case::estValide(c.colonne, c.ligne); }
regles::Case versLogique(Case c) { return regles::Case{c.colonne, c.ligne}; }
Case versFrontend(regles::Case c) { return Case{c.x(), c.y()}; }

regles::Cible versLogique(const Cible& c)
{
    return c.forme == Forme::Vortex ? regles::Cible::vortex(versLogique(c.position))
                                    : regles::Cible::coloree(versLogique(c.couleur), static_cast<regles::Forme>(c.forme),
                                                             versLogique(c.position));
}

Cible versFrontend(const regles::Cible& c)
{
    // Le frontend donne la couleur Noir au vortex (convention de la doublure).
    return Cible{c.couleur() ? versFrontend(*c.couleur()) : Couleur::Noir, static_cast<Forme>(c.forme()),
                 versFrontend(c.position())};
}

// Les murs sont codés pareil des deux côtés : NORD=1, EST=2, SUD=4, OUEST=8.
regles::Plateau versLogique(const Plateau& p, const std::vector<Cible>& cibles)
{
    regles::ConstructeurPlateau c;
    for (int i = 0; i < regles::Case::TAILLE * regles::Case::TAILLE; ++i)
        for (const regles::Directions d : {regles::Directions::NORD, regles::Directions::EST, regles::Directions::SUD,
                                           regles::Directions::OUEST})
            if (p.murs[static_cast<std::size_t>(i)] & (1u << static_cast<unsigned>(d)))
                c.ajouterMur(regles::Case::depuisIndex(i), d);
    for (const Diagonale& d : p.diagonales)
        if (estValide(d.position))
            c.ajouterDiagonale(versLogique(d.position),
                               regles::Diagonale{d.montante ? regles::Pente::MONTANTE : regles::Pente::DESCENDANTE,
                                                 versLogique(d.couleur)});
    for (const Cible& cible : cibles)
        if (estValide(cible.position))
            c.ajouterCible(versLogique(cible));
    return c.construire();
}

Plateau versFrontend(const regles::Plateau& p)
{
    Plateau r;
    for (int i = 0; i < regles::Case::TAILLE * regles::Case::TAILLE; ++i) {
        const regles::Case c = regles::Case::depuisIndex(i);
        r.murs[static_cast<std::size_t>(i)] = p.murs(c);
        if (const auto d = p.diagonale(c))
            r.diagonales.push_back(Diagonale{versFrontend(c), versFrontend(d->couleur), d->pente == regles::Pente::MONTANTE});
    }
    for (const regles::Cible& c : p.cibles())
        r.cibles.push_back(versFrontend(c));
    return r;
}

// Même plateau, à l'ordre près des diagonales et des cibles (un plateau du frontend peut venir d'un fichier).
bool memePlateau(Plateau a, Plateau b)
{
    const auto ordre = [](const auto& x, const auto& y) {
        return std::tie(x.position.ligne, x.position.colonne) < std::tie(y.position.ligne, y.position.colonne);
    };
    std::ranges::sort(a.diagonales, ordre);
    std::ranges::sort(b.diagonales, ordre);
    std::ranges::sort(a.cibles, ordre);
    std::ranges::sort(b.cibles, ordre);
    return a == b;
}

// Les pions du frontend (dans n'importe quel ordre) en Etat de la logique : 4 ou 5 pions, une couleur chacun, de
// ROUGE à JAUNE (et NOIR), sur le plateau. Rien sinon.
std::optional<regles::Etat> versLogique(const std::vector<Robot>& robots)
{
    if (robots.size() != 4 && robots.size() != 5)
        return std::nullopt;
    std::vector<std::optional<regles::Case>> cases(robots.size());
    for (const Robot& r : robots) {
        const auto i = static_cast<std::size_t>(r.couleur);
        if (i >= cases.size() || cases[i] || !estValide(r.position))
            return std::nullopt;
        cases[i] = versLogique(r.position);
    }
    std::vector<regles::Case> positions;
    for (const auto& c : cases)
        positions.push_back(*c);
    return regles::Etat{positions};
}

std::vector<Robot> versFrontend(const regles::Etat& e)
{
    std::vector<Robot> r;
    for (const regles::Pion& p : e.pions())
        r.push_back(Robot{versFrontend(p.couleur), versFrontend(p.position)});
    return r;
}

regles::Edition editionDe(const std::vector<Robot>& robots)
{
    return robots.size() == 5 ? regles::Edition::E2013 : regles::Edition::E1999;
}

Deplacement deplacementDe(regles::Coup coup, const std::vector<regles::Segment>& segments)
{
    Deplacement d{versFrontend(coup.pion), versFrontend(coup.direction), versFrontend(segments.front().depart),
                  versFrontend(segments.back().arrivee), {}};
    for (std::size_t i = 0; i + 1 < segments.size(); ++i) // les cases où le pion tourne (barrières de 2013)
        d.coudes.push_back(versFrontend(segments[i].arrivee));
    return d;
}

std::vector<Cible> versFrontend(std::span<const regles::Cible> cibles)
{
    std::vector<Cible> r;
    for (const regles::Cible& c : cibles)
        r.push_back(versFrontend(c));
    return r;
}

EtatPartie versFrontend(const donnees::PositionPosee& p)
{
    return EtatPartie{versFrontend(p.plateau), versFrontend(p.pions), versFrontend(p.cible)};
}

Phase versFrontend(partie::Phase p)
{
    switch (p) {
    case partie::Phase::REFLEXION: return Phase::Reflexion;
    case partie::Phase::SABLIER: return Phase::Sablier;
    case partie::Phase::DEMONSTRATION: return Phase::Demonstration;
    case partie::Phase::RESULTAT: return Phase::Resultat;
    case partie::Phase::FIN: return Phase::FinDePartie;
    }
    return Phase::Reflexion;
}

RefusAnnonce versFrontend(partie::CodeRefus code)
{
    switch (code) {
    case partie::CodeRefus::JOUEUR_INCONNU: return RefusAnnonce::JoueurInconnu;
    case partie::CodeRefus::ANNONCE_HORS_LIMITES: return RefusAnnonce::NombreInvalide;
    case partie::CodeRefus::ANNONCE_PAS_PLUS_BASSE: return RefusAnnonce::PlusHaute;
    // Le port n'a qu'un refus pour « pas maintenant » ; un nouveau code de la logique fera avertir le compilateur ici.
    case partie::CodeRefus::PHASE_INTERDITE:
    case partie::CodeRefus::EN_PAUSE:
    case partie::CodeRefus::PARTIE_TERMINEE:
    case partie::CodeRefus::TEMPS_RECULE: return RefusAnnonce::PhaseInterdite;
    }
    return RefusAnnonce::PhaseInterdite;
}

RaisonRefus versFrontend(donnees::CodeRefusPosition code)
{
    switch (code) {
    case donnees::CodeRefusPosition::NOMBRE_DE_PIONS: return RaisonRefus::NombreDeRobots;
    case donnees::CodeRefusPosition::PION_DANS_BLOC_CENTRAL: return RaisonRefus::BlocCentral;
    case donnees::CodeRefusPosition::PIONS_SUPERPOSES: return RaisonRefus::CaseOccupee;
    case donnees::CodeRefusPosition::PION_SUR_BARRIERE: return RaisonRefus::SurBarriere;
    case donnees::CodeRefusPosition::CIBLE_ABSENTE: return RaisonRefus::CibleInconnue;
    case donnees::CodeRefusPosition::CIBLES_SUPERPOSEES: return RaisonRefus::CiblesSuperposees;
    case donnees::CodeRefusPosition::CIBLE_DANS_BLOC_CENTRAL: return RaisonRefus::CibleDansBlocCentral;
    case donnees::CodeRefusPosition::CIBLE_SUR_BARRIERE: return RaisonRefus::CibleSurBarriere;
    case donnees::CodeRefusPosition::BARRIERE_DANS_BLOC_CENTRAL: return RaisonRefus::BarriereDansBlocCentral;
    }
    return RaisonRefus::CibleInconnue;
}

std::vector<Deplacement> simulerSur(const regles::Plateau& plateau, regles::Etat etat, const std::vector<Coup>& coups)
{
    std::vector<Deplacement> r;
    for (const Coup& c : coups) {
        const regles::Coup coup = versLogique(c);
        if (static_cast<int>(coup.pion) >= etat.nbPions())
            break;
        const auto segments = regles::trajet(plateau, etat, coup);
        if (segments.empty()) // s'arrête au premier coup nul
            break;
        r.push_back(deplacementDe(coup, segments));
        etat = etat.deplace(coup.pion, segments.back().arrivee);
    }
    return r;
}

} // namespace

LogiqueReelle::LogiqueReelle(Horloge horloge, std::uint64_t graine)
    : horloge_(std::move(horloge)), graine_(graine), alea_(graine)
{
    depart_ = versFrontend(donnees::tirerPosition(regles::Edition::E1999, alea_));
    etat_ = depart_;
}

LogiqueReelle::LogiqueReelle(EtatPartie depart, std::vector<Cible> cibles, Horloge horloge, std::uint64_t graine)
    : horloge_(std::move(horloge)), graine_(graine), alea_(graine), departImpose_(true),
      ciblesImposees_(std::move(cibles)), depart_(std::move(depart)), etat_(depart_)
{
}

// --- Hors partie : le bac à sable ---

EtatPartie LogiqueReelle::etat() const
{
    if (!partie_)
        return etat_;
    return EtatPartie{plateauPartie_, versFrontend(partie_->pions), versFrontend(partie_->manche.cible)};
}

std::optional<Deplacement> LogiqueReelle::deplacer(Coup coup)
{
    const regles::Coup c = versLogique(coup);
    if (partie_) {
        const partie::Resultat r = jouer(partie::Deplacer{std::nullopt, c});
        if (r.refus || r.trajet.empty())
            return std::nullopt;
        return deplacementDe(c, r.trajet);
    }
    if (atteinte_)
        return std::nullopt;
    const auto pions = versLogique(etat_.robots);
    const auto departPions = versLogique(depart_.robots);
    if (!pions || !departPions || static_cast<int>(c.pion) >= pions->nbPions() || !estValide(etat_.cible.position))
        return std::nullopt;
    const regles::Plateau plateau = versLogique(etat_.plateau, {});
    const auto segments = regles::trajet(plateau, *pions, c);
    if (segments.empty())
        return std::nullopt;

    const Case arrivee = versFrontend(segments.back().arrivee);
    for (Robot& r : etat_.robots) // l'ordre des robots du frontend est gardé
        if (r.couleur == coup.robot)
            r.position = arrivee;
    // La cible est atteinte quand la logique juge la suite de coups valide (ricochet, pion accepté, options).
    coupsBac_.push_back(c);
    const regles::Verdict v = regles::verifier(plateau, *departPions, versLogique(etat_.cible), coupsBac_,
                                               regles::Regles::pourEdition(editionDe(depart_.robots)));
    atteinte_ = v.code == regles::CodeVerdict::VALIDE;
    return deplacementDe(c, segments);
}

bool LogiqueReelle::cibleAtteinte() const
{
    if (partie_)
        return partie_->manche.phase == partie::Phase::RESULTAT && partie_->manche.gagnant.has_value();
    return atteinte_;
}

std::vector<Deplacement> LogiqueReelle::simuler(const std::vector<Coup>& coups) const
{
    if (partie_)
        return simulerSur(partie_->plateau, partie_->manche.depart, coups);
    return simulerDepuis(depart_, coups);
}

void LogiqueReelle::recommencer()
{
    etat_ = depart_;
    coupsBac_.clear();
    atteinte_ = false;
}

std::vector<Deplacement> LogiqueReelle::simulerDepuis(const EtatPartie& depart, const std::vector<Coup>& coups) const
{
    const auto pions = versLogique(depart.robots);
    if (!pions)
        return {};
    return simulerSur(versLogique(depart.plateau, {}), *pions, coups);
}

// --- Partie ---

partie::Resultat LogiqueReelle::jouer(const partie::Action& action, std::optional<std::int64_t> auPlusTot)
{
    std::int64_t ms = horloge_() - origine_;
    if (auPlusTot)
        ms = std::max(ms, *auPlusTot);
    const partie::Instant t = std::max(partie::Instant{partie::Duree{ms}}, partie_->dernierInstant);
    partie::Resultat r = partie::appliquer(*partie_, t, action);
    partie_ = r.etat;
    return r;
}

void LogiqueReelle::nouvellePartie(const Reglages& reglages)
{
    partie_.reset(); // une partie refusée par la logique ne laisse pas l'ancienne en place
    const regles::Edition edition = versLogique(reglages.edition);
    partie::ReglagesPartie r = partie::ReglagesPartie::pourEdition(edition, graine_ + parties_++);
    r.chrono = reglages.chrono == Prereglage::Rapide ? partie::ReglagesChrono::rapide() : partie::ReglagesChrono::classique();
    // 0 : jusqu'à épuisement des cibles (frontend) ; sinon le nombre choisi à la préparation.
    r.jetonsPourGagner = reglages.ciblesPourGagner > 0 ? reglages.ciblesPourGagner : 17;
    if (departImpose_) {
        const auto pions = versLogique(depart_.robots);
        if (!pions)
            return;
        const std::vector<Cible> cibles = ciblesDuPlateau(depart_.plateau);
        const auto faces = donnees::reconnaitre(versLogique(depart_.plateau, {}));
        r.depart = donnees::PositionPosee{regles::Regles::pourEdition(edition),
                                          faces ? faces->faces : std::array<std::string, 4>{},
                                          versLogique(depart_.plateau, cibles), *pions, versLogique(depart_.cible)};
    }
    auto resultat = partie::nouvelle(r, reglages.joueurs);
    if (!std::holds_alternative<partie::EtatPartie>(resultat))
        return; // réglages refusés par la logique : pas de partie (le frontend les valide avant)
    partie_ = std::get<partie::EtatPartie>(std::move(resultat));
    plateauPartie_ = departImpose_ ? depart_.plateau : versFrontend(partie_->plateau);
    origine_ = horloge_();
}

EtatManche LogiqueReelle::manche() const
{
    if (!partie_)
        return EtatManche{};
    const partie::Manche& m = partie_->manche;
    EtatManche e;
    e.phase = versFrontend(m.phase);
    e.numero = m.numero;
    for (const partie::Annonce& a : partie::annoncesEnVigueur(*partie_)) // dans l'ordre des démonstrations
        e.annonces.push_back(Annonce{a.joueur, a.nbCoups, origine_ + a.instant.time_since_epoch().count()});
    if (const auto echeance = partie::prochaineEcheance(*partie_))
        e.echeanceMs = origine_ + echeance->time_since_epoch().count();
    if (m.phase == partie::Phase::DEMONSTRATION)
        e.demonstrateur = m.annonceurs.front();
    if (m.phase == partie::Phase::DEMONSTRATION || m.phase == partie::Phase::RESULTAT)
        e.coupsJoues = static_cast<int>(m.coups.size()); // gardé au résultat : le bandeau affiche la solution
    if (m.phase == partie::Phase::RESULTAT)
        e.gagnant = m.gagnant;
    if (m.phase == partie::Phase::FIN)
        e.gagnant = partie::classement(*partie_).front().joueur;
    for (const partie::Joueur& j : partie_->joueurs)
        e.ciblesGagnees.push_back(static_cast<int>(j.jetons.size()));
    e.enPause = partie_->debutPause.has_value();
    return e;
}

RefusAnnonce LogiqueReelle::annoncer(int joueur, int coups, std::int64_t instantMs)
{
    if (!partie_)
        return RefusAnnonce::PhaseInterdite;
    const std::int64_t appui = instantMs - origine_;
    const partie::Resultat r =
        jouer(partie::Annoncer{joueur, coups, partie::Instant{partie::Duree{appui}}}, appui);
    return r.refus ? versFrontend(r.refus->code) : RefusAnnonce::Aucun;
}

void LogiqueReelle::actualiser()
{
    if (partie_)
        jouer(partie::Tic{});
}

void LogiqueReelle::abandonnerDemonstration()
{
    if (partie_)
        jouer(partie::Abandonner{std::nullopt});
}

void LogiqueReelle::mancheSuivante()
{
    if (partie_)
        jouer(partie::Suivante{});
}

void LogiqueReelle::mettreEnPause()
{
    if (partie_)
        jouer(partie::Pause{});
}

void LogiqueReelle::reprendre(bool memeManche)
{
    if (partie_)
        jouer(partie::Reprendre{memeManche});
}

// --- Atelier ---

EtatPartie LogiqueReelle::tirerPosition(Edition edition)
{
    return versFrontend(donnees::tirerPosition(versLogique(edition), alea_));
}

std::optional<RefusPosition> LogiqueReelle::validerPosition(const EtatPartie& p) const
{
    for (const Robot& r : p.robots)
        if (!estValide(r.position))
            return RefusPosition{RaisonRefus::HorsPlateau, r.position};
    const auto pions = versLogique(p.robots);
    if (!pions)
        return RefusPosition{RaisonRefus::NombreDeRobots, std::nullopt};
    if (!estValide(p.cible.position))
        return RefusPosition{RaisonRefus::CibleInconnue, std::nullopt};
    const donnees::PositionPosee posee{regles::Regles::pourEdition(editionDe(p.robots)), {},
                                       versLogique(p.plateau, ciblesDuPlateau(p.plateau)), *pions,
                                       versLogique(p.cible)};
    if (const auto refus = donnees::validerPosition(posee))
        return RefusPosition{versFrontend(refus->code),
                             refus->caseEnCause ? std::optional{versFrontend(*refus->caseEnCause)} : std::nullopt};
    return std::nullopt;
}

std::string LogiqueReelle::reference(const EtatPartie& p) const
{
    const auto disposition = donnees::reconnaitre(versLogique(p.plateau, {}));
    const auto pions = versLogique(p.robots);
    if (!disposition || !pions || !estValide(p.cible.position))
        return {}; // un plateau fait d'aucune de nos faces n'a pas de référence
    Plateau officiel = versFrontend(disposition->plateau);
    if (p.plateau.cibles.empty())
        officiel.cibles.clear(); // ancienne planche, sans ses cibles : comparée sur les murs et les barrières
    if (!memePlateau(officiel, p.plateau))
        return {}; // murs, barrières ou cibles modifiés dans l'Atelier
    const regles::Cible cible = versLogique(p.cible);
    return donnees::ecrireNotation(donnees::Position{editionDe(p.robots), disposition->faces, *pions,
                                                     donnees::Symbole{cible.couleur(), cible.forme()}});
}

std::optional<EtatPartie> LogiqueReelle::lireReference(const std::string& texte) const
{
    const auto debut = std::ranges::find_if_not(texte, [](unsigned char c) { return std::isspace(c) != 0; });
    const auto fin = std::ranges::find_if_not(texte.rbegin(), texte.rend(), [](unsigned char c) {
                         return std::isspace(c) != 0;
                     }).base();
    if (debut >= fin)
        return std::nullopt;
    const auto lue = donnees::lireNotation(std::string_view{&*debut, static_cast<std::size_t>(fin - debut)});
    if (!std::holds_alternative<donnees::Position>(lue))
        return std::nullopt;
    const auto posee = donnees::poser(std::get<donnees::Position>(lue));
    if (!std::holds_alternative<donnees::PositionPosee>(posee))
        return std::nullopt;
    return versFrontend(std::get<donnees::PositionPosee>(posee));
}

std::vector<Cible> LogiqueReelle::ciblesDuPlateau(const Plateau& plateau) const
{
    if (!plateau.cibles.empty())
        return plateau.cibles;
    if (departImpose_ && !ciblesImposees_.empty() && plateau == depart_.plateau)
        return ciblesImposees_;
    if (const auto disposition = donnees::reconnaitre(versLogique(plateau, {})))
        return versFrontend(disposition->plateau.cibles());
    return {};
}

} // namespace rr
