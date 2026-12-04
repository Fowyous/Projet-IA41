#include "ExecuteurCoup.h"
#include "../rules/RegleMouvementsMax.h"
#include "../rules/PassePasParMur.h"
#include "../rules/RegleAnnonceUnique.h"
#include "../rules/RegleAnnonceDansLesLimites.h"
#include "../rules/RegleBonnePhase.h"
#include "../rules/RegleCouleurDuPion.h"
#include "../rules/RegleEnPause.h"
#include "../rules/RegleFinDePartie.h"
#include "../rules/RegleJoueurInscrit.h"
#include "../rules/RegleJoueurQuiDemontre.h"
#include "../rules/RegleRebond.h"
#include "../Jeux.h"
#include "ApplicateurChoixChemin.h"
#include "ApplicateurChoixNbMouves.h"
#include "../Type.h"

#include <stdexcept>

ExecuteurCoup::ExecuteurCoup(){
    installer();
}

ExecuteurCoup::~ExecuteurCoup() = default;

void ExecuteurCoup::installer(){
    ruleEngine = RuleEngine();
    // D'abord ce qui interdit tout coup (fin, pause, joueur étranger, mauvaise phase), puis les règles des
    // annonces, puis celles du chemin. Les trois règles d'origine gardent leur ordre relatif.
    ruleEngine.addRule(new RegleFinDePartie());//les new vont etre detruit par le ruleengine a la fin.
    ruleEngine.addRule(new RegleEnPause());
    ruleEngine.addRule(new RegleJoueurInscrit());
    ruleEngine.addRule(new RegleBonnePhase());
    ruleEngine.addRule(new RegleAnnonceDansLesLimites());
    ruleEngine.addRule(new RegleJoueurQuiDemontre());
    ruleEngine.addRule(new RegleCouleurDuPion());
    ruleEngine.addRule(new RegleMouvementsMax());
    ruleEngine.addRule(new PassePasParMur());
    ruleEngine.addRule(new RegleRebond());
    ruleEngine.addRule(new RegleAnnonceUnique());

    applicateurs.clear();
    applicateurs.emplace(Type::choixNombreMouves, std::make_unique<ApplicateurChoixNbMouves>());
    applicateurs.emplace(Type::choixRoute, std::make_unique<ApplicateurChoixChemin>());
}

ExecuteurCoup& ExecuteurCoup::operator=(const ExecuteurCoup& o){
    if (this != &o) {
        installer(); // un exécuteur n'a pas d'état propre : ses règles et applicateurs sont toujours les mêmes
    }
    return *this;
}

ExecuteurCoup::ExecuteurCoup(const ExecuteurCoup&) : ExecuteurCoup(){
}


ResultatVerification ExecuteurCoup::executer(Coup& coup, Jeux& jeux){
    // Les échéances passées d'abord (fin du sablier…) : le coup est jugé sur l'état réel de la partie.
    jeux.avancerEtatTour();
    ResultatVerification resultat = ruleEngine.validate(jeux, coup);
    if (!resultat.valide){
        return resultat; // avant : le message était affiché, puis le coup était appliqué quand même
    }

    auto iterateur = applicateurs.find(coup.getType());
    if(iterateur == applicateurs.end()){
        throw std::logic_error("pas d'applicateurs pour ce type de mouve");
    }
    iterateur->second->appliquer(coup, jeux);
    return resultat;
}
