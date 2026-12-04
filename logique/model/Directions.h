#ifndef DIRECTIONS_H
#define DIRECTIONS_H

#include <array>

enum Directions {
    NORD,
    EST,
    SUD,
    OUEST
};

inline constexpr std::array<Directions, 4> TOUTES_LES_DIRECTIONS = {NORD, EST, SUD, OUEST};

constexpr Directions opposee(Directions d) {
    switch (d) {
        case NORD: return SUD;
        case EST: return OUEST;
        case SUD: return NORD;
        case OUEST: return EST;
    }
    return d; // inatteignable : toutes les valeurs sont traitées
}

constexpr bool estVerticale(Directions d) {
    return d == NORD || d == SUD;
}

#endif
