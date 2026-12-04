#include "Jeux.h"
#include "PointsJoueurs.h"
#include "Tour.h"
#include "Joueur.h"
#include "rules/RuleEngine.h"
#include <algorithm>
#include <memory>
#include <stdexcept>

namespace {
constexpr int NB_CIBLES = 17;

std::size_t indiceDe(Couleur pion){
    for (std::size_t i = 0; i < COULEURS_PIONS.size(); ++i){
        if (COULEURS_PIONS[i] == pion){
            return i;
        }
    }
    throw std::invalid_argument("Couleur de pion inconnue.");
}
}

Jeux::Jeux() : gameOver(false), points(), horloge(std::make_shared<Horloge>()){
}

Jeux::~Jeux() = default;

Jeux::Jeux(const Jeux& o)
    : gameOver(o.gameOver), points(o.points), plateau(o.plateau), plateauDebutTour(o.plateauDebutTour),
      regles(o.regles), chrono(o.chrono), jetonsPourGagner(o.jetonsPourGagner),
      horloge(std::make_shared<Horloge>(*o.horloge)), alea(o.alea), cibleImposee(o.cibleImposee), axes(o.axes),
      dernierMouvement(o.dernierMouvement), dernierTrajet(o.dernierTrajet){
    copierDepuis(o);
}

Jeux& Jeux::operator=(const Jeux& o){
    if (this != &o){
        Jeux copie(o);
        gameOver = copie.gameOver;
        points = copie.points;
        plateau = copie.plateau;
        plateauDebutTour = copie.plateauDebutTour;
        regles = copie.regles;
        chrono = copie.chrono;
        jetonsPourGagner = copie.jetonsPourGagner;
        horloge = copie.horloge;
        alea = copie.alea;
        cibleImposee = copie.cibleImposee;
        axes = copie.axes;
        dernierMouvement = copie.dernierMouvement;
        dernierTrajet = copie.dernierTrajet;
        joueurs = std::move(copie.joueurs); // les adresses des joueurs ne changent pas en les déplaçant
        tours = std::move(copie.tours);
    }
    return *this;
}

void Jeux::copierDepuis(const Jeux& o){
    joueurs.clear();
    for (const auto& ojoueur : o.joueurs){
        joueurs.push_back(std::make_unique<Joueur>(*ojoueur));
    }
    tours = o.tours;
    // Le joueur de même rang dans la copie.
    auto correspondant = [&](const Joueur& ancien) -> Joueur& {
        for (std::size_t i = 0; i < o.joueurs.size(); ++i){
            if (o.joueurs[i].get() == &ancien){
                return *joueurs[i];
            }
        }
        throw std::logic_error("Joueur inconnu de la partie copiée.");
    };
    for (Tour& tour : tours){
        tour.remplacerJoueurs(correspondant);
        tour.setHorloge(horloge);
    }
    points.remplacerJoueurs(correspondant);
}

const Tour& Jeux::getCeTour() const{
    return tours.back();
}

Tour& Jeux::getCeTour(){
    return tours.back();
}

Joueur& Jeux::ajouterJoueur(const std::string& nom){
    Joueur nouveau(nom);
    for (const auto& joueur : joueurs){
        if (*joueur == nouveau){
            throw std::invalid_argument("Un joueur porte déjà ce nom.");
        }
    }
    joueurs.push_back(std::make_unique<Joueur>(nouveau));
    return *joueurs.back();
}

bool Jeux::contientJoueur(const Joueur& joueur) const{
    return std::any_of(joueurs.begin(), joueurs.end(), [&](const auto& j) { return j.get() == &joueur; });
}

int Jeux::getJetonsPourGagner() const{
    if (jetonsPourGagner > 0){
        return jetonsPourGagner;
    }
    switch (joueurs.size()){
        case 2: return 8;
        case 3: return 6;
        case 4: return 5;
        default: return NB_CIBLES;
    }
}

void Jeux::prochainTour(){
    if (joueurs.empty()) {
        throw std::logic_error("Impossible de commencer un tour sans joueur.");
    }
    if (gameOver){
        return;
    }
    commencerTour(horloge->maintenant());
}

void Jeux::commencerTour(std::chrono::milliseconds instant){
    Cible but = cibleImposee ? *cibleImposee : choisirProchaineCible();
    cibleImposee.reset();
    but.setBut(true);
    // Sur le plateau, seule la cible du tour est le but : Case::cibleAtteinte() s'en sert.
    for (const CiblePlacee& c : plateau.getCibles()){
        Cible copie = c.cible;
        copie.setBut(c.cible.memeSymbole(but));
        plateau.placerCible(c.x, c.y, copie);
    }
    plateauDebutTour = plateau;
    // Le sablier n'est plus retourné ici : il l'est à la première annonce (ApplicateurChoixNbMouves), ou seul
    // après le temps de réflexion automatique (livrets).
    tours.emplace_back(but, static_cast<int>(tours.size()) + 1, horloge, instant);
    tours.back().setDureeSablier(chrono.sablier);
    tours.back().setDepartageParJetons(regles.departageParJetons);
    for (const auto& joueur : joueurs){
        joueur->setEtat(Type::choixNombreMouves);
    }
    axes = {};
    dernierMouvement.reset();
    dernierTrajet.clear();
}

