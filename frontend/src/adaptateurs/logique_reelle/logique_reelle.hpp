#pragma once
// Adaptateur de la vraie logique (jonction, décision 32) : le port Jeu au-dessus du modèle du jeu (logique/model :
// Plateaux, Jeux, Tour, ExecuteurCoup et ses règles) et de rr::donnees (faces, tirage, notation, validation).
// C++ pur, sans Qt. Il remplace la doublure FausseLogique ; le solveur (IA) reste à part.
//
// Hors partie (Atelier, essais), les pions se déplacent librement : seul un coup nul est refusé, et la cible est
// atteinte quand la logique juge valides les coups joués depuis le départ. En partie, chaque annonce et chaque
// mouvement passe par ExecuteurCoup (ses règles décident), daté par l'horloge (millisecondes depuis le début de la
// partie, pauses retirées).
//
// Le modèle déclare ses classes hors de tout espace de noms (Couleur, Case, Cible…), comme le frontend dans rr : elles
// restent cachées dans le .cpp (Impl), pour que « using namespace rr » ne devienne jamais ambigu.

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "ports/port_jeu.hpp"

namespace rr {

class LogiqueReelle final : public PortJeu {
public:
    // Position de départ tirée (1999) avec la graine ; les parties sont tirées elles aussi.
    explicit LogiqueReelle(Horloge horloge = horlogeSysteme(), std::uint64_t graine = 1);

    // Position imposée, pour le bac à sable et pour les parties. cibles : celles de son plateau s'il n'est fait
    // d'aucune de nos faces ; vide, elles sont retrouvées d'après ses murs.
    LogiqueReelle(EtatPartie depart, std::vector<Cible> cibles, Horloge horloge = horlogeSysteme(),
                  std::uint64_t graine = 1);

    ~LogiqueReelle() override;
    LogiqueReelle(LogiqueReelle&&) noexcept;
    LogiqueReelle& operator=(LogiqueReelle&&) noexcept;

    EtatPartie etat() const override;
    std::optional<Deplacement> deplacer(Coup coup) override;
    bool cibleAtteinte() const override;
    std::vector<Deplacement> simuler(const std::vector<Coup>& coups) const override;
    void recommencer() override;

    void nouvellePartie(const Reglages& reglages) override;
    EtatManche manche() const override;
    std::int64_t maintenantMs() const override;
    RefusAnnonce annoncer(int joueur, int coups, std::int64_t instantMs) override;
    void actualiser() override;
    void abandonnerDemonstration() override;
    void mancheSuivante() override;
    void mettreEnPause() override;
    void reprendre(bool memeManche) override;

    EtatPartie tirerPosition(Edition edition) override;
    std::optional<RefusPosition> validerPosition(const EtatPartie& p) const override;
    std::string reference(const EtatPartie& p) const override;
    std::optional<EtatPartie> lireReference(const std::string& texte) const override;
    std::vector<Cible> ciblesDuPlateau(const Plateau& plateau) const override;
    std::vector<Deplacement> simulerDepuis(const EtatPartie& depart, const std::vector<Coup>& coups) const override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_; // adresse stable : l'horloge de la partie s'y réfère
};

} // namespace rr
