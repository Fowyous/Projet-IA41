#include "conformite/kevin_cox.hpp"

#include <rr/regles/deplacement.hpp>

#include <charconv>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace conformite {

namespace {

using rr::regles::Case;
using rr::regles::Couleur;
using rr::regles::Directions;

constexpr Directions DIRECTIONS[] = {Directions::NORD, Directions::EST, Directions::SUD, Directions::OUEST};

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

Case caseDe(std::string_view x, std::string_view y, int ligne)
{
    const int cx = entier(x, ligne);
    const int cy = entier(y, ligne);
    if (!Case::estValide(cx, cy))
        echouer(ligne, "case hors de 0 à 15");
    return Case{cx, cy};
}

void attendre(Lignes& lignes, std::string_view attendue)
{
    const int n = lignes.numero();
    if (lignes.prendre() != attendue)
        echouer(n, "« " + std::string{attendue} + " » attendue");
}

void poser(std::array<std::uint8_t, 256>& murs, Case c, Directions d)
{
    murs[static_cast<std::size_t>(c.index())] |= static_cast<std::uint8_t>(1u << static_cast<unsigned>(d));
    if (const auto v = c.voisine(d))
        murs[static_cast<std::size_t>(v->index())] |=
            static_cast<std::uint8_t>(1u << static_cast<unsigned>(rr::regles::opposee(d)));
}

bool aMur(const std::array<std::uint8_t, 256>& murs, Case c, Directions d)
{
    return (murs[static_cast<std::size_t>(c.index())] & (1u << static_cast<unsigned>(d))) != 0;
}

// Notre ordre : rouge, vert, bleu, jaune, puis noir s'il n'est pas garé dans le bloc central.
rr::regles::Etat notreOrdre(const std::array<Case, 5>& k)
{
    std::vector<Case> pions{k[1], k[2], k[4], k[3]};
    if (!rr::regles::Plateau::estBlocCentral(k[0]))
        pions.push_back(k[0]);
    return rr::regles::Etat{pions};
}

} // namespace