Cible Jeux::choisirProchaineCible() {
    // Une cible déjà gagnée dans un tour précédent n'est pas proposée à nouveau. Une cible que personne n'a
    // réussie retourne dans la pile (livrets) : elle peut revenir.
    auto dejaGagnee = [this](const Cible& candidate) {
        for (const Tour& tour : tours) {
            if (tour.getGagnant() && tour.getBut().memeSymbole(candidate)) {
                return true;
            }
        }
        return false;
    };

    std::vector<Cible> candidates;
    for (const CiblePlacee& c : plateau.getCibles()) {
        if (!dejaGagnee(c.cible)) {
            candidates.push_back(c.cible);
        }
    }

    if (candidates.empty()) {
        throw std::logic_error("Plus aucune cible disponible pour un nouveau tour.");
    }

    // Alea et non un std::mt19937 statique : les tirages sont reproductibles avec une graine (setGraine).
    Cible choisie = candidates[static_cast<std::size_t>(alea.entier(0, static_cast<int>(candidates.size()) - 1))];
    choisie.setBut(true);
    return choisie;
}

Joueur& Jeux::getGagnant() {
    if (joueurs.empty()) {
        throw std::logic_error("Aucun joueur dans la partie.");
    }

    Joueur* meilleur = joueurs.front().get();
    int meilleurScore = points.getReussiteTotal(*meilleur);

    for (std::size_t i = 1; i < joueurs.size(); ++i) {
        int score = points.getReussiteTotal(*joueurs[i]);
        if (score > meilleurScore) {
            meilleur = joueurs[i].get();
            meilleurScore = score;
        }
    }

    return *meilleur;
}

std::vector<const Joueur*> Jeux::getGagnants() const {
    std::vector<const Joueur*> gagnants;
    for (const Classement& c : classement()) {
        if (c.rang == 1) {
            gagnants.push_back(c.joueur);
        }
    }
    return gagnants;
}

std::vector<Classement> Jeux::classement() const {
    std::vector<Classement> c;
    for (const auto& joueur : joueurs) {
        c.push_back({joueur.get(), points.getReussiteTotal(*joueur), 0});
    }
    for (Classement& x : c) {
        x.rang = 1 + static_cast<int>(std::count_if(c.begin(), c.end(), [&](const Classement& y) { return y.jetons > x.jetons; }));
    }
    std::stable_sort(c.begin(), c.end(), [](const Classement& x, const Classement& y) { return x.jetons > y.jetons; });
    return c;
}

// --- Échéances ---

std::optional<std::chrono::milliseconds> Jeux::prochaineEcheance() const {
    if (tours.empty() || gameOver || horloge->estEnPause()) {
        return std::nullopt;
    }
    const Tour& tour = tours.back();
    switch (tour.getEtat()) {
        case choixNombreMouves: {
            if (tour.sablierCommence()) {
                return tour.getFinSablier();
            }
            std::optional<std::chrono::milliseconds> prochaine;
            for (const auto& duree : {chrono.plafondReflexion, chrono.sablierAutomatique}) {
                if (duree && (!prochaine || tour.getDebutTour() + *duree < *prochaine)) {
                    prochaine = tour.getDebutTour() + *duree;
                }
            }
            return prochaine;
        }
        case choixRoute:
            if (chrono.demonstration && tour.getDebutDemonstration()) {
                return *tour.getDebutDemonstration() + *chrono.demonstration;
            }
            return std::nullopt;
        case attendreTour:
            if (chrono.tourSuivant && tour.getDebutResultat()) {
                return *tour.getDebutResultat() + *chrono.tourSuivant;
            }
            return std::nullopt;
    }
    return std::nullopt;
}

void Jeux::avancerEtatTour() {
    if (tours.empty() || gameOver || horloge->estEnPause()) {
        return;
    }
    const std::chrono::milliseconds maintenant = horloge->maintenant();
    // Chaque échéance est traitée à son propre instant : une démonstration qui commence à la fin du sablier a
    // tout son temps, même si cet appel arrive en retard.
    while (const auto echeance = prochaineEcheance()) {
        if (*echeance > maintenant) {
            return;
        }
        traiterEcheance(*echeance);
    }
}

void Jeux::traiterEcheance(std::chrono::milliseconds instant) {
    Tour& tour = getCeTour();
    switch (tour.getEtat()) {
        case choixNombreMouves:
            if (tour.sablierCommence()) {
                commencerDemonstration(instant);         // sablier écoulé
            } else if (chrono.plafondReflexion && instant == tour.getDebutTour() + *chrono.plafondReflexion) {
                personneNaReussi(instant);               // le plafond l'emporte à égalité
            } else {
                tour.commencerHorloge(instant);          // sablier automatique
            }
            return;
        case choixRoute:
            echecDemonstration(instant);                 // temps de démonstration écoulé
            return;
        case attendreTour:
            if (partieFinie()) {
                gameOver = true;
            } else {
                commencerTour(instant);
            }
            return;
    }
}

