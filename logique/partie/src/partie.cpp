#include <rr/partie/partie.hpp>

#include <rr/donnees/validation.hpp>
#include <rr/regles/rule_engine.hpp>

#include <algorithm>
#include <cctype>

namespace rr::partie {

namespace {

using namespace std::chrono_literals;
using regles::Cible;
using regles::Couleur;

constexpr int ANNONCE_MAX = 99;
constexpr int JOUEURS_MAX = 8;
constexpr int CIBLES = 17;

std::size_t indice(int i)
{
    return static_cast<std::size_t>(i);
}

// --- Pioche et nouvelle cible ---

Cible tirerDeLaPioche(EtatPartie& e)
{
    const auto k = indice(e.alea.entier(0, static_cast<int>(e.pioche.size()) - 1));
    const Cible c = e.pioche[k];
    e.pioche.erase(e.pioche.begin() + static_cast<std::ptrdiff_t>(k));
    return c;
}

// Une manche qui commence en réflexion à l'instant debut.
Manche mancheEnReflexion(int numero, const Cible& cible, const regles::Etat& depart, Instant debut)
{
    return Manche{numero, cible, depart, Phase::REFLEXION, debut, {}, std::nullopt, {}, {}, {},
                  std::nullopt, std::nullopt, std::nullopt, std::nullopt};
}

// Une nouvelle manche à l'instant t : pions là où la précédente les a laissés, cible tirée de la pioche.
void nouvelleCible(EtatPartie& e, Instant t)
{
    const Cible cible = tirerDeLaPioche(e);
    e.manche = mancheEnReflexion(e.manche.numero + 1, cible, e.pions, t);
}

// Fin de la phase RÉSULTAT commencée à t (aucune si la manche suivante se lance à la main).
std::optional<Instant> finDuResultat(const EtatPartie& e, Instant t)
{
    return e.reglages.chrono.mancheSuivante ? std::optional{t + *e.reglages.chrono.mancheSuivante} : std::nullopt;
}

// La cible en cours retourne dans la pioche (à une place tirée).
void remettreLaCible(EtatPartie& e)
{
    const auto k = indice(e.alea.entier(0, static_cast<int>(e.pioche.size())));
    e.pioche.insert(e.pioche.begin() + static_cast<std::ptrdiff_t>(k), e.manche.cible);
}

void remelanger(EtatPartie& e, Instant t)
{
    remettreLaCible(e);
    nouvelleCible(e, t);
}

// --- Annonces et ordre des démonstrations ---

const Annonce* annonceEnVigueur(const Manche& m, int joueur)
{
    const Annonce* derniere = nullptr;
    for (const Annonce& a : m.annonces)
        if (a.joueur == joueur)
            derniere = &a;
    return derniere;
}

std::vector<int> ordreDesDemonstrations(const EtatPartie& e)
{
    std::vector<const Annonce*> enVigueur;
    for (int j = 0; j < static_cast<int>(e.joueurs.size()); ++j)
        if (const Annonce* a = annonceEnVigueur(e.manche, j))
            enVigueur.push_back(a);
    const bool jetonsDAbord = e.reglages.departage == Departage::MOINS_DE_JETONS_PUIS_ORDRE;
    std::ranges::stable_sort(enVigueur, [&](const Annonce* x, const Annonce* y) {
        if (x->nbCoups != y->nbCoups)
            return x->nbCoups < y->nbCoups;
        if (jetonsDAbord) {
            const auto jx = e.joueurs[indice(x->joueur)].jetons.size();
            const auto jy = e.joueurs[indice(y->joueur)].jetons.size();
            if (jx != jy)
                return jx < jy;
        }
        if (x->instant != y->instant)
            return x->instant < y->instant;
        return x->rang < y->rang;
    });
    std::vector<int> ordre;
    for (const Annonce* a : enVigueur)
        ordre.push_back(a->joueur);
    return ordre;
}

// --- Démonstration ---

// Personne ne réussit (tous ont échoué, ou le temps de réflexion est fini sans annonce) : la cible retourne dans la
// pioche (livrets) et la manche finit sans gagnant.
void personneNaReussi(EtatPartie& e, Instant t)
{
    Manche& m = e.manche;
    remettreLaCible(e);
    m.phase = Phase::RESULTAT;
    m.gagnant.reset();
    m.finDemo.reset();
    m.finResultat = finDuResultat(e, t);
}

void demarrerDemonstration(EtatPartie& e, Instant t)
{
    Manche& m = e.manche;
    e.pions = m.depart;
    m.coups.clear();
    m.axes = {};
    m.dernierCoup.reset();
    if (m.annonceurs.empty()) {
        personneNaReussi(e, t);
        return;
    }
    m.phase = Phase::DEMONSTRATION;
    m.finDemo = e.reglages.chrono.demonstration ? std::optional{t + *e.reglages.chrono.demonstration} : std::nullopt;
}

// Échec de l'annonceur courant : pions remis en place, l'annonceur suivant démontre (livrets : aucune pénalité).
void echec(EtatPartie& e, Instant t)
{
    e.manche.annonceurs.erase(e.manche.annonceurs.begin());
    demarrerDemonstration(e, t);
}

void reussite(EtatPartie& e, Instant t)
{
    Manche& m = e.manche;
    const int joueur = m.annonceurs.front();
    e.joueurs[indice(joueur)].jetons.push_back(m.cible);
    m.gagnant = joueur;
    m.phase = Phase::RESULTAT;
    m.finDemo.reset();
    m.finResultat = finDuResultat(e, t);
}

// Un pion accepté par la cible y est-il arrêté, ricochet fait s'il est obligatoire ?
bool cibleAtteinte(const EtatPartie& e)
{
    const auto occupant = e.pions.pionEn(e.manche.cible.position());
    if (!occupant || !e.manche.cible.accepte(*occupant))
        return false;
    return !e.reglages.regles.ricochetObligatoire || e.manche.axes[static_cast<std::size_t>(*occupant)] == 3;
}

// --- Fin de partie et manche suivante ---

bool partieFinie(const EtatPartie& e)
{
    if (e.pioche.empty())
        return true;
    return std::ranges::any_of(e.joueurs, [&](const Joueur& j) {
        return static_cast<int>(j.jetons.size()) >= e.jetonsPourGagner;
    });
}

void mancheSuivante(EtatPartie& e, Instant t)
{
    if (partieFinie(e)) {
        e.manche.phase = Phase::FIN;
        e.manche.finResultat.reset();
        return;
    }
    nouvelleCible(e, t);
}

// --- Échéances ---

std::optional<Instant> echeanceSuivante(const EtatPartie& e)
{
    const Manche& m = e.manche;
    const ReglagesChrono& c = e.reglages.chrono;
    switch (m.phase) {
    case Phase::REFLEXION: {
        std::optional<Instant> prochaine;
        for (const auto& d : {c.plafondReflexion, c.sablierAutomatique})
            if (d && (!prochaine || m.debut + *d < *prochaine))
                prochaine = m.debut + *d;
        return prochaine;
    }
    case Phase::SABLIER: return m.finSablier;
    case Phase::DEMONSTRATION: return m.finDemo;
    case Phase::RESULTAT: return m.finResultat;
    case Phase::FIN: return std::nullopt;
    }
    return std::nullopt;
}

void traiterEcheance(EtatPartie& e, Instant t)
{
    Manche& m = e.manche;
    const ReglagesChrono& c = e.reglages.chrono;
    switch (m.phase) {
    case Phase::REFLEXION:
        if (c.plafondReflexion && t == m.debut + *c.plafondReflexion) // le plafond l'emporte à égalité
            personneNaReussi(e, t);
        else {
            m.phase = Phase::SABLIER;
            m.finSablier = t + c.sablier;
        }
        return;
    case Phase::SABLIER:
        m.annonceurs = ordreDesDemonstrations(e);
        demarrerDemonstration(e, t); // sans annonce : personne n'a réussi
        return;
    case Phase::DEMONSTRATION: echec(e, t); return;
    case Phase::RESULTAT: mancheSuivante(e, t); return;
    case Phase::FIN: return;
    }
}

void traiterEcheances(EtatPartie& e, Instant t)
{
    if (e.debutPause)
        return;
    while (const auto prochaine = echeanceSuivante(e)) {
        if (*prochaine > t)
            return;
        traiterEcheance(e, *prochaine);
    }
}

// --- Actions ---

std::optional<CodeRefus> joueurInconnu(const EtatPartie& e, int joueur)
{
    if (joueur < 0 || joueur >= static_cast<int>(e.joueurs.size()))
        return CodeRefus::JOUEUR_INCONNU;
    return std::nullopt;
}

std::optional<CodeRefus> pasLAnnonceur(const EtatPartie& e, std::optional<int> joueur)
{
    if (joueur && *joueur != e.manche.annonceurs.front())
        return CodeRefus::PAS_TON_TOUR;
    return std::nullopt;
}

struct Actions {
    EtatPartie& e;
    Instant t;
    std::vector<regles::Segment>& trajet;

