#ifndef APPLICATEURCHOIXCHEMIN_H
#define APPLICATEURCHOIXCHEMIN_H

#include "ApplicateurCoup.h"

class ApplicateurChoixChemin  : public ApplicateurCoup{
    public:
    /**
     * @brief On applique le chemin choisi au plateau.
     * 
     */
    void appliquer(Coup& coup, Jeux& jeux) override;
};

#endif
