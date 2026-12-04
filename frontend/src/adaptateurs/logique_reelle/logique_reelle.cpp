#include "adaptateurs/logique_reelle/logique_reelle.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <exception>
#include <limits>
#include <tuple>

#include <rr/donnees/assembleur.hpp>
#include <rr/donnees/notation.hpp>
#include <rr/donnees/tirage.hpp>
#include <rr/donnees/validation.hpp>

#include "Alea.h"
#include "Jeux.h"
#include "Verification.h"
#include "executeurCoups/ExecuteurCoup.h"
#include "rules/Rule.h"

// Dans ce fichier, les noms sans « :: » sont ceux du frontend (rr) ; ceux du modèle sont écrits ::Couleur, ::Cible…

namespace rr {

namespace {

using ms = std::chrono::milliseconds;

// --- Conversions frontend ↔ modèle ---

// Le frontend range les couleurs comme COULEURS_PIONS (rouge, vert, bleu, jaune, noir) : l'index sert de lien.
static_assert(::COULEURS_PIONS.size() == 5);
static_assert(static_cast<int>(Direction::Ouest) == static_cast<int>(::OUEST));

::Couleur versModele(Couleur c) { return ::COULEURS_PIONS[static_cast<std::size_t>(c)]; }

Couleur versFrontend(::Couleur c)
{
    for (std::size_t i = 0; i < ::COULEURS_PIONS.size(); ++i)
        if (::COULEURS_PIONS[i] == c)
            return static_cast<Couleur>(i);
    return Couleur::Noir; // MULTICOLORE : le frontend donne la couleur Noir au vortex (convention de la doublure)
}

::Directions versModele(Direction d) { return static_cast<::Directions>(d); }
Direction versFrontend(::Directions d) { return static_cast<Direction>(d); }
::Mouvement versModele(Coup c) { return ::Mouvement{versModele(c.robot), versModele(c.direction)}; }
::Edition versModele(Edition e) { return e == Edition::E2013 ? ::Edition::E2013 : ::Edition::E1999; }

::Forme versModele(Forme f)
{
    switch (f) {
    case Forme::Cercle: return ::Forme::CERCLE;
    case Forme::Triangle: return ::Forme::TRIANGLE;
    case Forme::Carre: return ::Forme::CARRE;
    case Forme::Hexagone: return ::Forme::HEXAGONE;
    case Forme::Vortex: return ::Forme::VORTEX;
    }
    return ::Forme::VORTEX;
}

Forme versFrontend(::Forme f)
{
    switch (f) {
    case ::Forme::CERCLE: return Forme::Cercle;
    case ::Forme::TRIANGLE: return Forme::Triangle;
    case ::Forme::CARRE: return Forme::Carre;
    case ::Forme::HEXAGONE: return Forme::Hexagone;
    case ::Forme::VORTEX:
    case ::Forme::CROIX: // sur aucune face livrée
    case ::Forme::LUNE: return Forme::Vortex;
    }
    return Forme::Vortex;
}

bool estValide(Case c) { return ::Plateaux::estDansPlateau(c.colonne, c.ligne); }
Case versFrontend(donnees::Coordonnees c) { return Case{c.x, c.y}; }

// La cible du frontend, sans sa case (aucune n'est le but : Jeux choisit le but du tour).
::Cible versModele(const Cible& c)
{
    return c.forme == Forme::Vortex ? ::Cible::vortex(false) : ::Cible(versModele(c.couleur), versModele(c.forme), false);
}

::CiblePlacee placee(const Cible& c) { return ::CiblePlacee{c.position.colonne, c.position.ligne, versModele(c)}; }

Cible versFrontend(const ::CiblePlacee& c)
{
    return Cible{versFrontend(c.cible.getCouleur()), versFrontend(c.cible.getForme()), Case{c.x, c.y}};
}

std::vector<Cible> versFrontend(const std::vector<::CiblePlacee>& cibles)
{
    std::vector<Cible> r;
    for (const ::CiblePlacee& c : cibles)
        r.push_back(versFrontend(c));
    return r;
}

// Les murs sont codés pareil des deux côtés : NORD=1, EST=2, SUD=4, OUEST=8. Le bord et le bloc central sont fermés
// par le constructeur de Plateaux. Une cible posée sur une case qui en porte déjà une la remplace (voir
// validerPosition, qui refuse ce cas).
::Plateaux versModele(const Plateau& p, const std::vector<Cible>& cibles)
{
    ::Plateaux r;
    for (int y = 0; y < ::Plateaux::TAILLE; ++y)
        for (int x = 0; x < ::Plateaux::TAILLE; ++x)
            for (const ::Directions d : ::TOUTES_LES_DIRECTIONS)
                if (p.murs[static_cast<std::size_t>(y * ::Plateaux::TAILLE + x)] & (1u << static_cast<unsigned>(d)))
                    r.ajouterMur(x, y, d);
    for (const Diagonale& d : p.diagonales)
        if (estValide(d.position))
            r.ajouterDiagonale(d.position.colonne, d.position.ligne,
                               ::Diagonale{d.montante ? ::Pente::MONTANTE : ::Pente::DESCENDANTE, versModele(d.couleur)});
    for (const Cible& c : cibles)
        if (estValide(c.position))
            r.placerCible(c.position.colonne, c.position.ligne, versModele(c));
    return r;
}

Plateau versFrontend(const ::Plateaux& p)
{
    Plateau r;
    for (int y = 0; y < ::Plateaux::TAILLE; ++y)
        for (int x = 0; x < ::Plateaux::TAILLE; ++x) {
            const ::Case& ici = p.getCase(x, y);
            r.murs[static_cast<std::size_t>(y * ::Plateaux::TAILLE + x)] = ici.getMurs();
            if (const auto& d = ici.getDiagonale())
                r.diagonales.push_back(Diagonale{Case{x, y}, versFrontend(d->couleur), d->pente == ::Pente::MONTANTE});
        }
    r.cibles = versFrontend(p.getCibles());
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

// Les robots du frontend (dans n'importe quel ordre) en cases rangées comme COULEURS_PIONS : 4 ou 5 robots, une
// couleur chacun, de rouge à jaune (et noir). Rien sinon. Les cases ne sont pas jugées ici.
std::optional<std::vector<donnees::Coordonnees>> versModele(const std::vector<Robot>& robots)
{
    if (robots.size() != 4 && robots.size() != 5)
        return std::nullopt;
    std::vector<std::optional<donnees::Coordonnees>> cases(robots.size());
    for (const Robot& r : robots) {
        const auto i = static_cast<std::size_t>(r.couleur);
        if (i >= cases.size() || cases[i])
            return std::nullopt;
        cases[i] = donnees::Coordonnees{r.position.colonne, r.position.ligne};
    }
    std::vector<donnees::Coordonnees> positions;
    for (const auto& c : cases)
        positions.push_back(*c);
    return positions;
}

std::vector<Robot> robotsDe(const ::Plateaux& p)
{
    std::vector<Robot> r;
    for (const ::Couleur c : ::COULEURS_PIONS)
        if (const ::Case* ici = p.trouverPion(c))
            r.push_back(Robot{versFrontend(c), Case{ici->getX(), ici->getY()}});
    return r;
}

std::vector<Robot> versFrontend(const std::vector<donnees::Coordonnees>& pions)
{
    std::vector<Robot> r;
    for (std::size_t i = 0; i < pions.size(); ++i)
        r.push_back(Robot{static_cast<Couleur>(i), versFrontend(pions[i])});
    return r;
}

::Edition editionDe(const std::vector<Robot>& robots)
{
    return robots.size() == 5 ? ::Edition::E2013 : ::Edition::E1999;
}

EtatPartie versFrontend(const donnees::PositionPosee& p)
{
    return EtatPartie{versFrontend(p.plateau), versFrontend(p.pions), versFrontend(p.cible)};
}

// Le plateau avec les pions posés ; rien si un pion ne peut pas y être posé (hors plateau, bloc central, barrière,
// case occupée).
std::optional<::Plateaux> avecPions(::Plateaux p, const std::vector<donnees::Coordonnees>& pions)
{
    for (std::size_t i = 0; i < pions.size(); ++i)
        if (!::Plateaux::estDansPlateau(pions[i].x, pions[i].y) ||
            !p.placerPion(pions[i].x, pions[i].y, ::Pion(::COULEURS_PIONS[i])))
            return std::nullopt;
    return p;
}

Deplacement deplacementDe(::Mouvement m, const std::vector<::Segment>& segments)
{
    Deplacement d{versFrontend(m.pion), versFrontend(m.direction),
                  Case{segments.front().departX, segments.front().departY},
                  Case{segments.back().arriveeX, segments.back().arriveeY}, {}};
    for (std::size_t i = 0; i + 1 < segments.size(); ++i) // les cases où le pion tourne (barrières de 2013)
        d.coudes.push_back(Case{segments[i].arriveeX, segments[i].arriveeY});
    return d;
}

// Rejoue les coups sur une copie du plateau ; s'arrête au premier coup nul ou au premier robot absent.
std::vector<Deplacement> simulerSur(::Plateaux plateau, const std::vector<Coup>& coups)
{
    std::vector<Deplacement> r;
    for (const Coup& c : coups) {
        const ::Mouvement m = versModele(c);
        const auto segments = plateau.trajet(::Pion(m.pion), m.direction);
        if (segments.empty())
            break;
        r.push_back(deplacementDe(m, segments));
        plateau.deplacer(::Pion(m.pion), m.direction);
    }
    return r;
}

RefusAnnonce versFrontend(::CodeRegle code)
{
    switch (code) {
    case ::CodeRegle::JOUEUR_INCONNU: return RefusAnnonce::JoueurInconnu;
    case ::CodeRegle::ANNONCE_HORS_LIMITES: return RefusAnnonce::NombreInvalide;
    case ::CodeRegle::ANNONCE_PAS_PLUS_BASSE: return RefusAnnonce::PlusHaute;
    // Le port n'a qu'un refus pour « pas maintenant » ; un nouveau code fera avertir le compilateur ici.
    case ::CodeRegle::PARTIE_TERMINEE:
    case ::CodeRegle::EN_PAUSE:
    case ::CodeRegle::PHASE_INTERDITE:
    case ::CodeRegle::PAS_TON_TOUR:
    case ::CodeRegle::PION_INCONNU:
    case ::CodeRegle::MOUVEMENTS_EN_TROP:
    case ::CodeRegle::DEPLACEMENT_IMPOSSIBLE:
    case ::CodeRegle::REBOND_INTERDIT: return RefusAnnonce::PhaseInterdite;
    }
    return RefusAnnonce::PhaseInterdite;
}

RaisonRefus versFrontend(donnees::CodeRefusPosition code)
{
    switch (code) {
    case donnees::CodeRefusPosition::NOMBRE_DE_PIONS: return RaisonRefus::NombreDeRobots;
    case donnees::CodeRefusPosition::PION_HORS_PLATEAU: return RaisonRefus::HorsPlateau;
    case donnees::CodeRefusPosition::PION_DANS_BLOC_CENTRAL: return RaisonRefus::BlocCentral;
    case donnees::CodeRefusPosition::PIONS_SUPERPOSES: return RaisonRefus::CaseOccupee;
    case donnees::CodeRefusPosition::PION_SUR_BARRIERE: return RaisonRefus::SurBarriere;
    case donnees::CodeRefusPosition::CIBLE_ABSENTE: return RaisonRefus::CibleInconnue;
    case donnees::CodeRefusPosition::CIBLE_DANS_BLOC_CENTRAL: return RaisonRefus::CibleDansBlocCentral;
    case donnees::CodeRefusPosition::CIBLE_SUR_BARRIERE: return RaisonRefus::CibleSurBarriere;
    case donnees::CodeRefusPosition::BARRIERE_DANS_BLOC_CENTRAL: return RaisonRefus::BarriereDansBlocCentral;
    }
    return RaisonRefus::CibleInconnue;
}

bool refusDePion(donnees::CodeRefusPosition code)
{
    switch (code) {
    case donnees::CodeRefusPosition::NOMBRE_DE_PIONS:
    case donnees::CodeRefusPosition::PION_HORS_PLATEAU:
    case donnees::CodeRefusPosition::PION_DANS_BLOC_CENTRAL:
    case donnees::CodeRefusPosition::PIONS_SUPERPOSES:
    case donnees::CodeRefusPosition::PION_SUR_BARRIERE: return true;
    default: return false;
    }
}

} // namespace

struct LogiqueReelle::Impl {
    Impl(Horloge h, std::uint64_t g) : horloge(std::move(h)), graine(g), alea(g) {}

