#pragma once
// Assemblage de 4 faces en un plateau 16 × 16. Places dans le sens horaire : 0 haut gauche, 1 haut droite,
// 2 bas droite, 3 bas gauche ; la face de la place k tourne de k quarts de tour (sens horaire), si bien que
// son coin central (7,7) arrive au centre ; une diagonale tourne avec elle et change de sens à chaque quart.
// Le bord et le bloc central sont ajoutés par ConstructeurPlateau::construire().

#include <rr/donnees/erreur.hpp>
#include <rr/donnees/face.hpp>
#include <rr/regles/edition.hpp>
#include <rr/regles/plateau.hpp>

#include <array>
#include <optional>
#include <string>
#include <vector>

namespace rr::donnees {

// La face sert-elle dans cette édition ? Les faces A et B servent aux deux éditions, C et D seulement en 2013.
bool sertEn(const Face& face, regles::Edition edition);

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

// La disposition (faces et plateau complet, cibles comprises) dont ce plateau a les murs et les barrières ; rien
// s'il n'est fait d'aucune de nos faces. Les cibles du plateau donné sont ignorées. Les 6 144 dispositions ont toutes
// des murs différents (test_reconnaissance.cpp), donc la réponse est unique.
std::optional<Disposition> reconnaitre(const regles::Plateau& plateau);

} // namespace rr::donnees
