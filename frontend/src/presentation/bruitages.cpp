#include "presentation/bruitages.hpp"

#include "presentation/modele_joueurs.hpp"
#include "presentation/modele_partie.hpp"

Bruitages::Bruitages(ModelePartie& partie, Lecteur jouer, QObject* parent)
    : QObject(parent), partie_(partie), jouer_(std::move(jouer)), avant_(lire())
{
    connect(&partie_, &ModelePartie::etatChanged, this, &Bruitages::observer);
}

Bruitages::Instantane Bruitages::lire() const
{
    Instantane e{partie_.phase(), partie_.demonstrateur(), partie_.nombreCoups(), {}};
    ModeleJoueurs* joueurs = partie_.joueurs();
    for (int i = 0; i < joueurs->rowCount(); ++i)
        e.annonces.append(joueurs->data(joueurs->index(i), ModeleJoueurs::Annonce).toInt());
    return e;
}

void Bruitages::observer()
{
    const Instantane e = lire();
    QString son;
    if (e.phase != avant_.phase) {
        if (e.phase == QLatin1String("resultat"))
            son = partie_.gagnant() >= 0 ? QStringLiteral("reussite") : QStringLiteral("echec");
        else if (e.phase == QLatin1String("fin"))
            son = QStringLiteral("fin");
        else if (e.phase == QLatin1String("demonstration"))
            son = QStringLiteral("demonstration");
    } else if (e.phase == QLatin1String("demonstration") && e.demonstrateur != avant_.demonstrateur) {
        son = QStringLiteral("echec");
    } else if (e.phase == QLatin1String("demonstration") && e.coups > avant_.coups) {
        son = QStringLiteral("coup");
    }
    if (son.isEmpty() && e.annonces.size() == avant_.annonces.size())
        for (qsizetype i = 0; i < e.annonces.size(); ++i)
            if (e.annonces[i] > 0 && e.annonces[i] != avant_.annonces[i])
                son = QStringLiteral("annonce");
    avant_ = e;
    if (!son.isEmpty())
        jouer_(son);
}

MusiqueDesMenus::MusiqueDesMenus(ModelePartie& partie, Interrupteur jouer, QObject* parent)
    : QObject(parent), partie_(partie), jouer_(std::move(jouer)), joue_(voulue())
{
    connect(&partie_, &ModelePartie::etatChanged, this, &MusiqueDesMenus::observer);
    jouer_(joue_);
}

bool MusiqueDesMenus::voulue() const
{
    const QString phase = partie_.phase(); // vide hors partie
    return phase.isEmpty() || phase == QLatin1String("fin");
}

void MusiqueDesMenus::observer()
{
    if (voulue() == joue_)
        return;
    joue_ = !joue_;
    jouer_(joue_);
}
