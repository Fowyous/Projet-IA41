#pragma once
// Fausse logique : un « fake » qui fonctionne vraiment (glissades, cible, déroulement d'une partie),
// avec le raccourci de règles simplifiées (pas d'obligation de ricochet, pas de barrières diagonales).

#include <deque>

#include "adaptateurs/fausse_logique/position_de_test.hpp"
#include "ports/port_jeu.hpp"

namespace rr {

class FausseLogique final : public PortJeu {
public:
    explicit FausseLogique(EtatPartie depart = positionDeTest(), std::vector<Cible> pile = pileDeTest(),
                           Horloge horloge = horlogeSysteme());

    EtatPartie etat() const override { return etat_; }
    std::optional<Deplacement> deplacer(Coup coup) override;
    bool cibleAtteinte() const override { return atteinte_; }
    std::vector<Deplacement> simuler(const std::vector<Coup>& coups) const override;
    void recommencer() override;

    void nouvellePartie(const Reglages& reglages) override;
    EtatManche manche() const override { return manche_; }
    std::int64_t maintenantMs() const override { return horloge_(); }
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
    std::optional<Deplacement> deplacerEnPartie(Coup coup);
    void commencerDemonstration(std::size_t rang);
    void echouerDemonstration();
    void terminerSansGagnant();
    std::optional<std::int64_t> echeance(Phase phase) const;

    EtatPartie initial_;          // position donnée au constructeur
    std::vector<Cible> pileInitiale_;
    Horloge horloge_;
    EtatPartie depart_;           // position de départ de la manche
    EtatPartie etat_;
    bool atteinte_ = false;

    bool enPartie_ = false;
    Reglages reglages_;
    std::deque<Cible> pile_;
    EtatManche manche_;
    std::size_t rangDemonstration_ = 0;
    std::int64_t debutPause_ = 0;
    std::size_t tirage_ = 0;      // prochaine position tirée dans recherchesDeTest()
};

} // namespace rr
