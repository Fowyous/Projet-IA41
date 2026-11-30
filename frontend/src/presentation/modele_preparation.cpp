#include "presentation/modele_preparation.hpp"

#include <QCoreApplication>
#include <QSettings>

#include <algorithm>

namespace {

QSettings reglages() { return {QSettings::IniFormat, QSettings::UserScope, "RasendeRoboter", "Frontend"}; }

// Cibles pour gagner selon la règle officielle (notes de conception, section 1) ; 0 = jusqu'à épuisement.
int ciblesSelonLaRegle(int joueurs)
{
    switch (joueurs) {
    case 1:
    case 2: return 8;
    case 3: return 6;
    case 4: return 5;
    default: return 0;
    }
}

// Touches qui servent au jeu : Entrée, Échap, Tab, Espace, Retour arrière, flèches, chiffres
// (y compris la rangée du haut d'un clavier AZERTY sans majuscule).
bool estReservee(int code, const QString& texte)
{
    static const QList<int> codes{Qt::Key_Return, Qt::Key_Enter, Qt::Key_Escape, Qt::Key_Tab,  Qt::Key_Backtab,
                                  Qt::Key_Space,  Qt::Key_Backspace, Qt::Key_Up, Qt::Key_Down, Qt::Key_Left,
                                  Qt::Key_Right};
    if (codes.contains(code) || (code >= Qt::Key_0 && code <= Qt::Key_9))
        return true;
    static const QString azerty = QString::fromUtf8("à&é\"'(-è_ç");
    return texte.size() == 1 && azerty.contains(texte[0]);
}

// Nom affiché d'un niveau (traduit) ; la clé interne ("moyen"…) reste celle des réglages.
QString nomNiveau(const QString& cle)
{
    if (cle == QLatin1String("facile"))
        return QCoreApplication::translate("ModelePreparation", "facile");
    if (cle == QLatin1String("difficile"))
        return QCoreApplication::translate("ModelePreparation", "difficile");
    return QCoreApplication::translate("ModelePreparation", "moyen");
}

bool niveauValide(const QString& n)
{
    return n == QLatin1String("facile") || n == QLatin1String("moyen") || n == QLatin1String("difficile");
}

} // namespace

ModelePreparation::ModelePreparation(QObject* parent) : QAbstractListModel(parent)
{
    QSettings s = reglages();
    s.beginGroup("equipage");
    const QStringList prenoms = s.value("prenoms").toStringList();
    const QStringList touches = s.value("touches").toStringList();
    const QStringList niveaux = s.value("niveaux").toStringList();
    for (qsizetype i = 0; i < prenoms.size() && i < maximumJoueurs; ++i) {
        const QString niveau = niveauValide(niveaux.value(i)) ? niveaux.value(i) : QString();
        lignes_.append(niveau.isEmpty() ? Ligne{prenoms[i], touches.value(i), {}, {}} : Ligne{{}, {}, {}, niveau});
    }
    while (lignes_.size() < 2)
        lignes_.append(Ligne{});
    chrono_ = s.value("chrono", "classique").toString();
    setEdition(s.value("edition", "1999").toString());
    ciblesModifiees_ = s.value("ciblesModifiees", false).toBool();
    cibles_ = ciblesModifiees_ ? s.value("cibles", 8).toInt() : ciblesSelonLaRegle(static_cast<int>(lignes_.size()));
}

int ModelePreparation::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(lignes_.size());
}

QVariant ModelePreparation::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= rowCount())
        return {};
    const Ligne& l = lignes_[index.row()];
    switch (role) {
    case Prenom: return l.prenom;
    case Touche: return l.touche;
    case Erreur: return l.erreur;
    case EstIA: return l.estIA();
    case Niveau: return l.niveau;
    default: return {};
    }
}

QHash<int, QByteArray> ModelePreparation::roleNames() const
{
    return {{Prenom, "prenom"}, {Touche, "touche"}, {Erreur, "erreur"}, {EstIA, "estIA"}, {Niveau, "niveau"}};
}

void ModelePreparation::setChrono(const QString& chrono)
{
    if (chrono == chrono_ || (chrono != "classique" && chrono != "rapide"))
        return;
    chrono_ = chrono;
    emit changed();
}

void ModelePreparation::setEdition(const QString& edition)
{
    if (edition == edition_ || (edition != "1999" && edition != "2013"))
        return;
    edition_ = edition;
    emit changed();
}

void ModelePreparation::setCiblesPourGagner(int n)
{
    if (n < 0 || n > 17 || n == cibles_)
        return;
    cibles_ = n;
    ciblesModifiees_ = true;
    emit changed();
}

void ModelePreparation::ajusterCibles()
{
    if (!ciblesModifiees_)
        cibles_ = ciblesSelonLaRegle(static_cast<int>(lignes_.size()));
}

QString ModelePreparation::raisonInvalide() const
{
    if (std::ranges::all_of(lignes_, &Ligne::estIA))
        return tr("Il faut au moins un joueur humain.");
    for (const Ligne& l : lignes_)
        if (!l.estIA() && l.prenom.trimmed().isEmpty())
            return tr("Chaque joueur doit avoir un prénom.");
    for (const Ligne& l : lignes_)
        if (!l.estIA() && l.touche.isEmpty())
            return tr("Chaque joueur doit avoir une touche.");
    return {};
}

