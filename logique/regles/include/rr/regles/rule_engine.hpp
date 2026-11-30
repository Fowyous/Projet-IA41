#pragma once
// Moteur de règles, architecture de l'équipe (src/model/rules) : chaque règle dit si elle s'applique à un coup,
// puis s'il la respecte. Corrigé : une règle rend un code de verdict (et non un pointeur affiché), le moteur
// détient ses règles par unique_ptr (ni fuite ni double libération), et il ne joue jamais un coup : il dit
// seulement s'il est refusé ; c'est l'appelant (vérification, démonstration) qui joue un coup accepté.

#include <rr/regles/coup.hpp>
#include <rr/regles/etat.hpp>
#include <rr/regles/plateau.hpp>
#include <rr/regles/regles.hpp>
#include <rr/regles/verdict.hpp>

#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

namespace rr::regles {

// Ce qu'une règle sait d'un coup : la position avant le coup, les règles de la partie et le coup précédent
// (avec la direction de son arrivée). Vit le temps d'un appel à refus().
struct ContexteCoup {
    const Plateau& plateau;
    const Etat& etat;
    const Regles& regles;
    std::optional<Coup> dernierCoup;
    Coup coup;
};

class Rule {
public:
    virtual ~Rule() = default;
    // La règle concerne-t-elle ce coup ? (sinon on ne peut ni la valider ni la réfuter)
    virtual bool estApplicable(const ContexteCoup& contexte) const = 0;
    // Le coup respecte-t-il la règle ? (appelé seulement si elle est applicable)
    virtual bool valide(const ContexteCoup& contexte) const = 0;
    // Le code rendu quand le coup ne la respecte pas.
    virtual CodeVerdict code() const = 0;
};

class RuleEngine {
public:
    RuleEngine() = default;
    RuleEngine(RuleEngine&&) noexcept = default;
    RuleEngine& operator=(RuleEngine&&) noexcept = default;
    RuleEngine(const RuleEngine&) = delete;
    RuleEngine& operator=(const RuleEngine&) = delete;

    // Les règles d'un coup du jeu : coup nul (successeur de PassePasParMur), puis rebond interdit.
    static RuleEngine standard();

    void ajouter(std::unique_ptr<Rule> regle);
    std::size_t nombreDeRegles() const { return regles_.size(); }

    // Le code de la première règle applicable non respectée, dans l'ordre d'ajout ; rien si le coup est accepté.
    std::optional<CodeVerdict> refus(const ContexteCoup& contexte) const;

private:
    std::vector<std::unique_ptr<Rule>> regles_;
};

} // namespace rr::regles
