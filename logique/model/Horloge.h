#ifndef HORLOGE_H
#define HORLOGE_H

#include <chrono>
#include <functional>
#include <optional>

/**
 * @brief Le temps d'une partie, en millisecondes. La source est remplaçable : l'horloge du système en jeu, une
 * horloge réglée à la main dans les tests (on vérifie le sablier sans attendre 60 s). Pendant une pause, le temps
 * de la partie s'arrête : aucune échéance (sablier, démonstration) n'avance.
 */
class Horloge {
public:
    using Source = std::function<std::chrono::milliseconds()>;

    explicit Horloge(Source source = sourceSysteme());

    // Le temps de la partie : celui de la source, moins les pauses.
    std::chrono::milliseconds maintenant() const;

    void mettreEnPause();
    void reprendre();
    bool estEnPause() const { return debutPause.has_value(); }

    // std::chrono::steady_clock, qui ne recule jamais.
    static Source sourceSysteme();

private:
    Source source;
    std::chrono::milliseconds dureePauses{0};
    std::optional<std::chrono::milliseconds> debutPause;
};

#endif
