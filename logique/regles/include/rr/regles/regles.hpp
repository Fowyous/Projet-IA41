#pragma once
// Options de règle du mouvement et de la démonstration, avec les valeurs de chaque édition
// (docs/logique/recherche-regles-officielles.md, décision B4). Le départage des égalités d'annonce est une
// règle du déroulement de la partie : il vit dans la couche partie.

#include <rr/regles/edition.hpp>

namespace rr::regles {

struct Regles {
    Edition edition;
    int nbPions;              // 4 en 1999, 5 en 2013 (le noir)
    bool ricochetObligatoire; // le pion de la cible change au moins une fois de direction (livrets 1999 et 2013)
    bool rebondAutorise;      // repartir à l'opposé juste après : interdit en 1999 (« à droite ou à gauche »), permis en 2013
    bool coupsExacts;         // 2013 : exactement le nombre annoncé ; 1999 : égal ou inférieur

    static constexpr Regles pourEdition(Edition e)
    {
        if (e == Edition::E1999)
            return Regles{Edition::E1999, 4, true, false, false};
        return Regles{Edition::E2013, 5, true, true, true};
    }

    friend constexpr bool operator==(const Regles&, const Regles&) = default;
};

} // namespace rr::regles
