#include "conformite/kevin_cox.hpp"

#include <charconv>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace conformite {

namespace {

// Pions de Kevin Cox (robot.rs) : 0 noir, 1 rouge, 2 vert, 3 jaune, 4 bleu.
constexpr std::array<Couleur, 5> COULEUR_KC{Couleur::NOIR, Couleur::ROUGE, Couleur::VERT, Couleur::JAUNE, Couleur::BLEU};

[[noreturn]] void echouer(int ligne, const std::string& quoi)
{
    throw std::runtime_error("ligne " + std::to_string(ligne) + " : " + quoi);
}

class Lignes {
public:
    explicit Lignes(std::string_view texte)
    {
        std::size_t debut = 0;
        while (debut < texte.size()) {
            auto fin = texte.find('\n', debut);
            if (fin == std::string_view::npos)
                fin = texte.size();
            auto ligne = texte.substr(debut, fin - debut);
            if (ligne.ends_with('\r'))
                ligne.remove_suffix(1);
            lignes_.push_back(ligne);
            debut = fin + 1;
        }
    }

    bool fini() const { return suivante_ >= lignes_.size(); }
    std::string_view voir() const { return fini() ? std::string_view{} : lignes_[suivante_]; }
    int numero() const { return static_cast<int>(suivante_) + 1; }

    std::string_view prendre()
    {
        if (fini())
            echouer(numero(), "fin du fichier inattendue");
        return lignes_[suivante_++];
    }

private:
    std::vector<std::string_view> lignes_;
    std::size_t suivante_ = 0;
};

std::vector<std::string_view> mots(std::string_view ligne)
{
    std::vector<std::string_view> resultat;
    std::size_t i = 0;
    while (i < ligne.size()) {
        while (i < ligne.size() && ligne[i] == ' ')
            ++i;
        const auto debut = i;
        while (i < ligne.size() && ligne[i] != ' ')
            ++i;
        if (i > debut)
            resultat.push_back(ligne.substr(debut, i - debut));
    }
    return resultat;
}

int entier(std::string_view mot, int ligne)
{
    int n = 0;
    const auto [fin, erreur] = std::from_chars(mot.data(), mot.data() + mot.size(), n);
    if (mot.empty() || erreur != std::errc{} || fin != mot.data() + mot.size())
        echouer(ligne, "nombre attendu, trouvé « " + std::string{mot} + " »");
    return n;
}

Coordonnees caseDe(std::string_view x, std::string_view y, int ligne)
{
    const int cx = entier(x, ligne);
    const int cy = entier(y, ligne);
    if (!Plateaux::estDansPlateau(cx, cy))
        echouer(ligne, "case hors de 0 à 15");
    return Coordonnees{cx, cy};
}

std::size_t index(int x, int y)
{
    return static_cast<std::size_t>(y * Plateaux::TAILLE + x);
}

void attendre(Lignes& lignes, std::string_view attendue)
{
    const int n = lignes.numero();
    if (lignes.prendre() != attendue)
        echouer(n, "« " + std::string{attendue} + " » attendue");
}

// Pose le mur de la case (x,y) et son vis-à-vis. Seuls NORD et OUEST sont lus : la voisine existe si x, y > 0.
void poser(std::array<std::uint8_t, 256>& murs, int x, int y, Directions d)
{
    murs[index(x, y)] |= static_cast<std::uint8_t>(1u << static_cast<unsigned>(d));
    const int vx = d == OUEST ? x - 1 : x;
    const int vy = d == NORD ? y - 1 : y;
    if (vx >= 0 && vy >= 0)
        murs[index(vx, vy)] |= static_cast<std::uint8_t>(1u << static_cast<unsigned>(opposee(d)));
}

bool aMur(const std::array<std::uint8_t, 256>& murs, int x, int y, Directions d)
{
    return (murs[index(x, y)] & (1u << static_cast<unsigned>(d))) != 0;
}

// Notre ordre : rouge, vert, bleu, jaune, puis noir s'il n'est pas garé dans le bloc central.
std::vector<Coordonnees> notreOrdre(const std::array<Coordonnees, 5>& k)
{
    std::vector<Coordonnees> pions{k[1], k[2], k[4], k[3]};
    if (!Plateaux::estBlocCentral(k[0].x, k[0].y))
        pions.push_back(k[0]);
    return pions;
}

} // namespace

