#include "presentation/modele_parametres.hpp"

#include <QSettings>

#include <algorithm>

namespace {

QSettings reglages() { return {QSettings::IniFormat, QSettings::UserScope, "RasendeRoboter", "Frontend"}; }

bool langueValide(const QString& l) { return l == QLatin1String("fr") || l == QLatin1String("en"); }
bool solveurValide(const QString& s) { return s == QLatin1String("prolog") || s == QLatin1String("python"); }
bool algorithmeValide(const QString& a)
{
    return a == QLatin1String("bfs") || a == QLatin1String("dfs")
        || a == QLatin1String("iddfs") || a == QLatin1String("ida") || a == QLatin1String("astar");
}

void memoriser(const QString& cle, const QVariant& valeur)
{
    QSettings s = reglages();
    s.beginGroup(QStringLiteral("parametres"));
    s.setValue(cle, valeur);
}

} // namespace

ModeleParametres::ModeleParametres(const QString& langueParDefaut, QObject* parent)
    : QObject(parent), langueParDefaut_(langueValide(langueParDefaut) ? langueParDefaut : QStringLiteral("fr"))
{
    QSettings s = reglages();
    s.beginGroup(QStringLiteral("parametres"));
    const QString langue = s.value(QStringLiteral("langue")).toString();
    langue_ = langueValide(langue) ? langue : langueParDefaut_;
    sombre_ = s.value(QStringLiteral("sombre"), false).toBool();
    moinsAnimations_ = s.value(QStringLiteral("moinsAnimations"), false).toBool();
    const QString solveur = s.value(QStringLiteral("solveur")).toString();
    solveur_ = solveurValide(solveur) ? solveur : QStringLiteral("prolog");
    const QString algorithme = s.value(QStringLiteral("algorithme")).toString();
    algorithme_ = algorithmeValide(algorithme) ? algorithme : QStringLiteral("astar");
    volumeEffets_ = std::clamp(s.value(QStringLiteral("volumeEffets"), volumeParDefaut).toInt(), 0, 100);
    sonCoupe_ = s.value(QStringLiteral("sonCoupe"), false).toBool();
    volumeMusique_ = std::clamp(s.value(QStringLiteral("volumeMusique"), volumeMusiqueParDefaut).toInt(), 0, 100);
}

void ModeleParametres::setVolumeMusique(int volume)
{
    volume = std::clamp(volume, 0, 100);
    if (volume == volumeMusique_)
        return;
    volumeMusique_ = volume;
    memoriser(QStringLiteral("volumeMusique"), volumeMusique_);
    emit sonChanged();
}

void ModeleParametres::setVolumeEffets(int volume)
{
    volume = std::clamp(volume, 0, 100);
    if (volume == volumeEffets_)
        return;
    volumeEffets_ = volume;
    memoriser(QStringLiteral("volumeEffets"), volumeEffets_);
    emit sonChanged();
}

void ModeleParametres::setSonCoupe(bool coupe)
{
    if (coupe == sonCoupe_)
        return;
    sonCoupe_ = coupe;
    memoriser(QStringLiteral("sonCoupe"), sonCoupe_);
    emit sonChanged();
}

void ModeleParametres::setLangue(const QString& langue)
{
    if (!langueValide(langue) || langue == langue_)
        return;
    langue_ = langue;
    memoriser(QStringLiteral("langue"), langue_);
    emit langueChanged();
}

void ModeleParametres::imposerLangue(const QString& langue)
{
    if (!langueValide(langue) || langue == langue_)
        return;
    langue_ = langue;
    emit langueChanged();
}

void ModeleParametres::setSombre(bool sombre)
{
    if (sombre == sombre_)
        return;
    sombre_ = sombre;
    memoriser(QStringLiteral("sombre"), sombre_);
    emit sombreChanged();
}

void ModeleParametres::setMoinsAnimations(bool moins)
{
    if (moins == moinsAnimations_)
        return;
    moinsAnimations_ = moins;
    memoriser(QStringLiteral("moinsAnimations"), moinsAnimations_);
    emit moinsAnimationsChanged();
}

void ModeleParametres::setSolveur(const QString& solveur)
{
    if (!solveurValide(solveur) || solveur == solveur_)
        return;
    solveur_ = solveur;
    memoriser(QStringLiteral("solveur"), solveur_);
    emit solveurChanged();
}

void ModeleParametres::setAlgorithme(const QString& algorithme)
{
    if (!algorithmeValide(algorithme) || algorithme == algorithme_)
        return;
    algorithme_ = algorithme;
    memoriser(QStringLiteral("algorithme"), algorithme_);
    emit solveurChanged();
}

void ModeleParametres::setSolveurBranche(bool branche)
{
    if (branche == solveurBranche_)
        return;
    solveurBranche_ = branche;
    emit solveurChanged();
}

void ModeleParametres::retablir()
{
    {
        QSettings s = reglages();
        s.remove(QStringLiteral("parametres"));
    }
    // Rien n'est mémorisé : on revient aux valeurs d'origine, et on ne signale que ce qui change.
    if (langue_ != langueParDefaut_) {
        langue_ = langueParDefaut_;
        emit langueChanged();
    }
    if (sombre_) {
        sombre_ = false;
        emit sombreChanged();
    }
    if (moinsAnimations_) {
        moinsAnimations_ = false;
        emit moinsAnimationsChanged();
    }
    if (solveur_ != QLatin1String("prolog") || algorithme_ != QLatin1String("astar")) {
        solveur_ = QStringLiteral("prolog");
        algorithme_ = QStringLiteral("astar");
        emit solveurChanged();
    }
    if (volumeEffets_ != volumeParDefaut || volumeMusique_ != volumeMusiqueParDefaut || sonCoupe_) {
        volumeEffets_ = volumeParDefaut;
        volumeMusique_ = volumeMusiqueParDefaut;
        sonCoupe_ = false;
        emit sonChanged();
    }
}