void ModelePreparation::ajouterJoueur()
{
    if (lignes_.size() >= maximumJoueurs)
        return;
    const int n = static_cast<int>(lignes_.size());
    beginInsertRows({}, n, n);
    lignes_.append(Ligne{});
    endInsertRows();
    ajusterCibles();
    emit changed();
}

void ModelePreparation::ajouterIA()
{
    if (lignes_.size() >= maximumJoueurs)
        return;
    const int n = static_cast<int>(lignes_.size());
    beginInsertRows({}, n, n);
    lignes_.append(Ligne{{}, {}, {}, QStringLiteral("moyen")});
    endInsertRows();
    ajusterCibles();
    emit changed();
}

void ModelePreparation::setNiveau(int ligne, const QString& niveau)
{
    if (ligne < 0 || ligne >= lignes_.size() || !lignes_[ligne].estIA() || !niveauValide(niveau) ||
        lignes_[ligne].niveau == niveau)
        return;
    lignes_[ligne].niveau = niveau;
    signalerLigne(ligne);
}

void ModelePreparation::preparerPour(bool contreIA)
{
    if (contreIA) {
        if (std::ranges::none_of(lignes_, &Ligne::estIA))
            ajouterIA();
        return;
    }
    for (int i = static_cast<int>(lignes_.size()) - 1; i >= 0; --i)
        if (lignes_[i].estIA()) {
            beginRemoveRows({}, i, i);
            lignes_.removeAt(i);
            endRemoveRows();
        }
    while (lignes_.size() < 2) // « Entre joueurs » arrive avec deux joueurs (décision 22)
        ajouterJoueur();
    ajusterCibles();
    emit changed();
}

void ModelePreparation::retirerJoueur(int ligne)
{
    if (lignes_.size() <= 1 || ligne < 0 || ligne >= lignes_.size())
        return;
    beginRemoveRows({}, ligne, ligne);
    lignes_.removeAt(ligne);
    endRemoveRows();
    ajusterCibles();
    emit changed();
}

void ModelePreparation::signalerLigne(int ligne)
{
    emit dataChanged(index(ligne), index(ligne));
    emit changed();
}

void ModelePreparation::setPrenom(int ligne, const QString& prenom)
{
    if (ligne < 0 || ligne >= lignes_.size() || lignes_[ligne].prenom == prenom)
        return;
    lignes_[ligne].prenom = prenom;
    signalerLigne(ligne);
}

QString ModelePreparation::attribuerTouche(int ligne, int codeTouche, const QString& texte)
{
    if (ligne < 0 || ligne >= lignes_.size() || lignes_[ligne].estIA())
        return {};
    // Une touche de modification seule (Maj pour une majuscule ou Maj+Tab…) n'est pas un choix.
    static const QList<int> modificateurs{Qt::Key_Shift, Qt::Key_Control, Qt::Key_Alt,
                                          Qt::Key_AltGr, Qt::Key_Meta,    Qt::Key_CapsLock};
    if (modificateurs.contains(codeTouche))
        return {};
    QString raison;
    const QString touche = texte.trimmed().toUpper();
    if (estReservee(codeTouche, texte))
        raison = tr("Touche réservée au jeu.");
    else if (touche.isEmpty())
        raison = tr("Choisissez une touche de lettre.");
    else
        for (int i = 0; i < lignes_.size(); ++i)
            if (i != ligne && lignes_[i].touche == touche) {
                const QString qui = lignes_[i].prenom.isEmpty() ? tr("un autre joueur") : lignes_[i].prenom;
                raison = tr("Touche déjà prise par %1.").arg(qui);
            }
    if (raison.isEmpty())
        lignes_[ligne].touche = touche;
    lignes_[ligne].erreur = raison;
    signalerLigne(ligne);
    return raison;
}

QStringList ModelePreparation::prenoms() const
{
    // Une IA s'appelle « IA · moyen », ou « IA 2 · facile » quand il y en a plusieurs.
    const auto nombreIA = std::ranges::count_if(lignes_, &Ligne::estIA);
    QStringList l;
    int k = 0;
    for (const Ligne& x : lignes_) {
        if (!x.estIA())
            l.append(x.prenom.trimmed());
        else if (nombreIA == 1)
            l.append(tr("IA · %1").arg(nomNiveau(x.niveau)));
        else
            l.append(tr("IA %1 · %2").arg(++k).arg(nomNiveau(x.niveau)));
    }
    return l;
}

QStringList ModelePreparation::touches() const
{
    QStringList l;
    for (const Ligne& x : lignes_)
        l.append(x.touche);
    return l;
}

QStringList ModelePreparation::niveaux() const
{
    QStringList l;
    for (const Ligne& x : lignes_)
        l.append(x.niveau);
    return l;
}

void ModelePreparation::memoriser()
{
    QSettings s = reglages();
    s.beginGroup("equipage");
    s.setValue("prenoms", prenoms());
    s.setValue("touches", touches());
    s.setValue("niveaux", niveaux());
    s.setValue("chrono", chrono_);
    s.setValue("edition", edition_);
    s.setValue("cibles", cibles_);
    s.setValue("ciblesModifiees", ciblesModifiees_);
}
