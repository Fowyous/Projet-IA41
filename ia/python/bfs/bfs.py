"""Solveur BFS (recherche en largeur) : trouve une solution la plus courte.

Dans un terminal :   python bfs/bfs.py "1999 | 1A 4B 3B 2B | R:14,2 V:1,2 B:13,11 J:15,0 | cible:R-cercle"
Lancé par le jeu :   python bfs/bfs.py    (messages JSON, une ligne par message)
"""
import json
import queue
import sys
import threading
import time
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))   # ia/python : plateau commun
from plateau import LETTRES_DIR, LETTRES_ROBOT, est_but, lire_position, successeurs

PROFONDEUR_MAX = 30
LIMITE_TEMPS = 60.0      # secondes


class Resultat(NamedTuple):
    statut: str          # "solution", "aucune", "profondeur", "temps", "arret" ou "memoire"
    coups: list          # [(robot, direction), ...] en lettres
    explores: int        # nombre d'états différents rencontrés
    profondeur: int      # longueur de la solution, ou dernière profondeur terminée
    duree: float


def _chemin(parents, etat):
    """Remonte du but jusqu'au départ pour reconstituer les coups."""
    coups = []
    while parents[etat] is not None:
        etat, (robot, d) = parents[etat]
        coups.append((LETTRES_ROBOT[robot], LETTRES_DIR[d]))
    return coups[::-1]


def bfs(position, profondeur_max=PROFONDEUR_MAX, limite_temps=LIMITE_TEMPS,
        progres=None, arret=None):
    """Explore tous les états à 1 coup, puis à 2 coups, etc.

    progres(profondeur, explores) est appelé après chaque profondeur sans solution.
    arret est un threading.Event qui permet d'interrompre la recherche.
    """
    debut = time.monotonic()
    # parents sert à la fois d'ensemble des états déjà vus et de chemin de retour.
    parents = {position.depart: None}
    niveau = [position.depart]
    profondeur = 0

    def fin(statut, coups=(), longueur=None):
        return Resultat(statut, list(coups), len(parents),
                        profondeur if longueur is None else longueur,
                        time.monotonic() - debut)

    try:
        while niveau and profondeur < profondeur_max:
            suivant = []
            for i, etat in enumerate(niveau):
                if i % 256 == 0:
                    if arret is not None and arret.is_set():
                        return fin("arret")
                    if time.monotonic() - debut > limite_temps:
                        return fin("temps")
                for coup, nouvel in successeurs(position, etat):
                    if nouvel in parents:        # déjà vu par un chemin aussi court
                        continue
                    parents[nouvel] = (etat, coup)
                    # Tester le but dès la création évite de développer un niveau de plus.
                    if est_but(position, nouvel):
                        return fin("solution", _chemin(parents, nouvel), profondeur + 1)
                    suivant.append(nouvel)
            profondeur += 1
            niveau = suivant
            if progres:
                progres(profondeur, len(parents))
    except MemoryError:
        parents.clear()
        return fin("memoire")
    return fin("profondeur" if niveau else "aucune")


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
            envoyer({"type": "version", "name": "BFS", "language": "Python", "protocol": 1})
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

            resultat = bfs(
                position,
                int(message.get("maxDepth", PROFONDEUR_MAX)),
                float(message.get("timeLimit", LIMITE_TEMPS)),
                lambda p, n: envoyer({"type": "progress", "depth": p, "explored": n}),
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
    r = bfs(position, progres=lambda p, n: print(f"profondeur {p} : {n} etats"))
    if r.statut == "solution":
        print(f"Solution en {len(r.coups)} coups :", " ".join(a + b for a, b in r.coups))
    else:
        print(f"Pas de solution ({r.statut})")
    print(f"{r.explores} etats, {r.duree:.2f} s")


if __name__ == "__main__":
    main()
