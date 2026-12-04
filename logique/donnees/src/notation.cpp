#include <rr/donnees/notation.hpp>

#include <rr/donnees/assembleur.hpp>
#include <rr/donnees/face.hpp>

#include <algorithm>
#include <cassert>
#include <charconv>
#include <vector>

namespace rr::donnees {

namespace {

constexpr std::array<char, 5> LETTRE_PION{'R', 'V', 'B', 'J', 'N'}; // ordre de COULEURS_PIONS

char lettre(Couleur c)
{
    for (std::size_t i = 0; i < COULEURS_PIONS.size(); ++i)
        if (COULEURS_PIONS[i] == c)
            return LETTRE_PION[i];
    return '?';
}

std::string nomForme(Forme f)
{
    switch (f) {
    case Forme::CERCLE: return "cercle";
    case Forme::TRIANGLE: return "triangle";
    case Forme::CARRE: return "carre";
    case Forme::HEXAGONE: return "hexagone";
    case Forme::VORTEX: return "vortex";
    case Forme::CROIX: return "croix";
    case Forme::LUNE: return "lune";
    }
    return "?";
}

std::vector<std::string_view> decouper(std::string_view texte, std::string_view separateur)
{
    std::vector<std::string_view> morceaux;
    std::size_t debut = 0;
    while (true) {
        const auto fin = texte.find(separateur, debut);
        morceaux.push_back(texte.substr(debut, fin == std::string_view::npos ? std::string_view::npos : fin - debut));
        if (fin == std::string_view::npos)
            return morceaux;
        debut = fin + separateur.size();
    }
}

std::optional<int> entier(std::string_view texte)
{
    int n = 0;
    const auto [fin, erreur] = std::from_chars(texte.data(), texte.data() + texte.size(), n);
    if (texte.empty() || erreur != std::errc{} || fin != texte.data() + texte.size())
        return std::nullopt;
    return n;
}

ErreurDonnees echec(CodeErreur code, std::string detail)
{
    return ErreurDonnees{code, std::move(detail)};
}

bool estNomDeFace(std::string_view nom)
{
    return nom.size() == 2 && nom[0] >= '1' && nom[0] <= '4' && nom[1] >= 'A' && nom[1] <= 'D';
}

} // namespace

std::string ecrireNotation(const Position& p)
{
    std::string texte = p.edition == Edition::E1999 ? "1999 |" : "2013 |";
    for (const std::string& face : p.faces)
        texte += " " + face;
    texte += " |";
    for (std::size_t i = 0; i < p.pions.size() && i < LETTRE_PION.size(); ++i)
        texte += std::string{" "} + LETTRE_PION[i] + ":" + std::to_string(p.pions[i].x) + "," +
                 std::to_string(p.pions[i].y);
    texte += " | cible:";
    if (p.cible.couleur != Couleur::MULTICOLORE)
        texte += std::string{lettre(p.cible.couleur)} + "-";
    return texte + nomForme(p.cible.forme);
}

std::variant<Position, ErreurDonnees> lireNotation(std::string_view texte)
{
    const auto parties = decouper(texte, " | ");
    if (parties.size() != 4)
        return echec(CodeErreur::SYNTAXE, "4 parties attendues, séparées par « | », trouvé " +
                                              std::to_string(parties.size()) + " parties");

    Edition edition{};
    if (parties[0] == "1999")
        edition = Edition::E1999;
    else if (parties[0] == "2013")
        edition = Edition::E2013;
    else
        return echec(CodeErreur::VALEUR_INCONNUE, "édition inconnue : « " + std::string{parties[0]} + " »");

    const auto faces = decouper(parties[1], " ");
    if (faces.size() != 4)
        return echec(CodeErreur::SYNTAXE, "4 faces attendues");
    std::array<std::string, 4> nomsFaces;
    for (std::size_t i = 0; i < 4; ++i) {
        if (!estNomDeFace(faces[i]))
            return echec(CodeErreur::VALEUR_INCONNUE, "face inconnue : « " + std::string{faces[i]} + " »");
        nomsFaces[i] = std::string{faces[i]};
    }

    const auto pions = decouper(parties[2], " ");
    const auto attendus = static_cast<std::size_t>(Regles::pourEdition(edition).nbPions);
    if (pions.size() != attendus)
        return echec(CodeErreur::VALEUR_INCONNUE, "pions : " + std::to_string(pions.size()) + " au lieu de " +
                                                      std::to_string(attendus) + " pour cette édition");
    std::vector<Coordonnees> cases;
    for (std::size_t i = 0; i < pions.size(); ++i) {
        const auto r = pions[i];
        const std::string lettre(1, LETTRE_PION[i]);
        const auto virgule = r.find(',');
        if (r.size() < 5 || r[0] != LETTRE_PION[i] || r[1] != ':' || virgule == std::string_view::npos)
            return echec(CodeErreur::SYNTAXE, "pion " + lettre + " attendu sous la forme " + lettre + ":x,y");
        const auto x = entier(r.substr(2, virgule - 2));
        const auto y = entier(r.substr(virgule + 1));
        if (!x || !y)
            return echec(CodeErreur::SYNTAXE, "pion " + lettre + " : coordonnées illisibles");
        if (!Plateaux::estDansPlateau(*x, *y))
            return echec(CodeErreur::HORS_PLATEAU, "pion " + lettre + " hors de 0 à 15");
        cases.push_back(Coordonnees{*x, *y});
    }

    constexpr std::string_view PREFIXE = "cible:";
    if (!parties[3].starts_with(PREFIXE))
        return echec(CodeErreur::SYNTAXE, "cible attendue sous la forme cible:B-triangle ou cible:vortex");
    const auto nom = parties[3].substr(PREFIXE.size());
    if (nom == "vortex")
        return Position{edition, nomsFaces, cases, Symbole{Couleur::MULTICOLORE, Forme::VORTEX}};
    std::optional<Couleur> couleur;
    for (std::size_t i = 0; i < 4; ++i) // pas de cible noire
        if (nom.size() > 2 && nom[0] == LETTRE_PION[i] && nom[1] == '-')
            couleur = COULEURS_PIONS[i];
    for (const Forme f : {Forme::CERCLE, Forme::TRIANGLE, Forme::CARRE, Forme::HEXAGONE})
        if (couleur && nom.substr(2) == nomForme(f))
            return Position{edition, nomsFaces, cases, Symbole{*couleur, f}};
    return echec(CodeErreur::VALEUR_INCONNUE, "cible inconnue : « " + std::string{nom} + " »");
}

std::variant<PositionPosee, ErreurDonnees> poser(const Position& position)
{
    std::array<Face, 4> faces;
    for (std::size_t i = 0; i < 4; ++i) {
        const auto& livrees = facesLivrees();
        const auto f = std::ranges::find(livrees, position.faces[i], &Face::id);
        if (f == livrees.end() || !sertEn(*f, position.edition))
            return echec(CodeErreur::VALEUR_INCONNUE, "face « " + position.faces[i] + " » absente de cette édition");
        faces[i] = *f;
    }
    if (auto erreur = erreurAssemblage(faces))
        return std::move(*erreur);
    Plateaux plateau = assembler(faces);

    const auto cibles = plateau.getCibles();
    const auto cible = std::ranges::find_if(cibles, [&](const CiblePlacee& c) {
        return c.cible.memeSymbole(Cible(position.cible.couleur, position.cible.forme));
    });
    if (cible == cibles.end())
        return echec(CodeErreur::VALEUR_INCONNUE, "cible absente de ce plateau");
    const CiblePlacee laCible = *cible;
    return PositionPosee{Regles::pourEdition(position.edition), position.faces, std::move(plateau), position.pions,
                         laCible};
}

Plateaux plateauDeDepart(const PositionPosee& position)
{
    Plateaux plateau = position.plateau;
    for (std::size_t i = 0; i < position.pions.size() && i < COULEURS_PIONS.size(); ++i) {
        [[maybe_unused]] const bool pose =
            plateau.placerPion(position.pions[i].x, position.pions[i].y, Pion(COULEURS_PIONS[i]));
        assert(pose);
    }
    return plateau;
}

} // namespace rr::donnees
