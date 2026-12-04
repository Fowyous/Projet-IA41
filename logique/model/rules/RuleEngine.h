#ifndef RULEENGINE_H
#define RULEENGINE_H

#include <memory>
#include <vector>

class Rule;
class Jeux;
class Coup;

class Jeux;// pour eviter les boucles d'includes

/**
 * @brief Résultat de la vérification d'un coup par la liste de règles.
 * 
 */
struct ResultatVerification{
    bool valide;
    const Rule* regleViolee; // premiere regle violee, nullptr si valide
};
class RuleEngine{
    private :
    // unique_ptr : le moteur possède ses règles comme avant, mais une copie du moteur ne peut plus les libérer
    // deux fois (la copie implicite de std::vector<Rule*> partageait les pointeurs).
    std::vector<std::unique_ptr<Rule>> rules;

    public:
    RuleEngine();
    ~RuleEngine();
    RuleEngine(RuleEngine&& o) noexcept;
    RuleEngine& operator=(RuleEngine&& o) noexcept;
    RuleEngine(const RuleEngine&) = delete;
    RuleEngine& operator=(const RuleEngine&) = delete;

    /**
     * @brief Ajoute une règle, vérifiée après celles déjà ajoutées. Le moteur en prend possession.
     */
    void addRule(Rule* rule);
    void addRule(std::unique_ptr<Rule> rule);
    std::size_t nombreDeRegles() const { return rules.size(); }

    /**
     * @brief verifie la validité du coup selon tout les regles existants.
     * Pour chaque regle verifie d'abord son applicabilité, puis sa validité.
     * S'arrête à la première règle applicable qui n'est pas respectée.
     * 
     * @param jeux Le jeux en cours.
     * @param coup Le coup qu'on veut valider.
     */
    ResultatVerification validate(Jeux& jeux, Coup& coup);

};

#endif