    Horloge horloge;
    std::uint64_t graine;
    ::Alea alea;

    bool departImpose = false;
    std::vector<Cible> ciblesImposees;

    // Hors partie : le bac à sable.
    EtatPartie depart;
    EtatPartie etat;
    std::vector<::Mouvement> mouvementsBac; // joués depuis le départ, jugés par verifierSolution
    bool atteinte = false;

    // En partie.
    std::optional<::Jeux> jeux;
    ::ExecuteurCoup executeur;
    Plateau plateauPartie;      // tel que le frontend l'a donné ou le dessine
    std::int64_t origine = 0;   // instant de l'horloge au début de la partie
    std::uint64_t parties = 0;  // une graine différente par partie
    // Le dernier appui de buzzer reçu : un appui daté après l'horloge fait avancer le temps jusqu'à lui, comme le
    // faisait l'adaptateur précédent ; sinon l'annonce serait ramenée à « maintenant » et perdrait sa priorité.
    std::int64_t plancher = std::numeric_limits<std::int64_t>::min();

    std::int64_t maintenant() const { return std::max(horloge(), plancher); }

    // Temps de la partie (pauses retirées) → instant de l'horloge du frontend, et inversement. Le décalage est celui
    // de maintenant : un instant d'avant la dernière pause est décalé de la durée de celle-ci (sans effet sur l'ordre).
    std::int64_t decalage() const { return maintenant() - jeux->getHorloge().maintenant().count(); }
    std::int64_t versHorloge(ms t) const { return t.count() + decalage(); }
    ms versPartie(std::int64_t instant) const { return ms{instant - decalage()}; }

