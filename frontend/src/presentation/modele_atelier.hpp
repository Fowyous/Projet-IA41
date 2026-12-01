#pragma once
// Modèle de vue de l'Atelier (décisions 24 et 37) : la position en cours, ses modifications (validées par la
// logique), sa référence. Aucune règle ici : tirage, validation et référence viennent du port Jeu.

#include <QJsonArray>
#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include "ports/port_jeu.hpp"
#include "ports/port_solveur.hpp"
#include "presentation/modele_robots.hpp"

class ModeleAtelier : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("fourni par l'application")

    Q_PROPERTY(ModeleRobots* robots READ robots CONSTANT)
    Q_PROPERTY(QList<int> murs READ murs NOTIFY positionChanged)
    Q_PROPERTY(QVariantMap cible READ cible NOTIFY positionChanged)          // {colonne, ligne, forme, lettre}
    Q_PROPERTY(QVariantList cibles READ cibles NOTIFY positionChanged)       // cibles du plateau, avec {index}
    Q_PROPERTY(QString reference READ reference NOTIFY positionChanged)
    Q_PROPERTY(QString edition READ edition NOTIFY positionChanged)          // "1999" ou "2013"
    Q_PROPERTY(QVariantList diagonales READ diagonales NOTIFY positionChanged)
    Q_PROPERTY(QString robotSelectionne READ robotSelectionne NOTIFY selectionChanged)
    Q_PROPERTY(QVariantMap curseur READ curseur NOTIFY selectionChanged)     // {colonne, ligne} ou vide
    Q_PROPERTY(QString refus READ refus NOTIFY refusChanged)
    Q_PROPERTY(QVariantMap caseRefus READ caseRefus NOTIFY refusChanged)     // {colonne, ligne} ou vide
    // Édition du plateau : l'outil du clic et du clavier ; barrières en 2013 seulement.
    Q_PROPERTY(QString outil READ outil WRITE setOutil NOTIFY outilChanged)  // robots | murs | barrieres | cibles
    Q_PROPERTY(QString couleurBarriere READ couleurBarriere WRITE setCouleurBarriere NOTIFY outilChanged) // R V B J
    Q_PROPERTY(int cibleSelectionnee READ cibleSelectionnee NOTIFY selectionChanged) // index de la cible prise, -1 sinon
    // « Faire résoudre par l'IA » : escalier en direct, puis la solution et la preuve.
    Q_PROPERTY(bool enRecherche READ enRecherche NOTIFY resolutionChanged)
    Q_PROPERTY(qlonglong explorees READ explorees NOTIFY resolutionChanged)
    Q_PROPERTY(QVariantList escalier READ escalier NOTIFY resolutionChanged)  // [{profondeur, explorees, terminee}]
    Q_PROPERTY(QVariantList solution READ solution NOTIFY resolutionChanged)  // comme ModelePartie::solution
    Q_PROPERTY(QString preuve READ preuve NOTIFY resolutionChanged)
    Q_PROPERTY(bool sansSolution READ sansSolution NOTIFY resolutionChanged)
    // Bibliothèque de planches (décision 37) : noms triés sans tenir compte de la casse.
    Q_PROPERTY(QStringList planches READ planches NOTIFY planchesChanged)

