#pragma once
// Types du déroulement d'une partie (C++ pur, sans Qt).

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "ports/types.hpp"

namespace rr {

enum class Phase { Reflexion, Sablier, Demonstration, Resultat, FinDePartie };
enum class Prereglage { Classique, Rapide };

struct Reglages {
    std::vector<std::string> joueurs;          // prénoms, 1 à 8
    Prereglage chrono = Prereglage::Classique;
    int ciblesPourGagner = 0;                  // 0 : jusqu'à épuisement de la pile
    // Vide, ou un élément par joueur : nullopt pour un humain, sinon le niveau de l'IA (décision 35).
    std::vector<std::optional<NiveauIA>> niveauxIA;
    Edition edition = Edition::E1999;
};

struct Annonce {
    int joueur;
    int coups;
    std::int64_t instantMs;                    // instant de l'appui sur le buzzer
    bool operator==(const Annonce&) const = default;
};

struct EtatManche {
    Phase phase = Phase::Reflexion;
    int numero = 0;                            // 1 à la première manche ; 0 hors partie
    std::vector<Annonce> annonces;             // une par joueur au plus, triées (coups, instant)
    std::optional<std::int64_t> echeanceMs;    // fin de la phase en cours si elle est limitée
    std::optional<int> demonstrateur;
    int coupsJoues = 0;                        // pendant la démonstration
    std::optional<int> gagnant;                // en Resultat ou FinDePartie
    std::vector<int> ciblesGagnees;            // une entrée par joueur
    bool enPause = false;
    bool operator==(const EtatManche&) const = default;
};

enum class RefusAnnonce { Aucun, PhaseInterdite, JoueurInconnu, NombreInvalide, PlusHaute };

using Horloge = std::function<std::int64_t()>; // millisecondes, monotone
Horloge horlogeSysteme();                      // std::chrono::steady_clock

} // namespace rr
