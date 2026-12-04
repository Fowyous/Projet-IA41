#pragma once
// Notation d'une position (format de l'ancien projet), une seule écriture possible :
// « 1999 | 1A 2B 3A 4B | R:4,1 V:12,3 B:0,15 J:9,9 | cible:B-triangle » ; vortex : « cible:vortex ».
// Faces dans l'ordre des places (la rotation s'en déduit), pions dans l'ordre de COULEURS_PIONS, le noir en
// dernier en 2013. C'est la « référence » d'une position dans l'Atelier : elle contient tout le plateau.

#include <rr/donnees/erreur.hpp>

#include "Plateaux.h"
#include "Regles.h"

#include <array>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace rr::donnees {

struct Coordonnees {
    int x;
    int y;
    friend bool operator==(const Coordonnees&, const Coordonnees&) = default;
};

// Un symbole de cible, sans sa case : celle-ci se lit sur le plateau assemblé. Vortex : MULTICOLORE, VORTEX.
struct Symbole {
    ::Couleur couleur;
    ::Forme forme;
    friend bool operator==(const Symbole&, const Symbole&) = default;
};

// Ce qu'il faut pour poser un tour. pions[i] est la case du pion COULEURS_PIONS[i]. La notation ne vérifie ni que
// les faces s'assemblent, ni que les pions sont sur des cases permises : voir poser() et validerPosition().
struct Position {
    ::Edition edition;
    std::array<std::string, 4> faces;
    std::vector<Coordonnees> pions;
    Symbole cible;
    friend bool operator==(const Position&, const Position&) = default;
};

std::string ecrireNotation(const Position& position);
std::variant<Position, ErreurDonnees> lireNotation(std::string_view texte);

// Une position posée : plateau assemblé avec les faces livrées (sans pion), cible retrouvée sur ce plateau.
// Les pions restent à part tant que la position n'est pas validée : plateauDeDepart() les pose.
struct PositionPosee {
    ::Regles regles;
    std::array<std::string, 4> faces;
    ::Plateaux plateau;
    std::vector<Coordonnees> pions; // ordre de COULEURS_PIONS
    ::CiblePlacee cible;
    friend bool operator==(const PositionPosee&, const PositionPosee&) = default;
};

// Erreur si une face est inconnue ou n'appartient pas à l'édition, si les faces ne s'assemblent pas, ou si le
// symbole de la cible n'est pas sur ce plateau. Les cases des pions sont jugées par validerPosition().
std::variant<PositionPosee, ErreurDonnees> poser(const Position& position);

// Le plateau de la position, pions posés, prêt pour Jeux::setPlateau.
// Précondition : validerPosition(position) est vide (vérifié par assert en Debug).
::Plateaux plateauDeDepart(const PositionPosee& position);

} // namespace rr::donnees
