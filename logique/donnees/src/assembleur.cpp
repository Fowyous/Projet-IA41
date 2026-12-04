#include <rr/donnees/assembleur.hpp>

#include <algorithm>
#include <cassert>
#include <utility>

namespace rr::donnees {

namespace {

constexpr std::array<std::pair<int, int>, 4> DECALAGE{{{0, 0}, {8, 0}, {8, 8}, {0, 8}}};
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

std::pair<int, int> placer(int x, int y, int place)
{
    const auto [tx, ty] = tourner(x, y, place);
    const auto [dx, dy] = DECALAGE[static_cast<std::size_t>(place)];
    return {tx + dx, ty + dy};
}

std::string texteCase(int x, int y)
{
    return "(" + std::to_string(x) + "," + std::to_string(y) + ")";
}

// Premier mur de la face sans son vis-à-vis dans la face, s'il y en a un.
std::optional<std::string> murSansVisAVis(const Face& f)
{
    constexpr std::array<std::pair<int, int>, 4> PAS{{{0, -1}, {1, 0}, {0, 1}, {-1, 0}}};
    for (int y = 0; y < Face::TAILLE; ++y)
        for (int x = 0; x < Face::TAILLE; ++x)
            for (const Directions d : TOUTES_LES_DIRECTIONS) {
                const int vx = x + PAS[static_cast<std::size_t>(d)].first;
                const int vy = y + PAS[static_cast<std::size_t>(d)].second;
                if (!f.aMur(x, y, d) || vx < 0 || vy < 0 || vx >= Face::TAILLE || vy >= Face::TAILLE)
                    continue;
                if (!f.aMur(vx, vy, opposee(d)))
                    return "face " + f.id + " : mur " + LETTRE[static_cast<std::size_t>(d)] + " de " +
                           texteCase(x, y) + " sans son vis-à-vis";
            }
    return std::nullopt;
}

// Appelle surDisposition(noms, faces) pour chaque disposition, dans l'ordre de dispositions(), jusqu'à ce qu'il
// rende true.
template <class F>
void parcourir(const Quarts& quarts, F&& surDisposition)
{
    // Hypothèse : autant de faces dans chaque quart (vrai pour les deux éditions) ; à généraliser sinon.
    const std::size_t n = quarts[0].size();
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
            if (surDisposition(noms, faces))
                return;
        }
    } while (std::next_permutation(ordre.begin(), ordre.end()));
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

Plateaux assembler(const std::array<Face, 4>& faces)
{
    assert(!erreurAssemblage(faces).has_value());
    Plateaux plateau;
    for (int place = 0; place < 4; ++place) {
        const Face& f = faces[static_cast<std::size_t>(place)];
        for (int y = 0; y < Face::TAILLE; ++y)
            for (int x = 0; x < Face::TAILLE; ++x)
                for (const Directions d : TOUTES_LES_DIRECTIONS)
                    if (f.aMur(x, y, d)) {
                        const auto [px, py] = placer(x, y, place);
                        plateau.ajouterMur(px, py, tourner(d, place));
                    }
        for (const DiagonaleFace& d : f.diagonales) {
            const bool bascule = place % 2 == 1; // un quart de tour change « / » en « \ » et inversement
            const Pente pente = !bascule ? d.diagonale.pente
                                : d.diagonale.pente == Pente::MONTANTE ? Pente::DESCENDANTE
                                                                       : Pente::MONTANTE;
            const auto [px, py] = placer(d.x, d.y, place);
            plateau.ajouterDiagonale(px, py, Diagonale{pente, d.diagonale.couleur});
        }
        for (const CiblePlacee& c : f.cibles) {
            const auto [px, py] = placer(c.x, c.y, place);
            plateau.placerCible(px, py, c.cible);
        }
    }
    return plateau;
}

bool sertEn(const Face& face, Edition edition)
{
    // Une face sert en 2013 si elle y est marquée, ou si elle sert en 1999 (les faces A et B servent aux deux).
    const auto marquee = [&](Edition e) { return std::ranges::find(face.editions, e) != face.editions.end(); };
    return marquee(edition) || (edition == Edition::E2013 && marquee(Edition::E1999));
}

Quarts quartsDe(Edition edition)
{
    Quarts quarts;
    for (const Face& f : facesLivrees())
        if (sertEn(f, edition))
            quarts[static_cast<std::size_t>(f.id[0] - '1')].push_back(f);
    return quarts;
}

std::vector<Disposition> dispositions(const Quarts& quarts)
{
    std::vector<Disposition> liste;
    parcourir(quarts, [&](const std::array<std::string, 4>& noms, const std::array<Face, 4>& faces) {
        liste.push_back(Disposition{noms, assembler(faces)});
        return false;
    });
    return liste;
}

std::optional<Disposition> reconnaitre(const Plateaux& plateau)
{
    // Assemblage à la volée plutôt qu'une table des 6 144 plateaux gardée en mémoire (plusieurs dizaines de Mo).
    std::optional<Disposition> trouvee;
    parcourir(quartsDe(Edition::E2013), [&](const std::array<std::string, 4>& noms, const std::array<Face, 4>& faces) {
        Plateaux candidat = assembler(faces);
        for (int y = 0; y < Plateaux::TAILLE; ++y)
            for (int x = 0; x < Plateaux::TAILLE; ++x) {
                const Case& a = candidat.getCase(x, y);
                const Case& b = plateau.getCase(x, y);
                if (a.getMurs() != b.getMurs() || a.getDiagonale() != b.getDiagonale())
                    return false;
            }
        trouvee = Disposition{noms, std::move(candidat)};
        return true;
    }); // 1999 incluse : ses faces A et B sont parmi celles de 2013
    return trouvee;
}

} // namespace rr::donnees
