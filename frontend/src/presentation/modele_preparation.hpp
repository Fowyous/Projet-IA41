#pragma once
// Modèle de vue de la préparation (décision 22) : équipage, touches buzzer, chrono, cibles pour gagner.

#include <QAbstractListModel>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

class ModelePreparation : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("fourni par l'application")

    Q_PROPERTY(QString chrono READ chrono WRITE setChrono NOTIFY changed)               // "classique" | "rapide"
    Q_PROPERTY(QString edition READ edition WRITE setEdition NOTIFY changed)            // "1999" | "2013"
    Q_PROPERTY(int ciblesPourGagner READ ciblesPourGagner WRITE setCiblesPourGagner NOTIFY changed)
    Q_PROPERTY(bool valide READ valide NOTIFY changed)
    Q_PROPERTY(bool peutAjouter READ peutAjouter NOTIFY changed)
    Q_PROPERTY(QString raisonInvalide READ raisonInvalide NOTIFY changed)

public:
    enum Role { Prenom = Qt::UserRole + 1, Touche, Erreur, EstIA, Niveau };
    static constexpr int maximumJoueurs = 8;

    explicit ModelePreparation(QObject* parent = nullptr); // relit l'équipage mémorisé

    int rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString chrono() const { return chrono_; }
    void setChrono(const QString& chrono);
    QString edition() const { return edition_; }
    void setEdition(const QString& edition);
    int ciblesPourGagner() const { return cibles_; }
    void setCiblesPourGagner(int n);
    bool valide() const { return raisonInvalide().isEmpty(); }
    bool peutAjouter() const { return lignes_.size() < maximumJoueurs; }
    QString raisonInvalide() const;

    Q_INVOKABLE void ajouterJoueur();
    Q_INVOKABLE void ajouterIA();                                   // niveau « moyen »
    Q_INVOKABLE void setNiveau(int ligne, const QString& niveau);   // "facile" | "moyen" | "difficile"
    // Accueil (décision 18) : « Contre l'IA » garantit une IA, « Entre joueurs » les retire.
    Q_INVOKABLE void preparerPour(bool contreIA);
    Q_INVOKABLE void retirerJoueur(int ligne);
    Q_INVOKABLE void setPrenom(int ligne, const QString& prenom);
    // "" si la touche est acceptée, sinon la raison du refus (aussi affichée sur la ligne).
    Q_INVOKABLE QString attribuerTouche(int ligne, int codeTouche, const QString& texte);
    Q_INVOKABLE QStringList prenoms() const;
    Q_INVOKABLE QStringList touches() const;
    Q_INVOKABLE QStringList niveaux() const;                        // "" pour un humain
    Q_INVOKABLE void memoriser();

signals:
    void changed();

private:
    struct Ligne {
        QString prenom;
        QString touche;
        QString erreur;
        QString niveau;                                             // vide : humain
        bool estIA() const { return !niveau.isEmpty(); }
    };
    void ajusterCibles();
    void signalerLigne(int ligne);

    QList<Ligne> lignes_;
    QString chrono_ = "classique";
    QString edition_ = "1999";
    int cibles_ = 8;
    bool ciblesModifiees_ = false;
};
