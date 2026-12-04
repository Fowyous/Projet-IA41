#include "RuleEngine.h"
#include "Rule.h"

// Définis ici, où Rule est complète : unique_ptr<Rule> doit voir son destructeur.
RuleEngine::RuleEngine() = default;
RuleEngine::~RuleEngine() = default;
RuleEngine::RuleEngine(RuleEngine&& o) noexcept = default;
RuleEngine& RuleEngine::operator=(RuleEngine&& o) noexcept = default;

void RuleEngine::addRule(Rule* rule){
    rules.emplace_back(rule);
}

void RuleEngine::addRule(std::unique_ptr<Rule> rule){
    rules.push_back(std::move(rule));
}

ResultatVerification RuleEngine::validate(Jeux& jeux, Coup& coup){
    for (const auto& rule : rules){
        Rule& regle = *rule;
        if (!regle.estApplicable(jeux, coup)){ 
            continue;
        }
        if (!regle.validate(jeux, coup)){
            return {false, &regle};
        }
    }
    return {true, nullptr};
}
