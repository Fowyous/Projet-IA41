#include "app/sons.hpp"

#include <QAudioOutput>
#include <QMediaPlayer>
#include <QPropertyAnimation>
#include <QUrl>
#include <QtMultimedia/qtaudio.h>

#include "presentation/modele_parametres.hpp"

namespace {

// Le curseur suit l'oreille (échelle logarithmique), la sortie attend un volume linéaire.
float versSortie(int pourcent)
{
    return QtAudio::convertVolume(static_cast<float>(pourcent) / 100.0f, QtAudio::LogarithmicVolumeScale,
                                  QtAudio::LinearVolumeScale);
}

} // namespace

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

    sortieMusique_ = new QAudioOutput(this);
    sortieMusique_->setVolume(0);
    musique_ = new QMediaPlayer(this);
    musique_->setAudioOutput(sortieMusique_);
    musique_->setLoops(QMediaPlayer::Infinite);
    musique_->setSource(QUrl(QStringLiteral("qrc:/sons/musique-menus.ogg")));
    fondu_ = new QPropertyAnimation(sortieMusique_, "volume", this);
    connect(fondu_, &QPropertyAnimation::finished, this, [this] {
        if (!musiqueVoulue_)
            musique_->pause(); // reprend où elle en était au retour dans les menus
    });

    appliquerVolume();
    connect(&parametres_, &ModeleParametres::sonChanged, this, &Sons::appliquerVolume);
}

float Sons::volumeMusique() const
{
    return parametres_.sonCoupe() ? 0.0f : versSortie(parametres_.volumeMusique());
}

void Sons::appliquerVolume()
{
    const float effets = versSortie(parametres_.volumeEffets());
    for (QAudioOutput* sortie : sorties_)
        sortie->setVolume(effets);
    if (musiqueVoulue_ && fondu_->state() != QAbstractAnimation::Running)
        sortieMusique_->setVolume(volumeMusique()); // le réglage s'entend aussitôt
}

void Sons::jouer(const QString& nom)
{
    QMediaPlayer* lecteur = lecteurs_.value(nom);
    if (!lecteur || parametres_.sonCoupe() || parametres_.volumeEffets() == 0)
        return;
    lecteur->setPosition(0); // un son rejoué recommence au début
    lecteur->play();
}

void Sons::musique(bool joue)
{
    musiqueVoulue_ = joue;
    fondu_->stop();
    fondu_->setStartValue(sortieMusique_->volume());
    fondu_->setEndValue(joue ? volumeMusique() : 0.0f);
    fondu_->setDuration(joue ? 1200 : 700); // elle s'efface vite au coup d'envoi, revient doucement
    if (joue)
        musique_->play();
    fondu_->start();
}