    std::optional<CodeRefus> operator()(const Tic&) const { return std::nullopt; }

    std::optional<CodeRefus> operator()(const Annoncer& a) const
    {
        Manche& m = e.manche;
        if (m.phase != Phase::REFLEXION && m.phase != Phase::SABLIER)
            return CodeRefus::PHASE_INTERDITE;
        if (const auto refus = joueurInconnu(e, a.joueur))
            return refus;
        if (a.nbCoups < 1 || a.nbCoups > ANNONCE_MAX)
            return CodeRefus::ANNONCE_HORS_LIMITES;
        if (const Annonce* avant = annonceEnVigueur(m, a.joueur); avant && a.nbCoups >= avant->nbCoups)
            return CodeRefus::ANNONCE_PAS_PLUS_BASSE;
        const Instant appui = std::min(a.appui.value_or(t), t);
        m.annonces.push_back(Annonce{a.joueur, a.nbCoups, appui, static_cast<int>(m.annonces.size())});
        if (m.phase == Phase::REFLEXION) { // la première annonce retourne le sablier (livrets)
            m.phase = Phase::SABLIER;
            m.finSablier = appui + e.reglages.chrono.sablier;
        }
        return std::nullopt;
    }

    std::optional<CodeRefus> operator()(const Deplacer& d) const
    {
        static const regles::RuleEngine moteur = regles::RuleEngine::standard();
        Manche& m = e.manche;
        if (m.phase != Phase::DEMONSTRATION)
            return CodeRefus::PHASE_INTERDITE;
        if (const auto refus = pasLAnnonceur(e, d.joueur))
            return refus;
        if (static_cast<int>(d.coup.pion) >= e.pions.nbPions())
            return CodeRefus::PION_INCONNU;
        const regles::ContexteCoup contexte{e.plateau, e.pions, e.reglages.regles, m.dernierCoup, d.coup};
        if (const auto code = moteur.refus(contexte))
            return *code == regles::CodeVerdict::REBOND_INTERDIT ? CodeRefus::REBOND_INTERDIT
                                                                 : CodeRefus::DEPLACEMENT_IMPOSSIBLE;

        trajet = regles::trajet(e.plateau, e.pions, d.coup);
        e.pions = e.pions.deplace(d.coup.pion, trajet.back().arrivee);
        m.coups.push_back(d.coup);
        m.dernierCoup = regles::Coup{d.coup.pion, trajet.back().direction};
        auto& axes = m.axes[static_cast<std::size_t>(d.coup.pion)];
        for (const regles::Segment& s : trajet) // une déviation compte comme ricochet (B10)
            axes = static_cast<std::uint8_t>(axes | (regles::estVerticale(s.direction) ? 1 : 2));

        const int joues = static_cast<int>(m.coups.size());
        const int annonce = annonceEnVigueur(m, m.annonceurs.front())->nbCoups;
        const bool atteinte = cibleAtteinte(e);
        if (e.reglages.regles.coupsExacts) { // 2013 : sur la cible pile au N-ième coup (B11)
            if (joues == annonce)
                atteinte ? reussite(e, t) : echec(e, t);
        } else if (atteinte) {               // 1999 : au plus N coups
            reussite(e, t);
        } else if (joues == annonce) {
            echec(e, t);
        }
        return std::nullopt;
    }

