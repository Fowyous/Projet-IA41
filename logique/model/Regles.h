#ifndef REGLES_H
#define REGLES_H

#include <chrono>
#include <optional>

// Les deux éditions jouables : 1999 (Hans im Glück, 4 robots) et 2013 (ABACUSSPIELE, 5 robots et barrières
// diagonales). Sources : docs/logique/recherche-regles-officielles.md.
enum class Edition { E1999, E2013 };

/**
 * @brief Les options de règle de chaque édition.
 */
struct Regles {
    Edition edition;
    int nbPions;              // 4 en 1999, 5 en 2013 (le noir)
    bool ricochetObligatoire; // le pion de la cible change au moins une fois de direction (livrets 1999 et 2013)
    bool rebondAutorise;      // repartir à l'opposé juste après : interdit en 1999, permis en 2013
    bool coupsExacts;         // 2013 : exactement le nombre annoncé ; 1999 : égal ou inférieur
    bool departageParJetons;  // égalité d'annonces : 1999, le moins de jetons d'abord ; 2013, l'ordre des annonces

    static constexpr Regles pourEdition(Edition e) {
        if (e == Edition::E1999) {
            return Regles{Edition::E1999, 4, true, false, false, true};
        }
        return Regles{Edition::E2013, 5, true, true, true, false};
    }

    friend bool operator==(const Regles&, const Regles&) = default;
};

/**
 * @brief Les durées d'un tour. Une durée absente veut dire « pas de limite ».
 */
struct ReglagesChrono {
    std::optional<std::chrono::milliseconds> plafondReflexion;   // réflexion trop longue : personne n'a réussi
    std::optional<std::chrono::milliseconds> sablierAutomatique; // réflexion sans annonce : le sablier part seul
    std::chrono::milliseconds sablier;                           // après la première annonce (livrets : environ 1 min)
    std::optional<std::chrono::milliseconds> demonstration;      // temps maximal d'une démonstration
    std::optional<std::chrono::milliseconds> tourSuivant;        // résultat : tour suivant de lui-même ; vide : on attend

    // Réflexion libre, sablier automatique après 5 min, sablier de 60 s, démonstration libre.
    static ReglagesChrono classique() {
        using namespace std::chrono_literals;
        return ReglagesChrono{std::nullopt, std::chrono::milliseconds{5min}, std::chrono::milliseconds{60s},
                              std::nullopt, std::nullopt};
    }
    // Plafond de réflexion de 3 min, sablier de 30 s, démonstration de 60 s au plus.
    static ReglagesChrono rapide() {
        using namespace std::chrono_literals;
        return ReglagesChrono{std::chrono::milliseconds{3min}, std::nullopt, std::chrono::milliseconds{30s},
                              std::chrono::milliseconds{60s}, std::nullopt};
    }

    friend bool operator==(const ReglagesChrono&, const ReglagesChrono&) = default;
};

#endif
