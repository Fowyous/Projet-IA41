#include <rr/donnees/face.hpp>

#include <string_view>

namespace rr::donnees {

namespace {

// FNV-1a 64 bits, comme l'ancien moteur : un texte est suivi d'un octet nul.
struct Fnv1a {
    std::uint64_t h = 14695981039346656037ull;
    void octet(std::uint8_t o)
    {
        h ^= o;
        h *= 1099511628211ull;
    }
    void texte(std::string_view s)
    {
        for (const char c : s)
            octet(static_cast<std::uint8_t>(c));
        octet(0);
    }
};

std::uint8_t octet(int v)
{
    return static_cast<std::uint8_t>(v);
}

} // namespace

bool Face::aMur(int x, int y, regles::Directions d) const
{
    return (murs[static_cast<std::size_t>(y * TAILLE + x)] & (1u << static_cast<unsigned>(d))) != 0;
}

std::uint64_t empreinteFaces(std::span<const Face> faces)
{
    Fnv1a f;
    for (const Face& face : faces) {
        f.texte(face.id);
        f.octet(static_cast<std::uint8_t>(face.marque));
        f.octet(octet(static_cast<int>(face.editions.size())));
        for (const regles::Edition e : face.editions)
            f.octet(static_cast<std::uint8_t>(e));
        for (const std::uint8_t m : face.murs)
            f.octet(m);
        f.octet(octet(static_cast<int>(face.cibles.size())));
        for (const regles::Cible& c : face.cibles) {
            f.octet(static_cast<std::uint8_t>(c.forme()));
            f.octet(c.couleur() ? static_cast<std::uint8_t>(*c.couleur()) : std::uint8_t{0xFF});
            f.octet(octet(c.position().x()));
            f.octet(octet(c.position().y()));
        }
        if (face.diagonales.empty())
            continue; // faces sans diagonale (toutes celles de 1999) : même empreinte que l'ancien moteur
        f.octet(octet(static_cast<int>(face.diagonales.size())));
        for (const DiagonaleFace& d : face.diagonales) {
            f.octet(octet(d.position.x()));
            f.octet(octet(d.position.y()));
            f.octet(static_cast<std::uint8_t>(d.diagonale.pente));
            f.octet(static_cast<std::uint8_t>(d.diagonale.couleur));
        }
    }
    return f.h;
}

} // namespace rr::donnees
