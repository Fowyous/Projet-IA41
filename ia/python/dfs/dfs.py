"""DFS limité et itératif. Sans argument, utilise le même protocole JSON que bfs.py."""
import json
import queue
import sys
import threading
import time
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))   # ia/python : plateau commun
from plateau import LETTRES_DIR, LETTRES_ROBOT, est_but, lire_demande, lire_position
from elagage import cible_accessible, coups_dfs, preparer_plateau


PROFONDEUR_MAX = 30
LIMITE_TEMPS = 60.0


class Resultat(NamedTuple):
    statut: str
    coups: list
    explores: int  # développements cumulés, y compris les reprises du DFS
    profondeur: int
    duree: float


def cle_etat(etat):
    """Chaque case tient dans un octet (0 à 255). Les axes tiennent dans deux."""
    dernier = 0
    if etat.dernier is not None:
        robot, direction = etat.dernier
        dernier = 1 + 4 * robot + direction
    return bytes(etat.positions) + bytes([dernier]) + etat.axes.to_bytes(2, "big")


def dfs(position, profondeur_max=PROFONDEUR_MAX, limite_temps=LIMITE_TEMPS,
        progres=None, arret=None, *, iteratif=True):
    """Chaque essai explore une branche à la fois, jusqu'à la limite choisie."""
    debut = time.monotonic()
    chemin = []
    visites = {}
    explores = 0
    profondeur_terminee = 0

    def controle():
        if arret is not None and arret.is_set():
            raise InterruptedError
        if time.monotonic() - debut >= limite_temps:
            raise TimeoutError

    def explorer(etat, profondeur, limite):
        nonlocal explores
        # Un coup peut gagner exactement à la profondeur maximale.
        if est_but(position, etat):
            return True
        if profondeur >= limite:
            return False

        reste = limite - profondeur
        if not cible_accessible(position, etat, zones, reste):
            return False

        # On réessaie un état si le nouveau chemin est plus court.
        cle = cle_etat(etat)
        if cle in visites and visites[cle] <= profondeur:
            return False
        visites[cle] = profondeur
        explores += 1
        if explores % 128 == 0:
            controle()

        for coup, suivant in coups_dfs(position, etat, rayons, zones, reste):
            chemin.append(coup)
            if explorer(suivant, profondeur + 1, limite):
                return True
            chemin.pop()  # Impasse : on revient au parent pour essayer le coup suivant.
        return False

    def resultat(statut):
        coups = []
        profondeur = profondeur_terminee
        if statut == "solution":
            for robot, direction in chemin:
                coups.append((LETTRES_ROBOT[robot], LETTRES_DIR[direction]))
            profondeur = len(coups)
        duree = time.monotonic() - debut
        return Resultat(statut, coups, explores, profondeur, duree)

    try:
        controle()
        rayons, zones = preparer_plateau(position)
        premiere_limite = 0 if iteratif else profondeur_max
        for limite in range(premiere_limite, profondeur_max + 1):
            # Les états d'un essai précédent ont désormais un coup de plus.
            visites.clear()
            controle()
            trouve = explorer(position.depart, 0, limite)
            controle()
            if trouve:
                return resultat("solution")
            profondeur_terminee = limite
            if progres and limite > 0:
                progres(limite, explores)
        return resultat("profondeur")
    except InterruptedError:
        return resultat("arret")
    except TimeoutError:
        return resultat("temps")
    except MemoryError:
        return resultat("memoire")
    finally:
        visites.clear()


dfs_iteratif = dfs


# Communication JSON adaptée des BFS du groupe.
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
            envoyer({"type": "version", "name": "DFS", "language": "Python", "protocol": 1})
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
            position = lire_demande(message)
            # Sans option, conserver l'IDDFS des anciens clients.
            iteratif = message.get("iteratif", True)
            if not isinstance(iteratif, bool):
                raise ValueError("iteratif doit être un booléen JSON")
            resultat = dfs(
                position,
                int(message.get("maxDepth", PROFONDEUR_MAX)),
                float(message.get("timeLimit", LIMITE_TEMPS)),
                lambda p, n: envoyer({"type": "progress", "depth": p, "explored": n}),
                arret, iteratif=iteratif)
        except (KeyError, ValueError, TypeError, OverflowError, RecursionError, OSError) as erreur:
            envoyer({"type": "error", "message": str(erreur)})
            continue
        commun = {"explored": resultat.explores, "depth": resultat.profondeur,
                  "timeMs": round(resultat.duree * 1000)}
        if resultat.statut == "solution":
            envoyer({"type": "solution", "moves": resultat.coups, "optimal": iteratif, **commun})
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
    r = dfs(position, progres=lambda p, n: print(f"profondeur {p} : {n} etats"))
    if r.statut == "solution":
        print(f"Solution en {len(r.coups)} coups :", " ".join(a + b for a, b in r.coups))
    else:
        print(f"Pas de solution ({r.statut})")
    print(f"{r.explores} etats, {r.duree:.2f} s")


if __name__ == "__main__":
    main()