    std::optional<CodeRefus> operator()(const Abandonner& a) const
    {
        if (e.manche.phase != Phase::DEMONSTRATION)
            return CodeRefus::PHASE_INTERDITE;
        if (const auto refus = pasLAnnonceur(e, a.joueur))
            return refus;
        echec(e, t);
        return std::nullopt;
    }

    std::optional<CodeRefus> operator()(const Suivante&) const
    {
        if (e.manche.phase != Phase::RESULTAT)
            return CodeRefus::PHASE_INTERDITE;
        mancheSuivante(e, t);
        return std::nullopt;
    }

    std::optional<CodeRefus> operator()(const Pause&) const
    {
        if (e.debutPause)
            return CodeRefus::DEJA_EN_PAUSE;
        e.debutPause = t;
        return std::nullopt;
    }

    std::optional<CodeRefus> operator()(const Reprendre& r) const
    {
        if (!e.debutPause)
            return CodeRefus::PAS_EN_PAUSE;
        const Duree pause = t - *e.debutPause; // toutes les échéances sont décalées : aucune seconde n'est perdue
        Manche& m = e.manche;
        m.debut += pause;
        for (std::optional<Instant>* echeance : {&m.finSablier, &m.finDemo, &m.finResultat})
            if (*echeance)
                **echeance += pause;
        e.debutPause.reset();
        if (!r.memeManche && (m.phase == Phase::REFLEXION || m.phase == Phase::SABLIER))
            remelanger(e, t);
        return std::nullopt;
    }