public:
    ModeleAtelier(rr::PortJeu& jeu, rr::PortSolveur& solveur, QObject* parent = nullptr);

    ModeleRobots* robots() { return &robots_; }
    QList<int> murs() const;
    QVariantMap cible() const;
    QVariantList cibles() const;
    QString reference() const;
    QString edition() const;
    QVariantList diagonales() const;
    QString robotSelectionne() const { return selection_; }
    QVariantMap curseur() const { return curseur_; }
    QString refus() const { return refusSource_ ? tr(refusSource_) : QString(); } // dans la langue du moment
    QVariantMap caseRefus() const { return caseRefus_; }
    QString outil() const { return outil_; }
    void setOutil(const QString& outil);                         // le curseur part du coin hors « robots »
    QString couleurBarriere() const { return couleurBarriere_; }
    void setCouleurBarriere(const QString& lettre);
    int cibleSelectionnee() const { return cibleSelectionnee_; }
    const rr::EtatPartie& position() const { return position_; }
    bool enRecherche() const { return recherche_ != 0; }
    qlonglong explorees() const { return explorees_; }
    QVariantList escalier() const { return escalier_; }
    QVariantList solution() const { return solution_; }
    QString preuve() const;                                      // refaite à chaque lecture : suit la langue
    bool sansSolution() const { return sansSolution_; }
    QStringList planches() const;

    Q_INVOKABLE void tirer(const QString& edition = {});     // vide : garde l'édition courante
    Q_INVOKABLE bool collerReference(const QString& texte);    // faux : raison dans refus, position inchangée
    Q_INVOKABLE void choisirRobot(const QString& lettre);      // même lettre : désélectionne
    Q_INVOKABLE bool placerRobot(const QString& lettre, int colonne, int ligne);
    // Selon l'outil : robots, place le robot choisi ; barrières, bascule la barrière ; cibles, prend puis pose.
    Q_INVOKABLE bool cliquerCase(int colonne, int ligne);
    Q_INVOKABLE void choisirCible(int index);
    // Plateau libre (la référence disparaît, la bibliothèque le garde) ; tout passe par la validation de la logique.
    Q_INVOKABLE bool basculerMur(int colonne, int ligne, const QString& cote); // N E S O ; bord et bloc fixes
    Q_INVOKABLE bool basculerBarriere(int colonne, int ligne); // aucune → / → \ → aucune ; d'abord la couleur
    Q_INVOKABLE bool deplacerCible(int index, int colonne, int ligne); // la cible choisie suit son symbole
    // Clavier sur le plan (décision 37). Robots : R V B J N, flèches (curseur), Entrée (placer), Échap (annuler),
    // C (cible suivante). Murs : flèches, Maj + flèche (mur de ce côté). Barrières : flèches, R V B J (couleur),
    // Entrée. Cibles : flèches, Entrée (prendre, puis poser). Décision 33 : tout au clavier.
    Q_INVOKABLE bool toucheAppuyee(int codeTouche, const QString& texte, int modificateurs = 0);
    Q_INVOKABLE void resoudre();
    Q_INVOKABLE void arreter();                                // arrête la recherche et efface son résultat
    Q_INVOKABLE bool enregistrer(const QString& nom);          // nom vide : refusé ; nom existant : remplacé
    Q_INVOKABLE bool ouvrir(const QString& nom);
    Q_INVOKABLE void supprimer(const QString& nom);
    Q_INVOKABLE void effacerRefus();                           // Échap, ou en quittant l'écran

signals:
    void positionChanged();
    void selectionChanged();
    void refusChanged();
    void resolutionChanged();
    void planchesChanged();
    void outilChanged();

protected:
    rr::PortJeu& jeu_;
    rr::PortSolveur& solveur_;

private:
    bool essayer(const rr::EtatPartie& p);                     // validée par la logique, puis appliquée
    void appliquer(const rr::EtatPartie& p);
    // Un refus : texte source (QT_TR_NOOP ou code de la logique traduit), traduit à chaque lecture ; case en cause.
    void ecrireRefus(const char* source, const QVariantMap& c = {});
    void deselectionner();
    void lireBibliotheque();
    bool ecrireBibliotheque();                                  // faux : fichier impossible à écrire

    rr::EtatPartie position_;
    ModeleRobots robots_{this};
    QString selection_;
    QString outil_ = QStringLiteral("robots");
    QString couleurBarriere_ = QStringLiteral("R");
    int cibleSelectionnee_ = -1;
    QVariantMap curseur_;
    const char* refusSource_ = nullptr; // non nul : refus traduit à chaque lecture (changement de langue, décision 41)
    QVariantMap caseRefus_;
    int recherche_ = 0;
    int generation_ = 0;                // change à chaque arrêt : une réponse d'avant est ignorée
    qlonglong explorees_ = 0;
    QVariantList escalier_;
    QVariantList solution_;
    std::optional<rr::FinRecherche> fin_;   // la fin de recherche, d'où la preuve est tirée
    bool sansSolution_ = false;
    QList<QPair<QString, rr::EtatPartie>> planches_;
    QJsonArray refusees_;               // planches refusées par la logique à la lecture : gardées telles quelles
    bool fichierAbime_ = false;         // à copier à côté avant la première réécriture
};