// --- Démonstration ---

void Jeux::commencerDemonstration(std::chrono::milliseconds instant) {
    Tour& tour = getCeTour();
    plateau = plateauDebutTour;
    axes = {};
    dernierMouvement.reset();
    dernierTrajet.clear();
    if (tour.pasMouvesPropose()) {
        personneNaReussi(instant);
        return;
    }
    tour.setEtat(Type::choixRoute);
    tour.commencerDemonstration(instant);
    for (const auto& joueur : joueurs) {
        joueur->setEtat(joueur.get() == tour.getDemonstrateur() ? Type::choixRoute : Type::attendreTour);
    }
}

void Jeux::echecDemonstration(std::chrono::milliseconds instant) {
    getCeTour().prochainJoueur(); // aucune pénalité (livrets) : le suivant démontre
    commencerDemonstration(instant);
}

void Jeux::personneNaReussi(std::chrono::milliseconds instant) {
    plateau = plateauDebutTour;
    getCeTour().terminer(nullptr, instant);
    for (const auto& joueur : joueurs) {
        joueur->setEtat(Type::attendreTour);
    }
}

void Jeux::enregistrerVictoire(Joueur& gagnant) {
    Tour& tour = getCeTour();
    points.sauvegardePoints(tour.getNbTour(), gagnant);
    tour.terminer(&gagnant, horloge->maintenant());
    for (const auto& joueur : joueurs) {
        joueur->setEtat(Type::attendreTour);
    }
}

bool Jeux::cibleAtteinte() const {
    for (const CiblePlacee& c : plateau.getCibles()) {
        const Case& cellule = plateau.getCase(c.x, c.y);
        if (cellule.cibleAtteinte()) {
            // Ricochet obligatoire : le pion a changé au moins une fois de direction (une déviation compte).
            return !regles.ricochetObligatoire || axes[indiceDe(cellule.getPion()->getCouleur())] == 3;
        }
    }
    return false;
}

bool Jeux::jouerMouvement(const Mouvement& mouvement) {
    Tour& tour = getCeTour();
    const Pion pion(mouvement.pion);
    std::vector<Segment> segments = plateau.trajet(pion, mouvement.direction);
    if (segments.empty() || !plateau.deplacer(pion, mouvement.direction)) {
        return false;
    }
    tour.ajouterMouvement(mouvement);
    dernierMouvement = Mouvement{mouvement.pion, segments.back().direction};
    std::uint8_t& axesDuPion = axes[indiceDe(mouvement.pion)];
    for (const Segment& s : segments) {
        axesDuPion = static_cast<std::uint8_t>(axesDuPion | (estVerticale(s.direction) ? 1 : 2));
    }
    dernierTrajet = std::move(segments);

    const int joues = static_cast<int>(tour.getMouvementsJoues().size());
    const int annonce = tour.getMouvePlusFaible();
    const bool atteinte = cibleAtteinte();
    Joueur& demonstrateur = *tour.getDemonstrateur();
    if (regles.coupsExacts) { // 2013 : sur la cible pile au dernier mouvement annoncé
        if (joues == annonce) {
            atteinte ? enregistrerVictoire(demonstrateur) : echecDemonstration(horloge->maintenant());
        }
    } else if (atteinte) {    // 1999 : au plus le nombre annoncé
        enregistrerVictoire(demonstrateur);
    } else if (joues == annonce) {
        echecDemonstration(horloge->maintenant());
    }
    return true;
}

void Jeux::abandonnerDemonstration() {
    if (!tours.empty() && getCeTour().getEtat() == choixRoute && !estEnPause()) {
        echecDemonstration(horloge->maintenant());
    }
}

// --- Tour suivant, pause, fin ---

bool Jeux::partieFinie() const {
    int gagnees = 0;
    for (const Tour& tour : tours) {
        gagnees += tour.getGagnant() ? 1 : 0;
    }
    if (gagnees >= static_cast<int>(plateau.getCibles().size())) {
        return true; // toutes les cibles sont gagnées
    }
    return std::any_of(joueurs.begin(), joueurs.end(), [&](const auto& j) {
        return points.getReussiteTotal(*j) >= getJetonsPourGagner();
    });
}

bool Jeux::tourSuivant() {
    if (tours.empty() || gameOver || estEnPause() || getCeTour().getEtat() != attendreTour) {
        return false;
    }
    if (partieFinie()) {
        gameOver = true;
    } else {
        commencerTour(horloge->maintenant());
    }
    return true;
}

void Jeux::mettreEnPause() {
    if (!gameOver) {
        horloge->mettreEnPause();
    }
}

void Jeux::reprendre(bool memeManche) {
    if (!estEnPause()) {
        return;
    }
    horloge->reprendre();
    if (!memeManche && !tours.empty() && getCeTour().getEtat() == choixNombreMouves) {
        // La cible retourne dans la pile (le tour interrompu n'a pas de gagnant) et un nouveau tour commence.
        commencerTour(horloge->maintenant());
    }
}
