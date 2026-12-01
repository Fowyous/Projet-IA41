#pragma once
// Bruitages de la partie (décisions 25 et 27) : un son naît de chaque événement, sans que les écrans s'en occupent.
// Cette classe décide quel son jouer à chaque changement d'état ; la lecture elle-même (Qt Multimedia) est donnée
// par l'application, ce qui garde les tests silencieux.
//
// Sons : « annonce » (une annonce arrive ou baisse), « demonstration » (fin du sablier), « coup » (un robot part),
// « echec » (le démonstrateur échoue, ou personne ne réussit), « reussite » (manche gagnée), « fin » (fin de partie).
// Un seul son par changement : la fin d'une manche l'emporte sur le dernier coup.

#include <QList>
#include <QObject>
#include <QString>

#include <functional>

class ModelePartie;

class Bruitages : public QObject {
    Q_OBJECT

public:
    using Lecteur = std::function<void(const QString& son)>;
    Bruitages(ModelePartie& partie, Lecteur jouer, QObject* parent = nullptr);

private:
    struct Instantane {
        QString phase;
        int demonstrateur = -1;
        int coups = 0;
        QList<int> annonces; // l'annonce de chaque joueur, 0 sans annonce
    };
    Instantane lire() const;
    void observer();

    ModelePartie& partie_;
    Lecteur jouer_;
    Instantane avant_;
};
