// Reconnaître un plateau d'après ses murs et ses barrières : retrouver ses faces (référence de l'Atelier) et ses
// cibles, pour un plateau qui ne les porte pas (celui du frontend n'a que ses murs et ses diagonales).
#include <doctest/doctest.h>

#include <rr/donnees/assembleur.hpp>

#include <algorithm>
#include <set>
#include <string>

using namespace rr::donnees;
namespace {

// Le même plateau, sans ses cibles : seulement les murs et les barrières.
Plateaux sansCibles(const Plateaux& p)
{
    Plateaux r;
    for (int y = 0; y < Plateaux::TAILLE; ++y)
        for (int x = 0; x < Plateaux::TAILLE; ++x) {
            const Case& ici = p.getCase(x, y);
            for (const Directions d : TOUTES_LES_DIRECTIONS)
                if (ici.aMur(d))
                    r.ajouterMur(x, y, d);
            if (const auto diag = ici.getDiagonale())
                r.ajouterDiagonale(x, y, *diag);
        }
    return r;
}

std::string signature(const Plateaux& p)
{
    std::string s;
    for (int y = 0; y < Plateaux::TAILLE; ++y)
        for (int x = 0; x < Plateaux::TAILLE; ++x) {
            const Case& c = p.getCase(x, y);
            s += static_cast<char>(c.getMurs());
            const auto d = c.getDiagonale();
            s += d ? static_cast<char>(1 + static_cast<int>(d->pente) * 8 + static_cast<int>(d->couleur)) : '\0';
        }
    return s;
}

} // namespace

TEST_CASE("les 6 144 dispositions ont toutes des murs et barrières différents : un plateau se reconnaît")
{
    std::set<std::string> signatures;
    for (const Disposition& d : dispositions(quartsDe(Edition::E2013)))
        signatures.insert(signature(d.plateau));
    CHECK(signatures.size() == 6144);
}

TEST_CASE("reconnaitre retrouve les faces et les cibles d'un plateau donné sans ses cibles")
{
    for (const auto& faces : {std::array<std::string, 4>{"1A", "2B", "3A", "4B"},
                              std::array<std::string, 4>{"3D", "1D", "4D", "2D"},
                              std::array<std::string, 4>{"4B", "3C", "2A", "1D"}}) {
        std::array<Face, 4> f;
        for (std::size_t i = 0; i < 4; ++i)
            f[i] = *std::ranges::find(facesLivrees(), faces[i], &Face::id);
        const Plateaux complet = assembler(f);
        const auto trouvee = reconnaitre(sansCibles(complet));
        REQUIRE(trouvee.has_value());
        CHECK(trouvee->faces == faces);
        CHECK(trouvee->plateau == complet);
    }
}

TEST_CASE("un plateau qui n'est fait d'aucune de nos faces n'est pas reconnu")
{
    Plateaux p;
    p.ajouterMur(3, 3, EST);
    CHECK_FALSE(reconnaitre(p).has_value());
    CHECK_FALSE(reconnaitre(Plateaux()).has_value());
}