    std::optional<CodeRefus> operator()(const Terminer&) const
    {
        e.manche.phase = Phase::FIN;
        e.debutPause.reset();
        return std::nullopt;
    }
};

} // namespace

ReglagesChrono ReglagesChrono::classique()
{
    return ReglagesChrono{std::nullopt, Duree{5min}, Duree{60s}, std::nullopt, std::nullopt};
}

ReglagesChrono ReglagesChrono::rapide()
{
    return ReglagesChrono{Duree{3min}, std::nullopt, Duree{30s}, Duree{60s}, std::nullopt};
}

ReglagesPartie ReglagesPartie::pourEdition(regles::Edition edition, std::uint64_t graine)
{
    return ReglagesPartie{regles::Regles::pourEdition(edition), ReglagesChrono::classique(),
                          edition == regles::Edition::E1999 ? Departage::MOINS_DE_JETONS_PUIS_ORDRE
                                                            : Departage::ORDRE_DES_ANNONCES,
                          std::nullopt, std::nullopt, graine};
}

std::variant<EtatPartie, Refus> nouvelle(const ReglagesPartie& reglages, std::span<const std::string> prenoms)
{
    if (prenoms.empty() || prenoms.size() > JOUEURS_MAX)
        return Refus{CodeRefus::NB_JOUEURS};
    for (const std::string& p : prenoms)
        if (std::ranges::all_of(p, [](char c) { return std::isspace(static_cast<unsigned char>(c)) != 0; }))
            return Refus{CodeRefus::PRENOM_VIDE};
    if (reglages.jetonsPourGagner && (*reglages.jetonsPourGagner < 1 || *reglages.jetonsPourGagner > CIBLES))
        return Refus{CodeRefus::JETONS_INVALIDES};

    donnees::Alea alea{reglages.graine};
    std::optional<donnees::PositionPosee> posee;
    std::vector<Cible> pioche;
    std::optional<Cible> premiere;
    if (reglages.depart) {
        posee = *reglages.depart;
        if (posee->regles.edition != reglages.regles.edition || donnees::validerPosition(*posee))
            return Refus{CodeRefus::DEPART_INVALIDE};
        premiere = posee->cible;
        for (const Cible& c : posee->plateau.cibles())
            if (!(c == posee->cible))
                pioche.push_back(c);
    } else {
        posee = donnees::tirerPosition(reglages.regles.edition, alea);
        pioche.assign(posee->plateau.cibles().begin(), posee->plateau.cibles().end());
    }
    alea.melanger(pioche);

    std::vector<Joueur> joueurs;
    for (const std::string& p : prenoms)
        joueurs.push_back(Joueur{p, {}});
    const int n = static_cast<int>(prenoms.size());
    const int jetons = reglages.jetonsPourGagner ? *reglages.jetonsPourGagner
                       : n == 2                  ? 8
                       : n == 3                  ? 6
                       : n == 4                  ? 5
                                                 : CIBLES;

    EtatPartie e{reglages, posee->faces, posee->plateau, posee->pions, std::move(joueurs), jetons,
                 mancheEnReflexion(0, posee->cible, posee->pions, Instant{}),
                 std::move(pioche), alea, Instant{}, std::nullopt};
    if (premiere)
        e.manche.numero = 1;
    else
        nouvelleCible(e, Instant{}); // tire la première cible de la pioche : manche 1
    return e;
}

Resultat appliquer(const EtatPartie& etat, Instant instant, const Action& action)
{
    Resultat r{etat, std::nullopt, {}};
    if (instant < etat.dernierInstant) {
        r.refus = Refus{CodeRefus::TEMPS_RECULE};
        return r;
    }
    EtatPartie& e = r.etat;
    traiterEcheances(e, instant);
    e.dernierInstant = instant;

    const bool tic = std::holds_alternative<Tic>(action);
    if (e.manche.phase == Phase::FIN && !tic) {
        r.refus = Refus{CodeRefus::PARTIE_TERMINEE};
        return r;
    }
    const bool permiseEnPause = tic || std::holds_alternative<Reprendre>(action) ||
                                std::holds_alternative<Terminer>(action) || std::holds_alternative<Pause>(action);
    if (e.debutPause && !permiseEnPause) {
        r.refus = Refus{CodeRefus::EN_PAUSE};
        return r;
    }

    // Chaque action vérifie tout avant de modifier l'état : un refus le laisse tel quel (échéances traitées).
    if (const auto code = std::visit(Actions{e, instant, r.trajet}, action))
        r.refus = Refus{*code};
    return r;
}

std::optional<Instant> prochaineEcheance(const EtatPartie& etat)
{
    if (etat.debutPause)
        return std::nullopt;
    return echeanceSuivante(etat);
}

std::vector<Annonce> annoncesEnVigueur(const EtatPartie& etat)
{
    std::vector<Annonce> v;
    for (const int joueur : ordreDesDemonstrations(etat))
        v.push_back(*annonceEnVigueur(etat.manche, joueur));
    return v;
}

std::vector<Classement> classement(const EtatPartie& etat)
{
    std::vector<Classement> c;
    for (int j = 0; j < static_cast<int>(etat.joueurs.size()); ++j)
        c.push_back(Classement{j, static_cast<int>(etat.joueurs[indice(j)].jetons.size()), 0});
    for (Classement& x : c)
        x.rang = 1 + static_cast<int>(std::ranges::count_if(c, [&](const Classement& y) { return y.jetons > x.jetons; }));
    std::ranges::stable_sort(c, [](const Classement& x, const Classement& y) { return x.jetons > y.jetons; });
    return c;
}

} // namespace rr::partie
