#include <rr/donnees/assembleur.hpp>

#include <algorithm>
#include <cassert>
#include <utility>

namespace rr::donnees {

namespace {

using regles::Case;
using regles::Cible;
using regles::Directions;

constexpr std::array<std::pair<int, int>, 4> DECALAGE{{{0, 0}, {8, 0}, {8, 8}, {0, 8}}};
constexpr Directions DIRECTIONS[] = {Directions::NORD, Directions::EST, Directions::SUD, Directions::OUEST};
constexpr std::array<char, 4> LETTRE{'N', 'E', 'S', 'O'};

// k quarts de tour dans le sens horaire : (x,y) → (7-y, x) à chaque quart.
std::pair<int, int> tourner(int x, int y, int k)
{
    for (int i = 0; i < k; ++i) {
        const int ancienX = x;
        x = Face::TAILLE - 1 - y;
        y = ancienX;
    }
    return {x, y};
}

// NORD, EST, SUD, OUEST sont dans l'ordre horaire : un quart de tour fait passer à la suivante.
Directions tourner(Directions d, int k)
{
    return static_cast<Directions>((static_cast<int>(d) + k) % 4);
}

Case placer(int x, int y, int place)
{
    const auto [tx, ty] = tourner(x, y, place);
    const auto [dx, dy] = DECALAGE[static_cast<std::size_t>(place)];
    return Case{tx + dx, ty + dy};
}

std::string texteCase(int x, int y)
{
    return "(" + std::to_string(x) + "," + std::to_string(y) + ")";
}

// Premier mur de la face sans son vis-à-vis dans la face, s'il y en a un.
std::optional<std::string> murSansVisAVis(const Face& f)
{
    for (int y = 0; y < Face::TAILLE; ++y)
        for (int x = 0; x < Face::TAILLE; ++x)
            for (const Directions d : DIRECTIONS) {
                const auto voisine = Case{x, y}.voisine(d);
                if (!f.aMur(x, y, d) || !voisine || voisine->x() >= Face::TAILLE || voisine->y() >= Face::TAILLE)
                    continue;
                if (!f.aMur(voisine->x(), voisine->y(), regles::opposee(d)))
                    return "face " + f.id + " : mur " + LETTRE[static_cast<std::size_t>(d)] + " de " +
                           texteCase(x, y) + " sans son vis-à-vis";
            }
    return std::nullopt;
}

} // namespace

std::optional<ErreurDonnees> erreurAssemblage(const std::array<Face, 4>& faces)
{
    for (std::size_t i = 0; i < faces.size(); ++i) {
        for (std::size_t j = i + 1; j < faces.size(); ++j)
            if (faces[i].marque == faces[j].marque)
                return ErreurDonnees{CodeErreur::DISPOSITION_INVALIDE,
                                     faces[i].id + " et " + faces[j].id + " ont la même marque"};
        if (auto defaut = murSansVisAVis(faces[i]))
            return ErreurDonnees{CodeErreur::MURS_ASYMETRIQUES, std::move(*defaut)};
    }
    return std::nullopt;
}

regles::Plateau assembler(const std::array<Face, 4>& faces)
{
    assert(!erreurAssemblage(faces).has_value());
    regles::ConstructeurPlateau constructeur;
    for (int place = 0; place < 4; ++place) {
        const Face& f = faces[static_cast<std::size_t>(place)];
        for (int y = 0; y < Face::TAILLE; ++y)
            for (int x = 0; x < Face::TAILLE; ++x)
                for (const Directions d : DIRECTIONS)
                    if (f.aMur(x, y, d))
                        constructeur.ajouterMur(placer(x, y, place), tourner(d, place));
        for (const DiagonaleFace& d : f.diagonales) {
            const bool bascule = place % 2 == 1; // un quart de tour change « / » en « \ » et inversement
            const regles::Pente pente = !bascule                                   ? d.diagonale.pente
                                        : d.diagonale.pente == regles::Pente::MONTANTE ? regles::Pente::DESCENDANTE
                                                                                    : regles::Pente::MONTANTE;
            constructeur.ajouterDiagonale(placer(d.position.x(), d.position.y(), place),
                                          regles::Diagonale{pente, d.diagonale.couleur});
        }
        for (const Cible& c : f.cibles) {
            const Case position = placer(c.position().x(), c.position().y(), place);
            constructeur.ajouterCible(c.estVortex() ? Cible::vortex(position)
                                                    : Cible::coloree(*c.couleur(), c.forme(), position));
        }
    }
    return constructeur.construire();
}

bool sertEn(const Face& face, regles::Edition edition)
{
    // Une face sert en 2013 si elle y est marquée, ou si elle sert en 1999 (les faces A et B servent aux deux).
    const auto marquee = [&](regles::Edition e) { return std::ranges::find(face.editions, e) != face.editions.end(); };
    return marquee(edition) || (edition == regles::Edition::E2013 && marquee(regles::Edition::E1999));
}

Quarts quartsDe(regles::Edition edition)
{
    Quarts quarts;
    for (const Face& f : facesLivrees())
        if (sertEn(f, edition))
            quarts[static_cast<std::size_t>(f.id[0] - '1')].push_back(f);
    return quarts;
}

std::optional<Disposition> reconnaitre(const regles::Plateau& plateau)
{
    static const std::vector<Disposition> toutes = dispositions(quartsDe(regles::Edition::E2013)); // 1999 incluse
    const auto memesMurs = [&](const Disposition& d) {
        for (int i = 0; i < Case::TAILLE * Case::TAILLE; ++i) {
            const Case c = Case::depuisIndex(i);
            if (d.plateau.murs(c) != plateau.murs(c) || d.plateau.diagonale(c) != plateau.diagonale(c))
                return false;
        }
        return true;
    };
    const auto trouvee = std::ranges::find_if(toutes, memesMurs);
    return trouvee == toutes.end() ? std::nullopt : std::optional{*trouvee};
}

std::vector<Disposition> dispositions(const Quarts& quarts)
{
    // Hypothèse : autant de faces dans chaque quart (vrai pour les deux éditions) ; à généraliser sinon.
    const std::size_t n = quarts[0].size();
    std::vector<Disposition> liste;
    std::array<std::size_t, 4> ordre{0, 1, 2, 3};
    do {
        for (std::size_t choix = 0; choix < n * n * n * n; ++choix) {
            std::array<Face, 4> faces;
            std::array<std::string, 4> noms;
            std::size_t reste = choix; // choix écrit en base n : un chiffre par place, la place 0 d'abord
            for (std::size_t place = 0; place < 4; ++place) {
                faces[place] = quarts[ordre[place]][reste % n];
                reste /= n;
                noms[place] = faces[place].id;
            }
            liste.push_back(Disposition{noms, assembler(faces)});
        }
    } while (std::next_permutation(ordre.begin(), ordre.end()));
    return liste;
}

} // namespace rr::donnees
