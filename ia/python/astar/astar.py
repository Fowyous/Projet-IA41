"""Solveur A* : trouve une solution la plus courte en développant peu d'états.

Dans un terminal :   python astar/astar.py "1999 | 1B 3A 2A 4A | R:15,7 V:11,2 B:5,12 J:15,5 | cible:R-hexagone"
Lancé par le jeu :   python astar/astar.py    (messages JSON, une ligne par message, comme bfs.py)

État : celui du plateau commun (positions, dernier coup en 1999, axes de chaque robot gagnant).
f = g + h, avec g le nombre de coups joués et h une estimation qui ne surestime jamais :
  h = 0 sur le but ; 2 si le robot est sur la cible sans ricochet (il doit repartir puis revenir) ;
  sinon la carte des distances du « jeu simplifié » où le robot gagnant, seul, peut s'arrêter
  sur n'importe quelle case de sa glissade (sauf une diagonale). Une case d'où la cible est
  inaccessible même ainsi vaut l'infini : l'état est abandonné.
File de priorité : f croissant, puis g décroissant (le plus avancé d'abord), puis ordre d'arrivée.
Le but est testé quand l'état sort de la file : la solution est alors la plus courte.
"""
import heapq
import json
import queue
import sys
import threading
import time
from collections import deque
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))   # ia/python : plateau commun
from plateau import (DEVIATION, LETTRES_DIR, LETTRES_ROBOT, PAS, TAILLE, est_but,
                     lire_position, successeurs)

PROFONDEUR_MAX = 30
LIMITE_TEMPS = 60.0      # secondes
INFINI = float("inf")


class Resultat(NamedTuple):
    statut: str          # "solution", "aucune", "profondeur", "temps", "arret" ou "memoire"
    coups: list          # [(robot, direction), ...] en lettres
    explores: int        # nombre d'états développés
    profondeur: int      # longueur de la solution, ou plus grand f atteint
    duree: float


def carte_des_distances(position, robot):
    """Nombre minimal de coups du jeu simplifié pour amener `robot` sur la cible, case par case.

    BFS à l'envers depuis la cible : une glissade se parcourt dans les deux sens, diagonales
    comprises. None : cible inaccessible depuis cette case. Les diagonales n'ont pas de valeur
    (aucun robot ne s'y arrête).
    """
    distance = [None] * (TAILLE * TAILLE)
    distance[position.cible] = 0
    file = deque([position.cible])
    while file:
        depart = file.popleft()
        for d0 in range(4):
            case, d, vus = depart, d0, set()
            while (case, d) not in vus:          # une glissade peut tourner en rond
                vus.add((case, d))
                if position.murs[case] >> d & 1:
                    break
                case += PAS[d][0] + PAS[d][1] * TAILLE
                diagonale = position.diagonales.get(case)
                if diagonale is not None:
                    if diagonale[0] != robot:
                        d = DEVIATION[diagonale[1]][d]
                    continue
                if distance[case] is None:
                    distance[case] = distance[depart] + 1
                    file.append(case)
    return distance


def heuristique(position, cartes, etat):
    if est_but(position, etat):
        return 0
    meilleure = INFINI
    for robot, carte in cartes.items():
        h = carte[etat.positions[robot]]
        if h == 0:
            h = 2                                # sur la cible sans ricochet
        meilleure = min(meilleure, INFINI if h is None else h)
    return meilleure


def _chemin(parents, etat):
    coups = []
    while parents[etat] is not None:
        etat, (robot, d) = parents[etat]
        coups.append((LETTRES_ROBOT[robot], LETTRES_DIR[d]))
    return coups[::-1]


