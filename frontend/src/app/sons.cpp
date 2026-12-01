#include "app/sons.hpp"

#include <QAudioOutput>
#include <QMediaPlayer>
#include <QUrl>
#include <QtMultimedia/qtaudio.h>

#include "presentation/modele_parametres.hpp"

Sons::Sons(ModeleParametres& parametres, QObject* parent) : QObject(parent), parametres_(parametres)
{
    for (const char* nom : {"annonce", "demonstration", "coup", "echec", "reussite", "fin"}) {
        auto* sortie = new QAudioOutput(this);
        auto* lecteur = new QMediaPlayer(this);
        lecteur->setAudioOutput(sortie);
        lecteur->setSource(QUrl(QStringLiteral("qrc:/sons/%1.ogg").arg(QLatin1String(nom))));
        lecteurs_.insert(QLatin1String(nom), lecteur);
        sorties_.insert(QLatin1String(nom), sortie);
    }
    appliquerVolume();
    connect(&parametres_, &ModeleParametres::sonChanged, this, &Sons::appliquerVolume);
}

void Sons::appliquerVolume()
{
    // Le curseur suit l'oreille (échelle logarithmique), la sortie attend un volume linéaire.
    const float volume = QtAudio::convertVolume(static_cast<float>(parametres_.volumeEffets()) / 100.0f,
                                                QtAudio::LogarithmicVolumeScale, QtAudio::LinearVolumeScale);
    for (QAudioOutput* sortie : sorties_)
        sortie->setVolume(volume);
}

void Sons::jouer(const QString& nom)
{
    QMediaPlayer* lecteur = lecteurs_.value(nom);
    if (!lecteur || parametres_.sonCoupe() || parametres_.volumeEffets() == 0)
        return;
    lecteur->setPosition(0); // un son rejoué recommence au début
    lecteur->play();
}
