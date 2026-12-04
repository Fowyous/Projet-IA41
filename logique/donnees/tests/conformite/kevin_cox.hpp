#pragma once
// Support de test (conformité) : lecture des positions publiées par Kevin Cox (ricochetrobots, Apache-2.0,
// tests/positions/kevincox/NOTICE.md) et comparaison de murs entre deux plateaux. Porté de l'ancien moteur ;
// hors de la bibliothèque livrée, car seuls les tests s'en servent.
//
// Format (format.rs, commit 750b615) : « board 16 16 », 16 lignes de lettres (B = murs N et O, N, W = ouest,
// C = rien), « mirrors k » facultatif suivi de k lignes « x y / c » ou « x y \ c » (c = pion qui passe, 0 à 4),
// « robots 5 » puis 5 lignes « x y » dans l'ordre noir, rouge, vert, jaune, bleu, « target 0 x y r » (r = -1 :
// tous), puis éventuellement « solution n » et n lignes « move r x y » (case d'arrivée). La direction d'un coup
// est celle des 4 dont le trajet, joué selon NOS règles, finit sur la case donnée : si nos règles s'écartent des
// siennes, la lecture échoue.

#include <rr/donnees/face.hpp>
#include <rr/donnees/notation.hpp>

#include "Coup.h"
#include "Plateaux.h"
#include "Regles.h"

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace conformite {

using rr::donnees::Coordonnees;

struct PartieKevinCox {
    std::array<std::uint8_t, 256> murs{};             // index y*16+x ; N=1, E=2, S=4, O=8, des deux côtés
    std::vector<Coordonnees> pions;                   // ordre de COULEURS_PIONS ; noir garé dans le bloc central → 4
    Coordonnees cible;
    std::optional<Couleur> pionCible;                 // vide : n'importe quel pion (vortex)
    std::vector<Mouvement> solution;                  // vide si le fichier n'en donne pas
    std::vector<Coordonnees> arrivees;                // case d'arrivée de chaque coup, telle que le fichier la donne
    std::vector<rr::donnees::DiagonaleFace> diagonales; // en cases du plateau
};

// Lève std::runtime_error (avec la ligne) si le texte est invalide ou si une arrivée n'est atteignable par aucune
// direction selon nos règles.
PartieKevinCox lirePartieKevinCox(std::string_view texte);

// Notre plateau avec les murs, les barrières et les pions de la partie (sans cibles : Kevin Cox ne donne que la case
// visée).
Plateaux plateauKevinCox(const PartieKevinCox& partie);

// Ce plateau avec les pions de la partie (par exemple une de nos dispositions).
Plateaux avecPions(Plateaux plateau, const PartieKevinCox& partie);

// Murs présents sur un seul des deux plateaux, nommés une fois par la face EST ou SUD de leur case,
// dans l'ordre des cases (ligne par ligne), EST avant SUD.
std::vector<std::pair<Coordonnees, Directions>> differencesDeMurs(const Plateaux& a, const Plateaux& b);

// Contenu d'un fichier de tests/positions/.
std::string lirePosition(std::string_view relatif);

// Règles de Kevin Cox : ses solutions n'imposent pas le ricochet (simple.txt : 1 coup) et permettent le rebond ;
// au plus le nombre de coups (il compte des solutions optimales).
Regles reglesKevinCox();

// Lit bgg/24-coups.txt : « couleur direction » par ligne (N, E, S, O), « # » = commentaire.
std::vector<Mouvement> coupsBgg(const std::string& texte);

} // namespace conformite
