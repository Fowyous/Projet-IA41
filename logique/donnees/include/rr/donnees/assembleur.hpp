#pragma once
// Assemblage de 4 faces en un plateau 16 × 16. Places dans le sens horaire : 0 haut gauche, 1 haut droite,
// 2 bas droite, 3 bas gauche ; la face de la place k tourne de k quarts de tour (sens horaire), si bien que
// son coin central (7,7) arrive au centre ; une diagonale tourne avec elle et change de sens à chaque quart.
// Le bord et le bloc central sont ajoutés par ConstructeurPlateau::construire().

#include <rr/donnees/face.hpp>
#include <rr/regles/edition.hpp>
#include <rr/regles/plateau.hpp>

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace rr::donnees {

enum class CodeErreur : std::uint8_t {
    DISPOSITION_INVALIDE, // deux faces de même marque
    MURS_ASYMETRIQUES,    // un mur d'une face sans son vis-à-vis
};

struct ErreurDonnees {
    CodeErreur code;
    std::string detail; // où et quoi, par exemple « 1A et 4A ont la même marque »
};

// Contrôle de frontière : ce qui empêche d'assembler ces 4 faces, ou rien si elles sont assemblables.
std::optional<ErreurDonnees> erreurAssemblage(const std::array<Face, 4>& faces);

// Précondition : erreurAssemblage(faces) est vide (vérifié par assert en Debug).
regles::Plateau assembler(const std::array<Face, 4>& faces);

// Les faces d'une édition, par quart : quarts[i] = les faces du quart i+1 (A, B en 1999 ; A à D en 2013).
using Quarts = std::array<std::vector<Face>, 4>;
Quarts quartsDe(regles::Edition edition);

struct Disposition {
    std::array<std::string, 4> faces; // noms des faces, dans l'ordre des places
    regles::Plateau plateau;
};

// Toutes les dispositions : 4! façons de placer les quarts × n^4 choix de faces (384 en 1999, 6 144 en 2013).
// Ordre fixe : permutations, puis choix, la face de la place 0 changeant la première.
// Précondition : des faces assemblables (c'est le cas des faces livrées, contrôlé par les tests).
std::vector<Disposition> dispositions(const Quarts& quarts);

} // namespace rr::donnees
