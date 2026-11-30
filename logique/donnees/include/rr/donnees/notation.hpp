#pragma once
// Notation d'une position (décision B9, format de l'ancien projet), une seule écriture possible :
// « 1999 | 1A 2B 3A 4B | R:4,1 V:12,3 B:0,15 J:9,9 | cible:B-triangle » ; vortex : « cible:vortex ».
// Faces dans l'ordre des places (la rotation s'en déduit), pions dans l'ordre des couleurs, le noir en dernier
// en 2013. C'est la « référence » d'une position dans l'Atelier : elle contient tout le plateau.

#include <rr/donnees/erreur.hpp>
#include <rr/regles/cible.hpp>
#include <rr/regles/etat.hpp>
#include <rr/regles/plateau.hpp>
#include <rr/regles/regles.hpp>

#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <variant>

namespace rr::donnees {

// Un symbole de cible, sans sa case : celle-ci se lit sur le plateau assemblé.
struct Symbole {
    std::optional<regles::Couleur> couleur; // vide : vortex
    regles::Forme forme;
    friend bool operator==(const Symbole&, const Symbole&) = default;
};

// Ce qu'il faut pour poser une manche. La notation ne vérifie ni que les faces s'assemblent, ni que les pions
// sont sur des cases permises : voir poser() et validerPosition().
struct Position {
    regles::Edition edition;
    std::array<std::string, 4> faces;
    regles::Etat pions;
    Symbole cible;
    friend bool operator==(const Position&, const Position&) = default;
};

std::string ecrireNotation(const Position& position);
std::variant<Position, ErreurDonnees> lireNotation(std::string_view texte);

// Une position posée : plateau assemblé avec les faces livrées, cible retrouvée sur ce plateau.
struct PositionPosee {
    regles::Regles regles;
    std::array<std::string, 4> faces;
    regles::Plateau plateau;
    regles::Etat pions;
    regles::Cible cible;
    friend bool operator==(const PositionPosee&, const PositionPosee&) = default;
};

// Erreur si une face est inconnue ou n'appartient pas à l'édition, si les faces ne s'assemblent pas, ou si le
// symbole de la cible n'est pas sur ce plateau. Les cases des pions sont jugées par validerPosition().
std::variant<PositionPosee, ErreurDonnees> poser(const Position& position);

} // namespace rr::donnees
