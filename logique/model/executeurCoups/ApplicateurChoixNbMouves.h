#ifndef APPLICATEURCHOIXNBMOUVES_H
#define APPLICATEURCHOIXNBMOUVES_H

#include "ApplicateurCoup.h"

class ApplicateurChoixNbMouves : public ApplicateurCoup{
    public:

    void appliquer(Coup& coup, Jeux& jeux) override;
};

#endif
