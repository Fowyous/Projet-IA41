#pragma once
// Port Solveur : demander une solution à l'IA (décisions 7 et 32), et suivre sa recherche (tranche 2).

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "ports/types.hpp"

namespace rr {

struct Solution {
    std::vector<Coup> coups;
    bool optimale = false;                     // déclarée par le solveur
};

// Une profondeur explorée ; terminee : finie sans solution.
struct Marche {
    int profondeur;
    std::int64_t explorees;
    bool terminee;
    bool operator==(const Marche&) const = default;
};

// Instantané cumulé de la recherche.
struct Progres {
    std::int64_t explorees = 0;
    std::vector<Marche> marches;
};

struct FinRecherche {
    std::optional<Solution> solution;          // nullopt : pas de solution trouvée
    std::vector<Marche> marches;
    std::int64_t dureeMs = 0;
    std::string solveur;                       // nom affiché du solveur
};

struct Ecouteur {
    std::function<void(const Progres&)> progres;
    std::function<void(const FinRecherche&)> fin;
};

// Exécute une action après un délai (QTimer dans l'application, à la main dans les tests).
using Planificateur = std::function<void(std::int64_t delaiMs, std::function<void()> action)>;

class PortSolveur {
public:
    virtual ~PortSolveur() = default;

    // nullopt : pas de solution connue.
    using Rappel = std::function<void(std::optional<Solution>)>;

    // Le rappel peut être appelé plus tard (vrai solveur, asynchrone) ou tout de suite (faux solveur).
    virtual void resoudre(const EtatPartie& depart, Rappel rappel) = 0;

    // Recherche suivie : progrès, puis une seule fin. Renvoie un identifiant > 0. niveau : celui d'une IA
    // adversaire, ou nullopt sans handicap (Atelier). Les rappels arrivent toujours APRÈS le retour de chercher.
    virtual int chercher(const EtatPartie& depart, std::optional<NiveauIA> niveau, Ecouteur ecouteur) = 0;
    virtual void suspendre(int recherche) = 0;
    virtual void reprendre(int recherche) = 0;
    virtual void arreter(int recherche) = 0;   // plus aucun rappel ensuite ; sans effet si inconnue
};

} // namespace rr
