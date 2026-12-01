#pragma once
// La lecture du son (décisions 27, 44, 45) avec Qt Multimedia : un lecteur par bruitage, préparé au démarrage, au volume
// des effets ; la musique des menus en boucle, au volume de la musique, avec des fondus. Coupé : rien ne s'entend.
// Les sons choisis sont décrits dans ressources/sons/SOURCES.md.

#include <QHash>
#include <QObject>
#include <QString>

class ModeleParametres;
class QAudioOutput;
class QMediaPlayer;
class QPropertyAnimation;

class Sons : public QObject {
    Q_OBJECT

public:
    explicit Sons(ModeleParametres& parametres, QObject* parent = nullptr);
    void jouer(const QString& nom); // nom inconnu : ignoré
    void musique(bool joue);        // fondu d'entrée ou de sortie de la musique des menus

private:
    void appliquerVolume();
    float volumeMusique() const;    // volume de sortie voulu pour la musique (0 si coupée)

    ModeleParametres& parametres_;
    QHash<QString, QMediaPlayer*> lecteurs_;
    QHash<QString, QAudioOutput*> sorties_;
    QMediaPlayer* musique_ = nullptr;
    QAudioOutput* sortieMusique_ = nullptr;
    QPropertyAnimation* fondu_ = nullptr;
    bool musiqueVoulue_ = false;
};
