#ifndef PLATEAUX_H
#define PLATEAUX_H

#include "Case.h"
#include <array>
#include <vector>

struct Destination {
    Directions direction;
    int x;
    int y;
    friend bool operator==(const Destination&, const Destination&) = default;
};

/**
 * @brief Un morceau en ligne droite du trajet d'un pion, de (departX, departY) à (arriveeX, arriveeY).
 * Un déplacement sans barrière diagonale a un seul segment ; chaque déviation en ajoute un (édition 2013).
 */
struct Segment {
    int departX;
    int departY;
    int arriveeX;
    int arriveeY;
    Directions direction;
    friend bool operator==(const Segment&, const Segment&) = default;
};

// Une cible et la case qui la porte.
struct CiblePlacee {
    int x;
    int y;
    Cible cible;
    friend bool operator==(const CiblePlacee&, const CiblePlacee&) = default;
};

class Plateaux {
public:
    static constexpr int TAILLE = 16;

    // Le bord du plateau et le bloc central sont fermés par des murs dès la construction (livrets : les 4 cases du
    // centre portent le socle des cibles, aucun pion n'y entre).
    Plateaux();

    // (0, 0) est en haut à gauche. Une coordonnée hors grille lève std::out_of_range.
    const Case& getCase(int x, int y) const;

    static bool estDansPlateau(int x, int y) { return x >= 0 && x < TAILLE && y >= 0 && y < TAILLE; }
    // Les 4 cases centrales (7,7), (8,7), (7,8), (8,8).
    static bool estBlocCentral(int x, int y) { return (x == 7 || x == 8) && (y == 7 || y == 8); }

    // Entre deux cases, un seul appel suffit pour bloquer le passage dans les deux sens.
    void ajouterMur(int x, int y, Directions direction);
    void placerCible(int x, int y, Cible cible);
    void retirerCible(int x, int y);
    // Barrière diagonale (édition 2013). Les murs ne sont pas touchés.
    void ajouterDiagonale(int x, int y, Diagonale diagonale);

    // Les cibles du plateau, ligne par ligne de haut en bas, puis de gauche à droite.
    std::vector<CiblePlacee> getCibles() const;

    // Un seul pion par couleur et par case. Renvoie false si le placement est impossible : case occupée, couleur
    // déjà posée, bloc central, ou case à barrière diagonale (aucun pion ne peut s'y arrêter, livret 2013).
    bool placerPion(int x, int y, Pion pion);
    // Retire le pion de cette couleur ; false s'il n'est pas sur le plateau.
    bool retirerPion(Couleur couleur);
    const Case* trouverPion(Couleur couleur) const;
    // Les pions posés, dans l'ordre de COULEURS_PIONS.
    std::vector<Pion> getPions() const;

    // Le pion traverse les cibles et s'arrête sur la dernière case libre avant un mur ou un pion.
    // Une barrière diagonale d'une autre couleur le dévie d'un quart de tour ; celle de sa couleur se traverse.
    // Renvoie false (et ne bouge rien) si le pion est absent ou si le coup est nul : déjà bloqué, ou il finirait sur
    // une case à barrière, ou son trajet tournerait en rond entre des barrières.
    // A implementer seulement par l'executeur de coups.
    bool deplacer(Pion pion, Directions direction);

    /**
     * @brief Le trajet du pion s'il partait dans cette direction, sans rien déplacer : ses segments en ligne
     * droite (un seul sans barrière diagonale). Vide si le coup est nul (voir deplacer).
     */
    std::vector<Segment> trajet(const Pion& pion, Directions direction) const;

    /**
     * @brief Calcule les destinations possibles pour un pion placé en (x, y).
     * Le plateau n'est pas modifié : il s'agit d'une simulation pour anticiper les coups.
     * La position (x, y) peut être hypothétique, il n'est pas nécessaire qu'un pion s'y trouve.
     * Pour chaque direction, le pion glisse jusqu'à un mur ou un autre pion.
     * Une direction n'est pas renvoyée si le pion ne peut pas bouger dans cette direction.
     *
     * @param x Position x de départ simulée
     * @param y Position y de départ simulée
     * @return std::vector<Destination> Les destinations possibles, chacune avec la direction
     * du déplacement et la case d'arrivée (x, y).
     */
    std::vector<Destination> destinationsPossibles(int x, int y) const;

    /**
     * @brief Comme destinationsPossibles(x, y), pour un pion précis : il quitte sa case réelle le temps de la
     * simulation, donc il ne s'y bloque pas (sinon, simulé en (0, 0) avec sa vraie case en (5, 0), il
     * s'arrêterait en (4, 0) contre lui-même). Les barrières diagonales le dévient selon sa couleur.
     */
    std::vector<Destination> destinationsPossibles(const Pion& pion, int x, int y) const;

    // Mêmes murs, cibles, barrières et pions.
    friend bool operator==(const Plateaux&, const Plateaux&) = default;

private:
    // Glissade depuis (x, y) ; la case ignoree n'est pas un obstacle (case de départ réelle du pion simulé).
    // couleur : celle du pion, pour les barrières (vide : sans couleur connue, toute barrière dévie).
    // surSegment est appelé pour chaque segment. Rend false si le coup est nul.
    template <class SurSegment>
    bool glisser(int x, int y, Directions direction, const Case* ignoree, std::optional<Couleur> couleur,
                 SurSegment&& surSegment) const;

    std::vector<Destination> destinationsDepuis(int x, int y, const Case* ignoree,
                                                std::optional<Couleur> couleur) const;

    Case& caseEn(int x, int y) { return cases.at(static_cast<std::size_t>(y)).at(static_cast<std::size_t>(x)); }

    std::array<std::array<Case, TAILLE>, TAILLE> cases;  // cases[y][x]
};

#endif
