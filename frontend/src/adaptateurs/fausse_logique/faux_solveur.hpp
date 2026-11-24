#pragma once
// Faux solveur (décision 35) : il ne cherche pas, il relit des recherches enregistrées à l'avance,
// et répond après un délai fixe par niveau, en temps simulé.

#include <map>

#include "ports/port_solveur.hpp"

namespace rr {

std::int64_t delaiFauxSolveur(NiveauIA n); // 20000, 10000, 4000 ms
inline constexpr const char* nomFauxSolveur = "faux solveur";

class FauxSolveur final : public PortSolveur {
public:
    explicit FauxSolveur(Planificateur planifier);

    void resoudre(const EtatPartie& depart, Rappel rappel) override;
    int chercher(const EtatPartie& depart, NiveauIA niveau, Ecouteur ecouteur) override;
    void suspendre(int recherche) override;
    void reprendre(int recherche) override;
    void arreter(int recherche) override;

private:
    struct EnCours {
        EtatPartie depart;
        std::int64_t delaiMs;
        std::int64_t ecouleMs = 0;
        bool suspendue = false;
        Ecouteur ecouteur;
    };

    void tic(int recherche);

    Planificateur planifier_;
    std::map<int, EnCours> enCours_;
    int dernier_ = 0;
};

} // namespace rr
