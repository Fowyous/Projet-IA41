#include "presentation/modele_preparation.hpp"

#include <QSettings>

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

} // namespace

ModelePreparation::ModelePreparation(QObject* parent) : QAbstractListModel(parent)
{
    QSettings s = reglages();
    s.beginGroup("equipage");
    const QStringList prenoms = s.value("prenoms").toStringList();
    const QStringList touches = s.value("touches").toStringList();
    for (qsizetype i = 0; i < prenoms.size() && i < maximumJoueurs; ++i)
        lignes_.append({prenoms[i], touches.value(i), {}});
    while (lignes_.size() < 2)
        lignes_.append(Ligne{});
    chrono_ = s.value("chrono", "classique").toString();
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
    default: return {};
    }
}

QHash<int, QByteArray> ModelePreparation::roleNames() const
{
    return {{Prenom, "prenom"}, {Touche, "touche"}, {Erreur, "erreur"}};
}

void ModelePreparation::setChrono(const QString& chrono)
{
    if (chrono == chrono_ || (chrono != "classique" && chrono != "rapide"))
        return;
    chrono_ = chrono;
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
    for (const Ligne& l : lignes_)
        if (l.prenom.trimmed().isEmpty())
            return tr("Chaque joueur doit avoir un prénom.");
    for (const Ligne& l : lignes_)
        if (l.touche.isEmpty())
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
    if (ligne < 0 || ligne >= lignes_.size())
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
    QStringList l;
    for (const Ligne& x : lignes_)
        l.append(x.prenom.trimmed());
    return l;
}

QStringList ModelePreparation::touches() const
{
    QStringList l;
    for (const Ligne& x : lignes_)
        l.append(x.touche);
    return l;
}

void ModelePreparation::memoriser()
{
    QSettings s = reglages();
    s.beginGroup("equipage");
    s.setValue("prenoms", prenoms());
    s.setValue("touches", touches());
    s.setValue("chrono", chrono_);
    s.setValue("cibles", cibles_);
    s.setValue("ciblesModifiees", ciblesModifiees_);
}
