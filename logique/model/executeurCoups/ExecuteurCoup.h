#ifndef EXECUTEURCOUP_H
#define EXECUTEURCOUP_H

#include "../Type.h"
#include "ApplicateurCoup.h"
#include "../rules/RuleEngine.h"
#include <map>
#include <memory>

class ExecuteurCoup{
    private:
    RuleEngine ruleEngine;
    // unique_ptr : les applicateurs sont libérés une seule fois, même après une copie ou une affectation.
    std::map<Type, std::unique_ptr<ApplicateurCoup>> applicateurs;

    // Les règles et les applicateurs du jeu ; un seul endroit, pour que le constructeur et operator= aient les
    // mêmes (operator= oubliait RegleAnnonceUnique).
    void installer();

    public:
    ExecuteurCoup();
    ~ExecuteurCoup();
    ExecuteurCoup(const ExecuteurCoup& o);
    ExecuteurCoup& operator=(const ExecuteurCoup& o);

    /**
     * @brief Valide le coup avec le RuleEngine, puis l'applique seulement s'il est valide.
     * Un coup refusé ne change rien à la partie.
     *
     * @return ResultatVerification la règle violée s'il y en a une.
     */
    ResultatVerification executer(Coup& coup, Jeux& jeux);


};

#endif