def a_etoile(position, profondeur_max=PROFONDEUR_MAX, limite_temps=LIMITE_TEMPS,
             progres=None, arret=None):
    """progres(f, explores) est appelé quand f augmente ; arret est un threading.Event."""
    debut = time.monotonic()
    cartes = {r: carte_des_distances(position, r) for r in position.gagnants}
    depart = position.depart
    meilleur_g = {depart: 0}
    parents = {depart: None}
    tas = [(heuristique(position, cartes, depart), 0, 0, depart)]
    arrivees = explores = f_max = 0

    def fin(statut, coups=(), longueur=None):
        return Resultat(statut, list(coups), explores,
                        f_max if longueur is None else longueur, time.monotonic() - debut)

    if tas[0][0] == INFINI:
        return fin("aucune")
    try:
        while tas:
            f, moins_g, _, etat = heapq.heappop(tas)
            g = -moins_g
            if g > meilleur_g[etat]:
                continue                         # entrée périmée : un chemin plus court a suivi
            if est_but(position, etat):
                return fin("solution", _chemin(parents, etat), g)
            explores += 1
            if explores % 256 == 0:
                if arret is not None and arret.is_set():
                    return fin("arret")
                if time.monotonic() - debut > limite_temps:
                    return fin("temps")
            if f > f_max:
                f_max = f
                if progres:
                    progres(f, explores)
            if g >= profondeur_max:
                continue
            for coup, suivant in successeurs(position, etat):
                g2 = g + 1
                if meilleur_g.get(suivant, INFINI) <= g2:
                    continue                     # déjà atteint par un chemin aussi court
                h2 = heuristique(position, cartes, suivant)
                if h2 == INFINI:
                    continue                     # la cible est hors de portée
                meilleur_g[suivant] = g2
                parents[suivant] = (etat, coup)
                arrivees += 1
                heapq.heappush(tas, (g2 + h2, -g2, arrivees, suivant))
    except MemoryError:
        meilleur_g.clear()
        parents.clear()
        return fin("memoire")
    return fin("profondeur" if any(g >= profondeur_max for g in meilleur_g.values()) else "aucune")


def envoyer(message):
    print(json.dumps(message), flush=True)


def _lire_entree(demandes):
    """Fil de lecture : permet de recevoir « stop » pendant une recherche."""
    arret = threading.Event()
    for ligne in sys.stdin:
        if not ligne.strip():
            continue
        try:
            message = json.loads(ligne)
            genre = message.get("type")
        except (ValueError, AttributeError):
            envoyer({"type": "error", "message": "message JSON illisible"})
            continue
        if genre == "stop":
            arret.set()
        elif genre == "solve":
            arret = threading.Event()
            demandes.put((message, arret))
        elif genre == "version":
            envoyer({"type": "version", "name": "A*", "language": "Python", "protocol": 1})
        else:
            envoyer({"type": "error", "message": f"type inconnu : {genre}"})
    demandes.put(None)


def servir():
    """Boucle du protocole JSON avec le jeu."""
    demandes = queue.Queue()
    threading.Thread(target=_lire_entree, args=(demandes,), daemon=True).start()
    while (demande := demandes.get()) is not None:
        message, arret = demande
        try:
            if not isinstance(message.get("position"), str):
                raise ValueError("position absente ou invalide")
            position = lire_position(message["position"])
            resultat = a_etoile(
                position,
                int(message.get("maxDepth", PROFONDEUR_MAX)),
                float(message.get("timeLimit", LIMITE_TEMPS)),
                lambda f, n: envoyer({"type": "progress", "depth": f, "explored": n}),
                arret)
        except (KeyError, ValueError, TypeError, OSError) as erreur:
            envoyer({"type": "error", "message": str(erreur)})
            continue
        commun = {"explored": resultat.explores, "depth": resultat.profondeur,
                  "timeMs": round(resultat.duree * 1000)}
        if resultat.statut == "solution":
            envoyer({"type": "solution", "moves": resultat.coups, "optimal": True, **commun})
        else:
            envoyer({"type": "no_solution", "reason": resultat.statut, **commun})


def main():
    if len(sys.argv) < 2:
        servir()
        return
    try:
        position = lire_position(sys.argv[1])
    except (ValueError, OSError) as erreur:
        sys.exit(f"Erreur : {erreur}")
    r = a_etoile(position, progres=lambda f, n: print(f"f = {f} : {n} etats developpes"))
    if r.statut == "solution":
        print(f"Solution en {len(r.coups)} coups :", " ".join(a + b for a, b in r.coups))
    else:
        print(f"Pas de solution ({r.statut})")
    print(f"{r.explores} etats developpes, {r.duree:.2f} s")


if __name__ == "__main__":
    main()