PartieKevinCox lirePartieKevinCox(std::string_view texte)
{
    Lignes lignes{texte};

    attendre(lignes, "board 16 16");
    std::array<std::uint8_t, 256> murs{};
    for (int y = 0; y < Plateaux::TAILLE; ++y) {
        const int n = lignes.numero();
        const auto lettres = mots(lignes.prendre());
        if (lettres.size() != static_cast<std::size_t>(Plateaux::TAILLE))
            echouer(n, "16 cases attendues");
        for (int x = 0; x < Plateaux::TAILLE; ++x) {
            const auto l = lettres[static_cast<std::size_t>(x)];
            const bool b = l == "B" || l == "b";
            const bool nord = b || l == "N" || l == "n";
            const bool ouest = b || l == "W" || l == "w";
            if (!nord && !ouest && l != "C" && l != "c")
                echouer(n, "case inconnue « " + std::string{l} + " »");
            if (nord)
                poser(murs, x, y, NORD);
            if (ouest)
                poser(murs, x, y, OUEST);
        }
    }

    std::vector<rr::donnees::DiagonaleFace> diagonales;
    if (lignes.voir().starts_with("mirrors ")) {
        const int n = lignes.numero();
        const auto m = mots(lignes.prendre());
        if (m.size() != 2)
            echouer(n, "« mirrors k » attendu");
        const int nombre = entier(m[1], n);
        for (int i = 0; i < nombre; ++i) {
            const int nb = lignes.numero();
            const auto b = mots(lignes.prendre());
            if (b.size() != 4)
                echouer(nb, "« x y / c » attendu");
            const Coordonnees c = caseDe(b[0], b[1], nb);
            const int pion = entier(b[3], nb);
            if ((b[2] != "/" && b[2] != "\\") || pion < 0 || pion > 4)
                echouer(nb, "barrière inconnue");
            const auto pente = b[2] == "/" ? Pente::MONTANTE : Pente::DESCENDANTE;
            diagonales.push_back({c.x, c.y, Diagonale{pente, COULEUR_KC[static_cast<std::size_t>(pion)]}});
        }
    }

    attendre(lignes, "robots 5");
    std::array<Coordonnees, 5> kc{};
    for (auto& c : kc) {
        const int n = lignes.numero();
        const auto xy = mots(lignes.prendre());
        if (xy.size() != 2)
            echouer(n, "« x y » attendu");
        c = caseDe(xy[0], xy[1], n);
    }

    const int nCible = lignes.numero();
    const auto cible = mots(lignes.prendre());
    if (cible.size() != 5 || cible[0] != "target" || cible[1] != "0")
        echouer(nCible, "« target 0 x y r » attendu");
    const Coordonnees caseCible = caseDe(cible[2], cible[3], nCible);
    const int r = entier(cible[4], nCible);
    if (r < -1 || r > 4)
        echouer(nCible, "pion inconnu");
    const std::optional<Couleur> pionCible = r < 0 ? std::nullopt : std::optional{COULEUR_KC[static_cast<std::size_t>(r)]};

    PartieKevinCox partie{murs, notreOrdre(kc), caseCible, pionCible, {}, {}, diagonales};
    Plateaux plateau = plateauKevinCox(partie);

    while (!lignes.fini() && lignes.voir().empty())
        lignes.prendre();
    if (!lignes.fini()) {
        const int nSol = lignes.numero();
        const auto entete = mots(lignes.prendre());
        if (entete.size() != 2 || entete[0] != "solution")
            echouer(nSol, "« solution n » attendu");
        const int nombre = entier(entete[1], nSol);
        for (int i = 0; i < nombre; ++i) {
            const int n = lignes.numero();
            const auto m = mots(lignes.prendre());
            if (m.size() != 4 || m[0] != "move")
                echouer(n, "« move r x y » attendu");
            const int pion = entier(m[1], n);
            const Coordonnees arrivee = caseDe(m[2], m[3], n);
            if (pion < 0 || pion > 4)
                echouer(n, "pion inconnu");
            if (pion == 0 && Plateaux::estBlocCentral(kc[0].x, kc[0].y))
                echouer(n, "le pion noir est garé dans le bloc central");
            const Couleur couleur = COULEUR_KC[static_cast<std::size_t>(pion)];
            // la direction est celle que nos règles font finir sur la case donnée
            std::optional<Directions> d;
            for (const Directions essai : TOUTES_LES_DIRECTIONS) {
                const auto trajet = plateau.trajet(Pion(couleur), essai);
                if (!trajet.empty() && trajet.back().arriveeX == arrivee.x && trajet.back().arriveeY == arrivee.y) {
                    d = essai;
                    break;
                }
            }
            if (!d)
                echouer(n, "solution, coup " + std::to_string(i + 1) + " : aucune direction n'y mène");
            plateau.deplacer(Pion(couleur), *d);
            partie.solution.push_back(Mouvement{couleur, *d});
            partie.arrivees.push_back(arrivee);
        }
    }
    return partie;
}

