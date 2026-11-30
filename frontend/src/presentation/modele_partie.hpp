#pragma once
// Modèle de vue de la partie (couche 2) : prépare pour le QML ce que donnent les ports,
// garde les saisies d'annonces en cours et route le clavier. Il ne contient aucune règle du jeu.

#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include "ports/port_jeu.hpp"
#include "ports/port_solveur.hpp"
#include "presentation/modele_ia.hpp"
#include "presentation/modele_joueurs.hpp"
#include "presentation/modele_robots.hpp"

class ModelePartie : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("fourni par l'application")

    Q_PROPERTY(ModeleRobots* robots READ robots CONSTANT)
    Q_PROPERTY(ModeleJoueurs* joueurs READ joueurs CONSTANT)
    Q_PROPERTY(ModeleIA* ia READ ia CONSTANT)
    Q_PROPERTY(bool demonstrationParIA READ demonstrationParIA NOTIFY etatChanged)
    Q_PROPERTY(QString verdict READ verdict NOTIFY etatChanged)            // décision 20 : « Optimal ✓ » ou « Optimum : N coups »
    Q_PROPERTY(QList<int> murs READ murs CONSTANT)
    Q_PROPERTY(QVariantMap cible READ cible NOTIFY etatChanged)
    Q_PROPERTY(QVariantList cibles READ cibles NOTIFY etatChanged)          // les 17 du plateau ; choisie : celle de la manche
    Q_PROPERTY(QVariantList diagonales READ diagonales NOTIFY etatChanged)  // [{colonne, ligne, lettre, montante}]
    Q_PROPERTY(QString robotSelectionne READ robotSelectionne WRITE setRobotSelectionne NOTIFY robotSelectionneChanged)
    Q_PROPERTY(int nombreCoups READ nombreCoups NOTIFY etatChanged)
    Q_PROPERTY(bool cibleAtteinte READ cibleAtteinte NOTIFY etatChanged)
    Q_PROPERTY(QVariantList solution READ solution NOTIFY solutionChanged)
    Q_PROPERTY(QString phase READ phase NOTIFY etatChanged)
    Q_PROPERTY(int numeroManche READ numeroManche NOTIFY etatChanged)
    Q_PROPERTY(int tempsRestantMs READ tempsRestantMs NOTIFY tempsChanged)
    Q_PROPERTY(bool enPause READ enPause NOTIFY etatChanged)
    Q_PROPERTY(int demonstrateur READ demonstrateur NOTIFY etatChanged)
    Q_PROPERTY(int annonceDemonstrateur READ annonceDemonstrateur NOTIFY etatChanged)
    Q_PROPERTY(int gagnant READ gagnant NOTIFY etatChanged)
    Q_PROPERTY(QVariantList nomenclature READ nomenclature NOTIFY etatChanged)
    Q_PROPERTY(QString message READ message NOTIFY messageChanged)
    Q_PROPERTY(QList<int> saisiesOuvertes READ saisiesOuvertes NOTIFY saisiesChanged) // joueurs en train de taper