    int indexDe(const ::Joueur* joueur) const
    {
        const auto& joueurs = jeux->getJoueurs();
        for (std::size_t i = 0; i < joueurs.size(); ++i)
            if (joueurs[i].get() == joueur)
                return static_cast<int>(i);
        return -1;
    }

    std::vector<Cible> ciblesDuPlateau(const Plateau& plateau) const
    {
        if (!plateau.cibles.empty())
            return plateau.cibles;
        if (departImpose && !ciblesImposees.empty() && plateau == depart.plateau)
            return ciblesImposees;
        if (const auto disposition = donnees::reconnaitre(versModele(plateau, {})))
            return versFrontend(disposition->plateau.getCibles());
        return {};
    }

    // Fait d'abord tomber les échéances passées (fin du sablier, délai de démonstration…).
    void avancer()
    {
        if (jeux && !jeux->estTerminee())
            jeux->avancerEtatTour();
    }

    std::optional<::CodeRegle> executer(::Coup& coup)
    {
        const ::ResultatVerification r = executeur.executer(coup, *jeux);
        if (r.valide)
            return std::nullopt;
        return r.regleViolee ? std::optional{r.regleViolee->code()} : std::optional{::CodeRegle::PHASE_INTERDITE};
    }
};

LogiqueReelle::LogiqueReelle(Horloge horloge, std::uint64_t graine)
    : impl_(std::make_unique<Impl>(std::move(horloge), graine))
{
    impl_->depart = versFrontend(donnees::tirerPosition(::Edition::E1999, impl_->alea));
    impl_->etat = impl_->depart;
}

LogiqueReelle::LogiqueReelle(EtatPartie depart, std::vector<Cible> cibles, Horloge horloge, std::uint64_t graine)
    : impl_(std::make_unique<Impl>(std::move(horloge), graine))
{
    impl_->departImpose = true;
    impl_->ciblesImposees = std::move(cibles);
    impl_->depart = std::move(depart);
    impl_->etat = impl_->depart;
}

LogiqueReelle::~LogiqueReelle() = default;
LogiqueReelle::LogiqueReelle(LogiqueReelle&&) noexcept = default;
LogiqueReelle& LogiqueReelle::operator=(LogiqueReelle&&) noexcept = default;

// --- Hors partie : le bac à sable ---

EtatPartie LogiqueReelle::etat() const
{
    const Impl& i = *impl_;
    if (!i.jeux)
        return i.etat;
    const ::Cible& but = i.jeux->getCeTour().getBut();
    Cible cible{versFrontend(but.getCouleur()), versFrontend(but.getForme()), Case{-1, -1}};
    for (const ::CiblePlacee& c : i.jeux->getPlateau().getCibles())
        if (c.cible.memeSymbole(but))
            cible.position = Case{c.x, c.y};
    return EtatPartie{i.plateauPartie, robotsDe(i.jeux->getPlateau()), cible};
}

std::optional<Deplacement> LogiqueReelle::deplacer(Coup coup)
{
    Impl& i = *impl_;
    const ::Mouvement m = versModele(coup);
    if (i.jeux) {
        // Le coup est au nom du démonstrateur ; hors démonstration, RegleBonnePhase le refuse.
        ::Joueur* joueur = i.jeux->getCeTour().getDemonstrateur();
        ::Coup c(joueur ? *joueur : *i.jeux->getJoueurs().front(), std::vector<::Mouvement>{m});
        if (i.executer(c) || i.jeux->getDernierTrajet().empty())
            return std::nullopt;
        return deplacementDe(m, i.jeux->getDernierTrajet());
    }
    if (i.atteinte)
        return std::nullopt;
    const auto pions = versModele(i.etat.robots);
    const auto departPions = versModele(i.depart.robots);
    if (!pions || !departPions || !estValide(i.etat.cible.position))
        return std::nullopt;
    const ::Plateaux murs = versModele(i.etat.plateau, {});
    const auto plateau = avecPions(murs, *pions);
    const auto depart = avecPions(murs, *departPions);
    if (!plateau || !depart)
        return std::nullopt;
    const auto segments = plateau->trajet(::Pion(m.pion), m.direction);
    if (segments.empty())
        return std::nullopt;

    const Case arrivee{segments.back().arriveeX, segments.back().arriveeY};
    for (Robot& r : i.etat.robots) // l'ordre des robots du frontend est gardé
        if (r.couleur == coup.robot)
            r.position = arrivee;
    // La cible est atteinte quand la logique juge la suite de mouvements valide (ricochet, pion accepté, options).
    i.mouvementsBac.push_back(m);
    const ::Verdict v = ::verifierSolution(*depart, placee(i.etat.cible), i.mouvementsBac,
                                           ::Regles::pourEdition(editionDe(i.depart.robots)));
    i.atteinte = v.code == ::CodeVerdict::VALIDE;
    return deplacementDe(m, segments);
}

bool LogiqueReelle::cibleAtteinte() const
{
    const Impl& i = *impl_;
    if (i.jeux)
        return i.jeux->getCeTour().getEtat() == ::attendreTour && i.jeux->getCeTour().getGagnant() != nullptr;
    return i.atteinte;
}

std::vector<Deplacement> LogiqueReelle::simuler(const std::vector<Coup>& coups) const
{
    if (impl_->jeux)
        return simulerSur(impl_->jeux->getPlateauDebutTour(), coups);
    return simulerDepuis(impl_->depart, coups);
}

void LogiqueReelle::recommencer()
{
    impl_->etat = impl_->depart;
    impl_->mouvementsBac.clear();
    impl_->atteinte = false;
}

std::vector<Deplacement> LogiqueReelle::simulerDepuis(const EtatPartie& depart, const std::vector<Coup>& coups) const
{
    const auto pions = versModele(depart.robots);
    if (!pions)
        return {};
    const auto plateau = avecPions(versModele(depart.plateau, {}), *pions);
    if (!plateau)
        return {};
    return simulerSur(*plateau, coups);
}

// --- Partie ---

void LogiqueReelle::nouvellePartie(const Reglages& reglages)
{
    Impl& i = *impl_;
    i.jeux.reset(); // une partie refusée par la logique ne laisse pas l'ancienne en place
    const ::Edition edition = versModele(reglages.edition);
    const std::uint64_t graine = i.graine + i.parties++;

    ::Plateaux plateau;
    std::optional<::Cible> premiere;
    if (i.departImpose) {
        const auto pions = versModele(i.depart.robots);
        const auto pose = pions ? avecPions(versModele(i.depart.plateau, i.ciblesDuPlateau(i.depart.plateau)), *pions)
                                : std::nullopt;
        if (!pose)
            return;
        plateau = *pose;
        premiere = versModele(i.depart.cible);
    } else {
        ::Alea alea(graine);
        const donnees::PositionPosee position = donnees::tirerPosition(edition, alea);
        plateau = donnees::plateauDeDepart(position);
        premiere = position.cible.cible;
    }

    ::Jeux jeux;
    jeux.setRegles(::Regles::pourEdition(edition));
    jeux.setReglagesChrono(reglages.chrono == Prereglage::Rapide ? ::ReglagesChrono::rapide()
                                                                 : ::ReglagesChrono::classique());
    // 0 : jusqu'à épuisement des cibles (frontend) ; sinon le nombre choisi à la préparation.
    jeux.setJetonsPourGagner(reglages.ciblesPourGagner > 0 ? reglages.ciblesPourGagner : 17);
    jeux.setGraine(graine);
    jeux.setPlateau(plateau);
    jeux.imposerPremiereCible(*premiere);
    i.plancher = std::numeric_limits<std::int64_t>::min();
    i.origine = i.horloge();
    Impl* moi = &i; // adresse stable (unique_ptr) : l'horloge de la partie lit celle du frontend
    jeux.setHorloge(std::make_shared<::Horloge>([moi] { return ms{moi->maintenant() - moi->origine}; }));
    try {
        for (const std::string& nom : reglages.joueurs)
            jeux.ajouterJoueur(nom);
        jeux.prochainTour();
    } catch (const std::exception&) {
        return; // réglages refusés par la logique (nom vide ou en double, aucun joueur) : pas de partie
    }
    i.jeux = std::move(jeux);
    i.plateauPartie = i.departImpose ? i.depart.plateau : versFrontend(i.jeux->getPlateau());
}

EtatManche LogiqueReelle::manche() const
{
    const Impl& i = *impl_;
    if (!i.jeux)
        return EtatManche{};
    const ::Tour& tour = i.jeux->getCeTour();
    EtatManche e;
    const ::Type etat = tour.getEtat();
    e.phase = i.jeux->estTerminee() ? Phase::FinDePartie
              : etat == ::attendreTour ? Phase::Resultat
              : etat == ::choixRoute   ? Phase::Demonstration
              : tour.sablierCommence() ? Phase::Sablier
                                       : Phase::Reflexion;
    e.numero = tour.getNbTour();
    for (const ::MouvesJoueurs& a : tour.getAnnonces()) // dans l'ordre des démonstrations
        e.annonces.push_back(Annonce{i.indexDe(a.joueur), a.nbMouves, i.versHorloge(a.instant)});
    if (const auto echeance = i.jeux->prochaineEcheance())
        e.echeanceMs = i.versHorloge(*echeance);
    if (e.phase == Phase::Demonstration)
        e.demonstrateur = i.indexDe(tour.getDemonstrateur());
    if (e.phase == Phase::Demonstration || e.phase == Phase::Resultat)
        e.coupsJoues = static_cast<int>(tour.getMouvementsJoues().size()); // le bandeau du résultat l'affiche
    if (e.phase == Phase::Resultat && tour.getGagnant())
        e.gagnant = i.indexDe(tour.getGagnant());
    if (e.phase == Phase::FinDePartie)
        e.gagnant = i.indexDe(i.jeux->classement().front().joueur);
    for (const auto& joueur : i.jeux->getJoueurs())
        e.ciblesGagnees.push_back(i.jeux->getJetons(*joueur));
    e.enPause = i.jeux->estEnPause();
    return e;
}

std::int64_t LogiqueReelle::maintenantMs() const
{
    return impl_->maintenant();
}

RefusAnnonce LogiqueReelle::annoncer(int joueur, int coups, std::int64_t instantMs)
{
    Impl& i = *impl_;
    if (!i.jeux)
        return RefusAnnonce::PhaseInterdite;
    const auto& joueurs = i.jeux->getJoueurs();
    if (joueur < 0 || static_cast<std::size_t>(joueur) >= joueurs.size())
        return RefusAnnonce::JoueurInconnu;
    if (!i.jeux->estEnPause()) // en pause, le temps de la partie ne doit pas bouger
        i.plancher = std::max(i.plancher, instantMs);
    ::Coup c(*joueurs[static_cast<std::size_t>(joueur)], coups, std::chrono::seconds{0});
    c.setInstant(i.versPartie(instantMs)); // l'appui du buzzer ; ApplicateurChoixNbMouves le borne à maintenant
    const auto refus = i.executer(c);
    return refus ? versFrontend(*refus) : RefusAnnonce::Aucun;
}

void LogiqueReelle::actualiser()
{
    impl_->avancer();
}

void LogiqueReelle::abandonnerDemonstration()
{
    impl_->avancer();
    if (impl_->jeux)
        impl_->jeux->abandonnerDemonstration();
}

void LogiqueReelle::mancheSuivante()
{
    impl_->avancer();
    if (impl_->jeux)
        impl_->jeux->tourSuivant();
}

void LogiqueReelle::mettreEnPause()
{
    impl_->avancer();
    if (impl_->jeux)
        impl_->jeux->mettreEnPause();
}

void LogiqueReelle::reprendre(bool memeManche)
{
    if (impl_->jeux)
        impl_->jeux->reprendre(memeManche);
}

// --- Atelier ---

EtatPartie LogiqueReelle::tirerPosition(Edition edition)
{
    return versFrontend(donnees::tirerPosition(versModele(edition), impl_->alea));
}

std::optional<RefusPosition> LogiqueReelle::validerPosition(const EtatPartie& p) const
{
    for (const Robot& r : p.robots)
        if (!estValide(r.position))
            return RefusPosition{RaisonRefus::HorsPlateau, r.position};
    const auto pions = versModele(p.robots);
    if (!pions)
        return RefusPosition{RaisonRefus::NombreDeRobots, std::nullopt};
    if (!estValide(p.cible.position))
        return RefusPosition{RaisonRefus::CibleInconnue, std::nullopt};

    // Plateaux ne porte qu'une cible par case : la superposition se voit ici, sur la liste du frontend.
    const std::vector<Cible> cibles = impl_->ciblesDuPlateau(p.plateau);
    std::optional<Case> superposee;
    for (std::size_t a = 0; a < cibles.size() && !superposee; ++a)
        for (std::size_t b = 0; b < a; ++b)
            if (cibles[a].position == cibles[b].position)
                superposee = cibles[a].position;

    const donnees::PositionPosee posee{::Regles::pourEdition(editionDe(p.robots)), {}, versModele(p.plateau, cibles),
                                       *pions, placee(p.cible)};
    const auto refus = donnees::validerPosition(posee);
    if (superposee && (!refus || !refusDePion(refus->code))) // même ordre que les contrôles : pions, puis cibles
        return RefusPosition{RaisonRefus::CiblesSuperposees, superposee};
    if (refus)
        return RefusPosition{versFrontend(refus->code),
                             refus->caseEnCause ? std::optional{versFrontend(*refus->caseEnCause)} : std::nullopt};
    return std::nullopt;
}

std::string LogiqueReelle::reference(const EtatPartie& p) const
{
    const auto disposition = donnees::reconnaitre(versModele(p.plateau, {}));
    const auto pions = versModele(p.robots);
    if (!disposition || !pions || !estValide(p.cible.position))
        return {}; // un plateau fait d'aucune de nos faces n'a pas de référence
    Plateau officiel = versFrontend(disposition->plateau);
    if (p.plateau.cibles.empty())
        officiel.cibles.clear(); // ancienne planche, sans ses cibles : comparée sur les murs et les barrières
    if (!memePlateau(officiel, p.plateau))
        return {}; // murs, barrières ou cibles modifiés dans l'Atelier
    const ::Cible cible = versModele(p.cible);
    return donnees::ecrireNotation(donnees::Position{editionDe(p.robots), disposition->faces, *pions,
                                                     donnees::Symbole{cible.getCouleur(), cible.getForme()}});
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
    return impl_->ciblesDuPlateau(plateau);
}

} // namespace rr
