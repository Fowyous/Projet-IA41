#pragma once
// Modèle de vue de l'écran Paramètres (décision 41) : langue, thème, animations, son, solveur et son algorithme.
// Chaque changement est mémorisé aussitôt (réglages de l'utilisateur) et signalé ; l'application applique la langue.

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

class ModeleParametres : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("fourni par l'application")

    Q_PROPERTY(QString langue READ langue WRITE setLangue NOTIFY langueChanged)                  // "fr" | "en"
    Q_PROPERTY(bool sombre READ sombre WRITE setSombre NOTIFY sombreChanged)                    // faux : Calque, vrai : Cyanotype
    Q_PROPERTY(bool moinsAnimations READ moinsAnimations WRITE setMoinsAnimations NOTIFY moinsAnimationsChanged)
    Q_PROPERTY(QString solveur READ solveur WRITE setSolveur NOTIFY solveurChanged)             // "prolog" | "python"
    Q_PROPERTY(QString algorithme READ algorithme WRITE setAlgorithme NOTIFY solveurChanged)    // "bfs" | "dfs" | "iddfs" | "ida" | "astar"
    Q_PROPERTY(int volumeEffets READ volumeEffets WRITE setVolumeEffets NOTIFY sonChanged)      // 0 à 100
    Q_PROPERTY(int volumeMusique READ volumeMusique WRITE setVolumeMusique NOTIFY sonChanged)   // 0 à 100, menus
    Q_PROPERTY(bool sonCoupe READ sonCoupe WRITE setSonCoupe NOTIFY sonChanged)
    Q_PROPERTY(bool solveurBranche READ solveurBranche NOTIFY solveurChanged)                   // vrai si le solveur choisi a répondu

public:
    // langueParDefaut : celle du système (« fr » ou « en »), utilisée tant que l'utilisateur n'a rien choisi.
    explicit ModeleParametres(const QString& langueParDefaut, QObject* parent = nullptr);

    QString langue() const { return langue_; }
    void setLangue(const QString& langue);
    bool sombre() const { return sombre_; }
    void setSombre(bool sombre);
    bool moinsAnimations() const { return moinsAnimations_; }
    void setMoinsAnimations(bool moins);
    QString solveur() const { return solveur_; }
    void setSolveur(const QString& solveur);
    QString algorithme() const { return algorithme_; }
    void setAlgorithme(const QString& algorithme);
    int volumeEffets() const { return volumeEffets_; }
    void setVolumeEffets(int volume);       // borné à 0..100
    int volumeMusique() const { return volumeMusique_; }
    void setVolumeMusique(int volume);      // borné à 0..100
    bool sonCoupe() const { return sonCoupe_; }
    void setSonCoupe(bool coupe);
    bool solveurBranche() const { return solveurBranche_; }
    void setSolveurBranche(bool branche);   // l'application l'appelle quand le solveur choisi répond (ou non)

    // Option « --langue » : prend la langue sans la mémoriser.
    void imposerLangue(const QString& langue);

    Q_INVOKABLE void retablir();            // valeurs par défaut ; la langue redevient celle du système

signals:
    void langueChanged();
    void sombreChanged();
    void moinsAnimationsChanged();
    void solveurChanged();
    void sonChanged();

private:
    QString langueParDefaut_;
    QString langue_;
    bool sombre_ = false;
    bool moinsAnimations_ = false;
    QString solveur_ = QStringLiteral("prolog");
    QString algorithme_ = QStringLiteral("astar");
    int volumeEffets_ = volumeParDefaut;
    int volumeMusique_ = volumeMusiqueParDefaut;
    bool sonCoupe_ = false;
    static constexpr int volumeParDefaut = 70;
    static constexpr int volumeMusiqueParDefaut = 50; // la musique reste derrière les bruitages
    bool solveurBranche_ = false;
};
