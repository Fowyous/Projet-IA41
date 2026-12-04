#pragma once
// Tirage d'une position (Atelier, nouvelle partie) avec l'aléa portable du modèle (Alea) : une même graine donne la
// même position avec tous les compilateurs (g++, MinGW, MSVC).

#include <rr/donnees/notation.hpp>

#include "Alea.h"

namespace rr::donnees {

// Tirages dans un ordre fixe : ordre des quarts sur les places (mélange), puis la face de chaque quart parmi celles
// de l'édition, puis les pions dans l'ordre des couleurs sur des cases libres (hors bloc central et barrières ;
// en 2013, aussi hors des cibles, livret 2013), puis la cible parmi les 17 du plateau.
PositionPosee tirerPosition(::Edition edition, ::Alea& alea);

// La position (notation) d'une position posée.
Position versPosition(const PositionPosee& posee);

} // namespace rr::donnees
