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

// Les codes de l'ancien moteur (ROUGE, VERT, BLEU, JAUNE, NOIR ; CERCLE, TRIANGLE, CARRE, HEXAGONE, VORTEX), pour
// que l'empreinte ne dépende pas de l'ordre des énumérations du modèle. Vortex : pas de couleur (0xFF).
std::uint8_t code(Couleur c)
{
    switch (c) {
    case Couleur::ROUGE: return 0;
    case Couleur::VERT: return 1;
    case Couleur::BLEU: return 2;
    case Couleur::JAUNE: return 3;
    case Couleur::NOIR: return 4;
    default: return 0xFF;
    }
}

std::uint8_t code(Forme f)
{
    switch (f) {
    case Forme::CERCLE: return 0;
    case Forme::TRIANGLE: return 1;
    case Forme::CARRE: return 2;
    case Forme::HEXAGONE: return 3;
    case Forme::VORTEX: return 4;
    default: return 0xFF; // CROIX, LUNE : sur aucune face
    }
}

} // namespace

bool Face::aMur(int x, int y, Directions d) const
{
    return (murs[static_cast<std::size_t>(y * TAILLE + x)] & (1u << static_cast<unsigned>(d))) != 0;
}

std::uint64_t empreinteFaces(std::span<const Face> faces)
{
    Fnv1a f;
    for (const Face& face : faces) {
        f.texte(face.id);
        f.octet(code(face.marque));
        f.octet(octet(static_cast<int>(face.editions.size())));
        for (const Edition e : face.editions)
            f.octet(static_cast<std::uint8_t>(e));
        for (const std::uint8_t m : face.murs)
            f.octet(m);
        f.octet(octet(static_cast<int>(face.cibles.size())));
        for (const CiblePlacee& c : face.cibles) {
            f.octet(code(c.cible.getForme()));
            f.octet(code(c.cible.getCouleur()));
            f.octet(octet(c.x));
            f.octet(octet(c.y));
        }
        if (face.diagonales.empty())
            continue; // faces sans diagonale (toutes celles de 1999) : même empreinte que l'ancien moteur
        f.octet(octet(static_cast<int>(face.diagonales.size())));
        for (const DiagonaleFace& d : face.diagonales) {
            f.octet(octet(d.x));
            f.octet(octet(d.y));
            f.octet(static_cast<std::uint8_t>(d.diagonale.pente));
            f.octet(code(d.diagonale.couleur));
        }
    }
    return f.h;
}

} // namespace rr::donnees