public:
    // horlogeAutomatique : un QTimer appelle actualiser() toutes les 100 ms pendant une partie.
    ModelePartie(rr::PortJeu& jeu, rr::PortSolveur& solveur, bool horlogeAutomatique = true, QObject* parent = nullptr);

    ModeleRobots* robots() { return &robots_; }
    ModeleJoueurs* joueurs() { return &joueurs_; }
    ModeleIA* ia() { return &ia_; }
    QVariantList cibles() const;
    QVariantList diagonales() const;
    QString verdict() const;
    bool demonstrationParIA() const { return demoParLIA(); }
    QList<int> murs() const { return murs_; }
    QVariantMap cible() const { return cible_; }        // {colonne, ligne, forme, lettre}
    QString robotSelectionne() const { return selection_; }
    void setRobotSelectionne(const QString& lettre);
    int nombreCoups() const { return enPartie_ ? manche_.coupsJoues : nombreCoups_; }
    bool cibleAtteinte() const { return jeu_.cibleAtteinte(); }
    // [{numero, lettre, direction, depart: {colonne, ligne}, arrivee: {colonne, ligne}}]
    QVariantList solution() const { return solution_; }
    QString phase() const;                               // "reflexion", "sablier", "demonstration", "resultat", "fin", "" hors partie
    int numeroManche() const { return manche_.numero; }
    int tempsRestantMs() const { return tempsRestant_; } // -1 si la phase n'est pas limitée
    bool enPause() const { return manche_.enPause; }
    int demonstrateur() const { return manche_.demonstrateur.value_or(-1); }
    int annonceDemonstrateur() const;
    int gagnant() const { return manche_.gagnant.value_or(-1); }
    QVariantList nomenclature() const { return nomenclature_; } // [{numero, lettre, direction, arrivee: "K3"}]
    QString message() const { return message_; }
    QList<int> saisiesOuvertes() const { return ordreSaisies_; }

    Q_INVOKABLE void deplacer(const QString& direction);  // "N", "E", "S", "O" ; sinon ignoré
    Q_INVOKABLE void demanderSolution();                  // depuis la position de départ de la manche
    Q_INVOKABLE void recommencer();

    Q_INVOKABLE void nouvellePartie(const QStringList& prenoms, const QStringList& touches, const QString& chrono,
                                    int ciblesPourGagner, const QStringList& niveaux = {},
                                    const QString& edition = QStringLiteral("1999"));
    Q_INVOKABLE bool toucheAppuyee(int codeTouche, const QString& texte); // true si la touche est prise
    Q_INVOKABLE void ouvrirSaisie(int joueur);
    Q_INVOKABLE void saisirChiffre(int joueur, int chiffre);
    Q_INVOKABLE void effacerChiffre(int joueur);
    Q_INVOKABLE void validerSaisie(int joueur);
    Q_INVOKABLE void abandonner();
    Q_INVOKABLE void mancheSuivante();
    Q_INVOKABLE void mettreEnPause();
    Q_INVOKABLE void reprendre(bool memeManche);
    Q_INVOKABLE void actualiser();
    Q_INVOKABLE void quitterPartie();                     // l'écran de partie est quitté : tout s'arrête
    // Procès-verbal : [{rang, prenom, cibles}], par cibles gagnées décroissantes ; les égalités partagent le rang.
    Q_INVOKABLE QVariantList classement() const;

signals:
    void robotSelectionneChanged();
    void etatChanged();
    void solutionChanged();
    void tempsChanged();
    void messageChanged();
    void saisiesChanged();

private:
    void lireDepart();
    void synchroniser();
    void ecrireMessage(const QString& m);
    void signalerSaisies();
    bool saisieAutorisee() const;
    int saisieOuverte() const;                           // dernière saisie ouverte, -1 si aucune

    rr::PortJeu& jeu_;
    rr::PortSolveur& solveur_;
    rr::EtatPartie depart_;
    ModeleRobots robots_{this};
    ModeleJoueurs joueurs_{this};
    ModeleIA ia_{jeu_, solveur_, this};
    QList<int> murs_;
    QVariantMap cible_;
    QString selection_;
    int nombreCoups_ = 0;
    QVariantList solution_;
    bool solutionOptimale_ = false;
    bool coupDeLIA_ = false;            // le coup en cours vient de la démonstration de l'IA
    bool demoParLIA() const;
    void jouerCoupIA(const QString& robot, const QString& direction);
    int demande_ = 0;   // numéro de la dernière demande au solveur ; une réponse plus ancienne est ignorée

    bool enPartie_ = false;
    bool horlogeAutomatique_;
    QTimer minuterie_;
    rr::EtatManche manche_;
    int tempsRestant_ = -1;
    QVariantList nomenclature_;
    QString message_;
    QStringList saisies_;               // nombre en cours de frappe par joueur
    QList<bool> saisieOuverte_;
    QList<qint64> instants_;            // instant de l'appui sur le buzzer, par joueur
    QList<int> ordreSaisies_;           // joueurs dont la saisie est ouverte, du plus ancien au plus récent
};
