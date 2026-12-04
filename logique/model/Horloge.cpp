#include "Horloge.h"

#include <utility>

Horloge::Horloge(Source s) : source(std::move(s)) {}

std::chrono::milliseconds Horloge::maintenant() const {
    return (debutPause ? *debutPause : source()) - dureePauses;
}

void Horloge::mettreEnPause() {
    if (!debutPause) {
        debutPause = source();
    }
}

void Horloge::reprendre() {
    if (debutPause) {
        dureePauses += source() - *debutPause;
        debutPause.reset();
    }
}

Horloge::Source Horloge::sourceSysteme() {
    return [] {
        return std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch());
    };
}