PartieKevinCox lirePartieKevinCox(std::string_view texte)
{
    Lignes lignes{texte};

    attendre(lignes, "board 16 16");
    std::array<std::uint8_t, 256> murs{};
    for (int y = 0; y < Case::TAILLE; ++y) {
        const int n = lignes.numero();
        const auto lettres = mots(lignes.prendre());
        if (lettres.size() != static_cast<std::size_t>(Case::TAILLE))
            echouer(n, "16 cases attendues");
        for (int x = 0; x < Case::TAILLE; ++x) {
            const auto l = lettres[static_cast<std::size_t>(x)];
            const bool b = l == "B" || l == "b";
            const bool nord = b || l == "N" || l == "n";
            const bool ouest = b || l == "W" || l == "w";
            if (!nord && !ouest && l != "C" && l != "c")
                echouer(n, "case inconnue « " + std::string{l} + " »");
            if (nord)
                poser(murs, Case{x, y}, Directions::NORD);
            if (ouest)
                poser(murs, Case{x, y}, Directions::OUEST);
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
            const Case c = caseDe(b[0], b[1], nb);
            const int pion = entier(b[3], nb);
            if ((b[2] != "/" && b[2] != "\\") || pion < 0 || pion > 4)
                echouer(nb, "barrière inconnue");
            const auto pente = b[2] == "/" ? rr::regles::Pente::MONTANTE : rr::regles::Pente::DESCENDANTE;
            diagonales.push_back({c, rr::regles::Diagonale{pente, COULEUR_KC[static_cast<std::size_t>(pion)]}});
        }
    }

    attendre(lignes, "robots 5");
    std::array<Case, 5> kc{Case{0, 0}, Case{0, 0}, Case{0, 0}, Case{0, 0}, Case{0, 0}};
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
    const Case caseCible = caseDe(cible[2], cible[3], nCible);
    const int r = entier(cible[4], nCible);
    if (r < -1 || r > 4)
        echouer(nCible, "pion inconnu");
    const std::optional<Couleur> pionCible = r < 0 ? std::nullopt : std::optional{COULEUR_KC[static_cast<std::size_t>(r)]};

    PartieKevinCox partie{murs, notreOrdre(kc), caseCible, pionCible, {}, {}, diagonales};
    const rr::regles::Plateau plateau = plateauKevinCox(partie);

    while (!lignes.fini() && lignes.voir().empty())
        lignes.prendre();
    if (!lignes.fini()) {
        const int nSol = lignes.numero();
        const auto entete = mots(lignes.prendre());
        if (entete.size() != 2 || entete[0] != "solution")
            echouer(nSol, "« solution n » attendu");
        const int nombre = entier(entete[1], nSol);
        auto positions = kc;
        for (int i = 0; i < nombre; ++i) {
            const int n = lignes.numero();
            const auto m = mots(lignes.prendre());
            if (m.size() != 4 || m[0] != "move")
                echouer(n, "« move r x y » attendu");
            const int pion = entier(m[1], n);
            const Case arrivee = caseDe(m[2], m[3], n);
            if (pion < 0 || pion > 4)
                echouer(n, "pion inconnu");
            if (pion == 0 && rr::regles::Plateau::estBlocCentral(kc[0]))
                echouer(n, "le pion noir est garé dans le bloc central");
            Case& depart = positions[static_cast<std::size_t>(pion)];
            const Couleur couleur = COULEUR_KC[static_cast<std::size_t>(pion)];
            // la direction est celle que nos règles font finir sur la case donnée
            std::optional<Directions> d;
            const rr::regles::Etat etat = notreOrdre(positions);
            for (const Directions essai : DIRECTIONS)
                if (arrivee != depart && rr::regles::arrivee(plateau, etat, couleur, essai) == arrivee) {
                    d = essai;
                    break;
                }
            if (!d)
                echouer(n, "solution, coup " + std::to_string(i + 1) + " : aucune direction n'y mène");
            partie.solution.push_back(rr::regles::Coup{couleur, *d});
            partie.arrivees.push_back(arrivee);
            depart = arrivee;
        }
    }
    return partie;
}

rr::regles::Plateau plateauKevinCox(const PartieKevinCox& partie)
{
    rr::regles::ConstructeurPlateau constructeur;
    for (int i = 0; i < Case::TAILLE * Case::TAILLE; ++i) {
        const Case c = Case::depuisIndex(i);
        for (const Directions d : DIRECTIONS)
            if (aMur(partie.murs, c, d))
                constructeur.ajouterMur(c, d);
    }
    for (const rr::donnees::DiagonaleFace& d : partie.diagonales)
        constructeur.ajouterDiagonale(d.position, d.diagonale);
    return constructeur.construire();
}

std::vector<std::pair<Case, Directions>> differencesDeMurs(const rr::regles::Plateau& a, const rr::regles::Plateau& b)
{
    std::vector<std::pair<Case, Directions>> differences;
    for (int i = 0; i < Case::TAILLE * Case::TAILLE; ++i) {
        const Case c = Case::depuisIndex(i);
        for (const Directions d : {Directions::EST, Directions::SUD})
            if (a.aMur(c, d) != b.aMur(c, d))
                differences.emplace_back(c, d);
    }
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

rr::regles::Regles reglesKevinCox()
{
    rr::regles::Regles r = rr::regles::Regles::pourEdition(rr::regles::Edition::E2013);
    r.ricochetObligatoire = false;
    r.rebondAutorise = true;
    r.coupsExacts = false;
    return r;
}

std::vector<rr::regles::Coup> coupsBgg(const std::string& texte)
{
    std::vector<rr::regles::Coup> coups;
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
        const Directions d = direction == "N"   ? Directions::NORD
                             : direction == "E" ? Directions::EST
                             : direction == "S" ? Directions::SUD
                             : direction == "O" ? Directions::OUEST
                                                : throw std::runtime_error("direction inconnue : " + ligne);
        coups.push_back({c, d});
    }
    return coups;
}

} // namespace conformite
