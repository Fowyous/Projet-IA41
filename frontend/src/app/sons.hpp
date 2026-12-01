#pragma once
// La lecture des bruitages (décision 27) avec Qt Multimedia : un lecteur par son, préparé au démarrage, au volume
// des Paramètres (coupé : rien n'est joué). Les sons choisis sont décrits dans ressources/sons/SOURCES.md.

#include <QHash>
#include <QObject>
#include <QString>

class ModeleParametres;
class QAudioOutput;
class QMediaPlayer;

class Sons : public QObject {
    Q_OBJECT

public:
    explicit Sons(ModeleParametres& parametres, QObject* parent = nullptr);
    void jouer(const QString& nom); // nom inconnu : ignoré

private:
    void appliquerVolume();

    ModeleParametres& parametres_;
    QHash<QString, QMediaPlayer*> lecteurs_;
    QHash<QString, QAudioOutput*> sorties_;
};
