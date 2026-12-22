#include "adaptateurs/solveurs/client_solveurs.hpp"

#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QTimer>

#include <algorithm>
#include <memory>

namespace rr {

namespace {

constexpr int profondeurMax = 30;
constexpr int limiteTempsS = 60;
constexpr int delaiVerificationMs = 15000;

QJsonObject message(const QByteArray& ligne) { return QJsonDocument::fromJson(ligne).object(); }

void liberer(QProcess* p, QObject* garde)
{
    if (!p)
        return;
    QObject::disconnect(p, nullptr, garde, nullptr);
    if (p->state() == QProcess::NotRunning) {
        p->deleteLater();
        return;
    }
    QObject::connect(p, &QProcess::finished, p, &QObject::deleteLater); // détruit une fois vraiment arrêté
    p->kill();
}

// Le plateau entier, pour une position sans notation (format lu par plateau.py et plateau.pl).
QJsonObject plateauJson(const EtatPartie& p)
{
    QJsonArray murs, diagonales;
    for (const std::uint8_t m : p.plateau.murs)
        murs.append(m); // mêmes bits que les solveurs : N = 1, E = 2, S = 4, O = 8
    for (const Diagonale& d : p.plateau.diagonales)
        diagonales.append(QJsonObject{{"x", d.position.colonne}, {"y", d.position.ligne},
                                      {"robot", QString(QChar(lettre(d.couleur)))},
                                      {"sens", d.montante ? "/" : "\\"}});
    QJsonArray robots[5];
    for (const Robot& r : p.robots) // le frontend les garde dans n'importe quel ordre ; les solveurs : R V B J (N)
        robots[static_cast<int>(r.couleur)] = QJsonArray{r.position.colonne, r.position.ligne};
    QJsonArray ranges;
    for (std::size_t i = 0; i < p.robots.size(); ++i)
        ranges.append(robots[i]);
    const QJsonValue gagnant = p.cible.forme == Forme::Vortex ? QJsonValue(QJsonValue::Null)
                                                               : QJsonValue(QString(QChar(lettre(p.cible.couleur))));
    return {{"edition", p.robots.size() == 5 ? 2013 : 1999},
            {"walls", murs},
            {"diagonals", diagonales},
            {"robots", ranges},
            {"target", QJsonObject{{"x", p.cible.position.colonne}, {"y", p.cible.position.ligne}, {"robot", gagnant}}}};
}

std::optional<Coup> coupDepuis(const QJsonValue& v)
{
    const QJsonArray c = v.toArray();
    const QByteArray r = c.at(0).toString().toLatin1(), d = c.at(1).toString().toLatin1();
    const auto robot = couleurDepuisLettre(r.isEmpty() ? 0 : r[0]);
    const auto direction = directionDepuisLettre(d.isEmpty() ? 0 : d[0]);
    if (r.size() != 1 || d.size() != 1 || !robot || !direction)
        return std::nullopt;
    return Coup{*robot, *direction};
}

} // namespace

struct ClientSolveurs::EnCours {
    QProcess* processus = nullptr;
    Ecouteur ecouteur;
    std::string nom;
    std::int64_t delaiMs = 0;
    QElapsedTimer chrono;                      // temps actif depuis la dernière reprise
    std::int64_t actifAvantMs = 0;             // temps actif avant la dernière suspension
    bool suspendue = false;
    Progres progres;
    std::int64_t dansLesMarches = 0;           // positions déjà comptées dans les marches
    std::optional<FinRecherche> fin;           // reçue, pas encore livrée (délai de réflexion, pause)
    std::int64_t actifMs() const { return actifAvantMs + (suspendue ? 0 : chrono.elapsed()); }
};

CommandeSolveur commandeSolveur(const QString& dossierIa, const QString& langage, const QString& algorithme)
{
    struct Fichier { const char* cle; const char* chemin; const char* nom; };
    static constexpr Fichier fichiers[] = {{"bfs", "bfs/bfs", "BFS"}, {"dfs", "dfs/dfs", "DFS"},
                                           {"ida", "ida/IDARicochet", "IDA*"}, {"astar", "astar/astar", "A*"},
                                           {"iddfs", "dfs/dfs", "IDDFS"}};
    const auto trouve = std::ranges::find_if(fichiers, [&](const Fichier& f) { return algorithme == f.cle; });
    const Fichier& f = trouve == std::end(fichiers) ? fichiers[3] : *trouve; // A* par défaut
    std::optional<bool> iteratif;
    if (algorithme == QLatin1String("dfs") || algorithme == QLatin1String("iddfs"))
        iteratif = algorithme == QLatin1String("iddfs");
    if (langage == QLatin1String("prolog"))
        return {"swipl", {"-q", "-g", "main", "-t", "halt", QString(f.chemin) + ".pl"}, dossierIa + "/prolog",
                QString(f.nom) + " (Prolog)", iteratif};
    return {"python", {"-u", QString(f.chemin) + ".py"}, dossierIa + "/python", QString(f.nom) + " (Python)", iteratif};
}

std::int64_t delaiReflexion(std::optional<NiveauIA> niveau)
{
    if (!niveau)
        return 0;
    switch (*niveau) {
    case NiveauIA::Facile: return 20000;
    case NiveauIA::Moyen: return 10000;
    case NiveauIA::Difficile: return 4000;
    }
    return 10000;
}

ClientSolveurs::ClientSolveurs(std::function<CommandeSolveur()> commande, Reference reference)
    : commande_(std::move(commande)), reference_(std::move(reference))
{
}

ClientSolveurs::~ClientSolveurs()
{
    // Processus encore vivants (recherches, vérifications, arrêts en cours) : arrêtés avant leur destruction.
    for (QProcess* p : garde_.findChildren<QProcess*>()) {
        QObject::disconnect(p, nullptr, nullptr, nullptr);
        p->kill();
        p->waitForFinished(2000);
    }
}

void ClientSolveurs::resoudre(const EtatPartie& depart, Rappel rappel)
{
    chercher(depart, std::nullopt, {nullptr, [rappel = std::move(rappel)](const FinRecherche& f) { rappel(f.solution); }});
}

int ClientSolveurs::chercher(const EtatPartie& depart, std::optional<NiveauIA> niveau, Ecouteur ecouteur)
{
    const int id = ++dernier_;
    EnCours& e = enCours_[id];
    e.ecouteur = std::move(ecouteur);
    e.delaiMs = delaiReflexion(niveau);
    e.chrono.start();
    const CommandeSolveur c = commande_();
    e.nom = c.nom.toStdString();
    QJsonObject demande{{"type", "solve"}, {"maxDepth", profondeurMax}, {"timeLimit", limiteTempsS}};
    if (c.iteratif.has_value())
        demande.insert("iteratif", *c.iteratif);
    if (const std::string position = reference_(depart); !position.empty())
        demande.insert("position", QString::fromStdString(position));
    else // plateau modifié dans l'Atelier : il n'a pas de notation
        demande.insert("board", plateauJson(depart));
    auto* p = new QProcess(&garde_);
    e.processus = p;
    p->setWorkingDirectory(c.dossier);
    p->setProcessChannelMode(QProcess::ForwardedErrorChannel); // ses messages d'erreur ne bloquent pas son tube
    QObject::connect(p, &QProcess::started, &garde_, [p, ligne = QJsonDocument(demande).toJson(QJsonDocument::Compact)] {
        p->write(ligne + '\n');
    });
    QObject::connect(p, &QProcess::readyReadStandardOutput, &garde_, [this, id] { lire(id); });
    QObject::connect(p, &QProcess::finished, &garde_, [this, id, p] {
        lire(id);
        if (p->exitCode() != 0)
            qWarning("Solveur arrêté (code %d).", p->exitCode());
        finir(id, std::nullopt, 0); // sans effet si la fin est déjà reçue
    });
    QObject::connect(p, &QProcess::errorOccurred, &garde_, [this, id, p](QProcess::ProcessError erreur) {
        if (erreur != QProcess::FailedToStart)
            return; // les autres erreurs se terminent par finished
        qWarning("Solveur introuvable : %s", qPrintable(p->errorString()));
        finir(id, std::nullopt, 0);
    });
    p->start(c.programme, c.arguments);
    return id;
}

void ClientSolveurs::lire(int recherche)
{
    for (;;) {
        auto it = enCours_.find(recherche);
        if (it == enCours_.end() || it->second.fin || !it->second.processus || !it->second.processus->canReadLine())
            return;
        EnCours& e = it->second;
        const QJsonObject m = message(e.processus->readLine());
        const QString type = m.value("type").toString();
        if (type == QLatin1String("progress")) {
            // « depth d » : aucune solution en moins de d coups ; les positions comptées depuis forment une marche.
            const int d = m.value("depth").toInt();
            const std::int64_t n = m.value("explored").toInteger();
            if (d > 1 && n >= e.dansLesMarches) {
                e.progres.marches.push_back({d - 1, n - e.dansLesMarches, true});
                e.dansLesMarches = n;
            }
            e.progres.explorees = n;
            if (!e.suspendue && e.ecouteur.progres) {
                const auto rappel = e.ecouteur.progres; // le rappel peut arrêter la recherche
                rappel(e.progres);
            }
        } else if (type == QLatin1String("solution")) {
            Solution s{{}, m.value("optimal").toBool()};
            for (const QJsonValue v : m.value("moves").toArray()) {
                const auto coup = coupDepuis(v);
                if (!coup) {
                    qWarning("Solveur : coup illisible.");
                    return finir(recherche, std::nullopt, 0);
                }
                s.coups.push_back(*coup);
            }
            return finir(recherche, std::move(s), m.value("explored").toInteger(e.progres.explorees),
                         m.value("timeMs").toInteger(-1));
        } else if (type == QLatin1String("no_solution") || type == QLatin1String("error")) {
            if (type == QLatin1String("error"))
                qWarning("Solveur : %s", qPrintable(m.value("message").toString()));
            return finir(recherche, std::nullopt, 0, m.value("timeMs").toInteger(-1));
        }
    }
}

void ClientSolveurs::finir(int recherche, std::optional<Solution> solution, std::int64_t explorees,
                           std::int64_t dureeMs)
{
    auto it = enCours_.find(recherche);
    if (it == enCours_.end() || it->second.fin)
        return;
    EnCours& e = it->second;
    std::vector<Marche> marches = e.progres.marches;
    if (solution)
        marches.push_back({static_cast<int>(solution->coups.size()),
                           std::max<std::int64_t>(0, explorees - e.dansLesMarches), false});
    e.fin = FinRecherche{std::move(solution), std::move(marches), dureeMs >= 0 ? dureeMs : e.actifMs(), e.nom};
    livrer(recherche);
}

void ClientSolveurs::livrer(int recherche)
{
    auto it = enCours_.find(recherche);
    if (it == enCours_.end() || !it->second.fin || it->second.suspendue)
        return;
    EnCours& e = it->second;
    if (const std::int64_t reste = e.delaiMs - e.actifMs(); reste > 0) {
        QTimer::singleShot(std::chrono::milliseconds(reste), &garde_, [this, recherche] { livrer(recherche); });
        return;
    }
    const FinRecherche fin = std::move(*e.fin);
    const auto rappel = std::move(e.ecouteur.fin);
    liberer(e.processus, &garde_);
    enCours_.erase(it);
    if (rappel)
        rappel(fin);
}

void ClientSolveurs::suspendre(int recherche)
{
    auto it = enCours_.find(recherche);
    if (it == enCours_.end() || it->second.suspendue)
        return;
    it->second.actifAvantMs += it->second.chrono.elapsed();
    it->second.suspendue = true;
}

void ClientSolveurs::reprendre(int recherche)
{
    auto it = enCours_.find(recherche);
    if (it == enCours_.end() || !it->second.suspendue)
        return;
    it->second.chrono.restart();
    it->second.suspendue = false;
    livrer(recherche);
}

void ClientSolveurs::arreter(int recherche)
{
    auto it = enCours_.find(recherche);
    if (it == enCours_.end())
        return;
    liberer(it->second.processus, &garde_);
    enCours_.erase(it);
}

void ClientSolveurs::verifier(std::function<void(QString)> rappel)
{
    const CommandeSolveur c = commande_();
    auto* p = new QProcess(&garde_);
    auto reponse = std::make_shared<std::function<void(QString)>>(std::move(rappel)); // une seule réponse
    auto repondre = [p, reponse](const QString& nom) {
        if (!*reponse)
            return;
        const auto r = std::move(*reponse);
        *reponse = nullptr;
        p->deleteLater();
        r(nom);
    };
    p->setWorkingDirectory(c.dossier);
    p->setProcessChannelMode(QProcess::ForwardedErrorChannel);
    QObject::connect(p, &QProcess::started, p, [p] {
        p->write("{\"type\":\"version\"}\n");
        p->closeWriteChannel(); // le solveur s'arrête à la fin de son entrée
    });
    QObject::connect(p, &QProcess::finished, &garde_, [p, repondre] {
        QString nom;
        while (p->canReadLine()) {
            const QJsonObject m = message(p->readLine());
            if (m.value("type").toString() == QLatin1String("version"))
                nom = m.value("name").toString() + " (" + m.value("language").toString() + ")";
        }
        repondre(nom);
    });
    QObject::connect(p, &QProcess::errorOccurred, &garde_, [repondre](QProcess::ProcessError erreur) {
        if (erreur == QProcess::FailedToStart)
            repondre({});
    });
    QTimer::singleShot(delaiVerificationMs, p, [p] { p->kill(); }); // un solveur muet ne bloque pas l'état
    p->start(c.programme, c.arguments);
}

} // namespace rr