Plateaux avecPions(Plateaux plateau, const PartieKevinCox& partie)
{
    for (std::size_t i = 0; i < partie.pions.size(); ++i)
        if (!plateau.placerPion(partie.pions[i].x, partie.pions[i].y, Pion(COULEURS_PIONS[i])))
            throw std::runtime_error("pion impossible à poser en (" + std::to_string(partie.pions[i].x) + "," +
                                     std::to_string(partie.pions[i].y) + ")");
    return plateau;
}

Plateaux plateauKevinCox(const PartieKevinCox& partie)
{
    Plateaux plateau;
    for (int y = 0; y < Plateaux::TAILLE; ++y)
        for (int x = 0; x < Plateaux::TAILLE; ++x)
            for (const Directions d : TOUTES_LES_DIRECTIONS)
                if (aMur(partie.murs, x, y, d))
                    plateau.ajouterMur(x, y, d);
    for (const rr::donnees::DiagonaleFace& d : partie.diagonales)
        plateau.ajouterDiagonale(d.x, d.y, d.diagonale);
    return avecPions(std::move(plateau), partie);
}

std::vector<std::pair<Coordonnees, Directions>> differencesDeMurs(const Plateaux& a, const Plateaux& b)
{
    std::vector<std::pair<Coordonnees, Directions>> differences;
    for (int y = 0; y < Plateaux::TAILLE; ++y)
        for (int x = 0; x < Plateaux::TAILLE; ++x)
            for (const Directions d : {EST, SUD})
                if (a.getCase(x, y).aMur(d) != b.getCase(x, y).aMur(d))
                    differences.emplace_back(Coordonnees{x, y}, d);
    return differences;
}

std::string lirePosition(std::string_view relatif)
{
    const std::string chemin = std::string{RR_DOSSIER_POSITIONS} + "/" + std::string{relatif};
    std::ifstream f{chemin, std::ios::binary};
    if (!f)
        throw std::runtime_error("fichier de position introuvable : " + chemin);
    std::ostringstream contenu;
    contenu << f.rdbuf();
    return contenu.str();
}

Regles reglesKevinCox()
{
    Regles r = Regles::pourEdition(Edition::E2013);
    r.ricochetObligatoire = false;
    r.rebondAutorise = true;
    r.coupsExacts = false;
    return r;
}

std::vector<Mouvement> coupsBgg(const std::string& texte)
{
    std::vector<Mouvement> coups;
    std::istringstream lignes{texte};
    std::string ligne;
    while (std::getline(lignes, ligne)) {
        if (!ligne.empty() && ligne.back() == '\r')
            ligne.pop_back();
        if (ligne.empty() || ligne[0] == '#')
            continue;
        std::istringstream mots{ligne};
        std::string couleur;
        std::string direction;
        mots >> couleur >> direction;
        const Couleur c = couleur == "rouge" ? Couleur::ROUGE
                          : couleur == "vert" ? Couleur::VERT
                          : couleur == "bleu" ? Couleur::BLEU
                          : couleur == "jaune" ? Couleur::JAUNE
                                              : throw std::runtime_error("couleur inconnue : " + ligne);
        const Directions d = direction == "N"   ? NORD
                             : direction == "E" ? EST
                             : direction == "S" ? SUD
                             : direction == "O" ? OUEST
                                                : throw std::runtime_error("direction inconnue : " + ligne);
        coups.push_back({c, d});
    }
    return coups;
}

} // namespace conformite
