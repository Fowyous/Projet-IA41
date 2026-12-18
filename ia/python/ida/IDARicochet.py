"""IDA* de Fowyous, complété pour suivre toutes les règles du jeu.

Dans un terminal :   python ida/IDARicochet.py "1999 | 1B 3A 2A 4A | R:15,7 V:11,2 B:5,12 J:15,5 | cible:R-hexagone"
Lancé par le jeu :   python ida/IDARicochet.py    (messages JSON, une ligne par message, comme bfs.py)
"""
import json
import queue
import sys
import threading
import time
from collections import deque
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))   # ia/python : plateau commun
from plateau import LETTRES_DIR, LETTRES_ROBOT, TAILLE, lire_demande, lire_position


class Noeud:
    def __init__(self, robots, target, goal, walls, size=16,
                 diagonales=None, edition=2013, gagnants=None, dernier=None, axes=None, coup=None):
        self.robots = robots
        self.target = target#couleur du goal
        self.goal = goal#Position (x,y) du goal.
        self.walls = walls
        self.size = size
        # Ajouts pour suivre toutes les règles :
        self.diagonales = diagonales or {}  # (x,y) -> (couleur, "/" ou "\") ; un robot de cette couleur la traverse
        self.edition = edition              # 1999 : pas de retour immédiat du même robot
        self.gagnants = gagnants or [target]  # robots acceptés par la cible (tous pour le vortex)
        self.dernier = dernier              # (robot, direction d'arrivée) du dernier coup, en 1999
        self.axes = axes or {}              # robot -> 1 s'il a roulé à la verticale, 2 à l'horizontale, 3 les deux
        self.coup = coup                    # (robot, direction) qui a mené à ce noeud

    def etat(self):
        return (tuple(sorted(self.robots.items())), self.dernier, tuple(sorted(self.axes.items())))
    def __eq__(self, other):
        return isinstance(other, Noeud) and self.etat() == other.etat()
    def __hash__(self):
        return hash(self.etat())
class Arret(Exception):
    """Recherche interrompue : demande d'arrêt, temps ou profondeur dépassés."""


class Solver:
    def __init__(self, verbose=False, intervalle=10000, heuristiqueApprofondie=True,
                 profondeurMax=30, limiteTemps=60.0, arret=None, progres=None):
        self.verbose = verbose
        self.intervalle = intervalle
        self.noeuds_explores = 0
        self.heuristiqueApprofondie = heuristiqueApprofondie
        self.heuristiques = {}
        # Ajouts pour être lancé par le jeu :
        self.profondeurMax = profondeurMax
        self.limiteTemps = limiteTemps
        self.arret = arret                  # threading.Event : demande d'arrêt du jeu
        self.progres = progres              # progres(limite, noeuds_explores) après chaque itération
        self.statut = None                  # "solution", "aucune", "profondeur", "temps" ou "arret"
        self.debut = None
    DIRECTIONS = {
    'E': (1, 0),
    'W': (-1, 0),
    'N': (0, -1),
    'S': (0, 1),
    }
    OPPOSE = {'E': 'W', 'W': 'E', 'N': 'S', 'S': 'N'}
    VERTICAL, HORIZONTAL = 1, 2
    RICOCHET = VERTICAL | HORIZONTAL
    # Une diagonale d'une autre couleur dévie le robot d'un quart de tour.
    DEVIATION = {'/': {'N': 'E', 'E': 'N', 'S': 'W', 'W': 'S'},
                 '\\': {'N': 'W', 'W': 'N', 'S': 'E', 'E': 'S'}}
    def mettreCoinsBloquants(self,walls):
        """
        Convertit un mur(x,y,cote) vers un set de deux murs adjascents bloqué
        un mur sur le cote N de (x,y) bloque le mouvement entre (x,y) et (x,y-1)
        """
        bloque = set()
        for x,y, cote in walls:
            dx, dy = self.DIRECTIONS[cote]
            bloque.add(frozenset({(x,y), (x+dx,y+dy)}))
        return bloque
    def calcHeuristicTotal(self, noeud, couleur=None):
        """
        Retourne un dictionnaire {(x,y):mouves} pour chaque carreau de la grille NxN.
        mouves c'est l'heuristique. C'est le nombre minimum de mouves necessaire pour arriver a noeud.goal en supposant que le robot peut arreter sur n'importe quelle carreau.
        Sinon None si le goal n'est pas atteignable de ce carreau
        Avec des diagonales, la carte dépend de la couleur du robot : il traverse celles de sa couleur.
        Une glissade se parcourt dans les deux sens (miroir), donc on peut la suivre depuis le goal.
        Le robot ne peut pas s'arrêter sur une diagonale : ces cases ne reçoivent pas de valeur.
        """
        taille = noeud.size
        bloque = self.mettreCoinsBloquants(noeud.walls)
        gx, gy = noeud.goal
        distance = {(x,y): None for x in range(taille) for y in range(taille)}
        distance[(gx,gy)] = 0
        queue = deque([(gx,gy)])
        while queue:
            actuel = queue.popleft()
            for direction in self.DIRECTIONS:
                x,y = actuel
                vus = set()  # une glissade peut tourner en rond entre des diagonales
                while (x, y, direction) not in vus:
                    vus.add((x, y, direction))
                    dx, dy = self.DIRECTIONS[direction]
                    nx,ny = x+dx, y+dy
                    if not ( 0 <= nx < taille and 0 <= ny < taille):
                        break
                    if frozenset({(x,y),(nx,ny)}) in bloque:
                        break
                    x,y = nx,ny
                    diagonale = noeud.diagonales.get((x, y))
                    if diagonale is not None:
                        if diagonale[0] != couleur:
                            direction = self.DEVIATION[diagonale[1]][direction]
                        continue  # pas d'arrêt sur une diagonale
                    if distance[(x,y)] is None:
                        distance[(x,y)] = distance[actuel] + 1
                        queue.append((x,y))
        return distance
    def calcHeuristic(self, noeud):
        """
        calcul une approctimation de h : retourne 0 si sur goal. Retourne 1 si le robot est dans la meme ligne ou colonne que le goal et sinon retourne 2
        Si l'heuristique approfondie est appliqué on utilise la valeure dans le dictionnaire fourni par calcHeuristicTotal
        """
        if self.estBut(noeud):
            return 0
        if self.heuristiqueApprofondie == True:
            valeurs = []
            for robotKey in noeud.gagnants:
                h = self.heuristiques[robotKey][noeud.robots[robotKey]]
                if h == 0:
                    h = 2  # sur le goal sans ricochet : il doit repartir puis revenir
                valeurs.append(float('inf') if h is None else h)
            return min(valeurs)
        if noeud.goal in (noeud.robots[k] for k in noeud.gagnants):
            return 2  # sur le goal sans ricochet
        if any(noeud.goal[0] == noeud.robots[k][0] or noeud.goal[1] == noeud.robots[k][1]
               for k in noeud.gagnants) or noeud.diagonales:
            return 1  # une diagonale peut amener le robot sur le goal en un seul coup
        return 2

    def estBut(self, noeud):
        """Un robot accepté est sur le goal et a roulé sur les deux axes (ricochet)."""
        return any(noeud.robots[k] == noeud.goal and noeud.axes.get(k, 0) == self.RICOCHET
                   for k in noeud.gagnants)
    def estBloque(self, noeud,x,y ,direction, robotKey=None):
        """vrai si le robot dans la position (x,y) est bloqué par un mur ou un robot dans la direction (N,S,E,W)
        robotKey : le robot qui glisse, qui a quitté sa case de départ et ne se bloque pas lui-même"""
        nx, ny = x + self.DIRECTIONS[direction][0], y + self.DIRECTIONS[direction][1]
        # Bord du plateau
        if not (0 <= nx < noeud.size and 0 <= ny < noeud.size):
            return True

        if ((x,y,direction) in noeud.walls or
        (nx,ny, self.OPPOSE[direction]) in noeud.walls):
            return True
        return any(position == (nx, ny)
        for key, position in noeud.robots.items() if key != robotKey
        )

    def glisser(self, noeud, robotKey, direction, details=False):
        """glisser un robot a la position (x,y) jusqu'a ce qu'il rencontre un mur et renvoi cette position
        Un robot n'est pas forcement glissé vers cette position, c'est juste un calcul de la position
        que le rebot peut avoir
        Une diagonale d'une autre couleur le dévie. Avec details=True, renvoie
        ((x,y), direction d'arrivée, axes parcourus), ou None si la glissade tourne en rond."""
        (x,y) = noeud.robots[robotKey]
        axes = 0
        vus = set()
        while not self.estBloque(noeud,x,y,direction, robotKey):
            if (x, y, direction) in vus:
                return None  # boucle entre des diagonales : coup impossible
            vus.add((x, y, direction))
            axes |= self.VERTICAL if direction in ('N', 'S') else self.HORIZONTAL
            x += self.DIRECTIONS[direction][0]
            y += self.DIRECTIONS[direction][1]
            diagonale = noeud.diagonales.get((x, y))
            if diagonale is not None and diagonale[0] != robotKey:
                direction = self.DEVIATION[diagonale[1]][direction]
        if details:
            return (x, y), direction, axes
        return (x,y)


    def prochainMouves(self, noeud):
        """Retourne une liste de nouveaux noeuds chaque noeud est un coup ou le rebot a change de position"""
        toReturn = []
        for robotKey,position in noeud.robots.items():
            for direction in self.DIRECTIONS:
                # 1999 : le même robot ne repart pas aussitôt d'où il vient.
                if noeud.edition == 1999 and noeud.dernier == (robotKey, self.OPPOSE[direction]):
                    continue
                resultat = self.glisser(noeud, robotKey, direction, details=True)
                if resultat is None:
                    continue
                nouvellePosition, arrivee, axesCoup = resultat
                if nouvellePosition == noeud.robots[robotKey]:
                    continue
                if nouvellePosition in noeud.diagonales:
                    continue  # un robot ne s'arrête jamais sur une diagonale
                nouveauxRobots = dict(noeud.robots)
                nouveauxRobots[robotKey] = nouvellePosition
                nouveauxAxes = dict(noeud.axes)
                if robotKey in noeud.gagnants:
                    nouveauxAxes[robotKey] = nouveauxAxes.get(robotKey, 0) | axesCoup
                dernier = (robotKey, arrivee) if noeud.edition == 1999 else None
                toReturn.append(Noeud(nouveauxRobots, noeud.target,noeud.goal, noeud.walls, noeud.size,
                                      noeud.diagonales, noeud.edition, noeud.gagnants, dernier,
                                      nouveauxAxes, (robotKey, direction)))
        return toReturn

    def ida_etoile(self, racine):
        """prend la racine du graphe et retourne le chemin si trouvé sinon retourne ([], -1)"""
        self.debut = time.monotonic()
        if (self.heuristiqueApprofondie == True):
            self.heuristiques = {k: self.calcHeuristicTotal(racine, k) for k in racine.gagnants}
        limite = self.calcHeuristic(racine)
        chemin = [racine]
        if limite == float('inf'):
            self.statut = "aucune"  # le goal est hors de portée, même en s'arrêtant n'importe où
            return ([], -1)
        try:
            while True:
                if limite > self.profondeurMax:
                    self.statut = "profondeur"
                    return ([], -1)
                if self.verbose:
                    print(f"--- Nouvelle itération, limite f={limite} "
                          f"(noeuds explorés: {self.noeuds_explores}) ---")
                t = self.recherche(chemin, 0, limite)
                if t == -1:
                    self.statut = "solution"
                    return (chemin, len(chemin)-1)
                if t == float('inf'):
                    self.statut = "aucune"
                    return ([], -1)
                if self.progres:
                    self.progres(limite, self.noeuds_explores)
                limite = t
        except Arret as raison:
            self.statut = str(raison)
            return ([], -1)


    def recherche(self, chemin, g, limite):
        """ retourne la limite si pas trouvé et sinon retourne -1 si trouvé"""
        self.noeuds_explores += 1
        if self.noeuds_explores % 256 == 0:
            if self.arret is not None and self.arret.is_set():
                raise Arret("arret")
            if time.monotonic() - self.debut > self.limiteTemps:
                raise Arret("temps")
        noeud = chemin[-1]
        h = self.calcHeuristic(noeud)
        f = g + h
        if self.verbose and self.noeuds_explores % self.intervalle == 0:
            print(f"  explorés={self.noeuds_explores}  profondeur={g}  "
                  f"f={f}  limite={limite}")

        if f > limite:
            return f
        if self.estBut(noeud):
            return -1 # trouvé
        minimum = float('inf')
        for successeur in self.prochainMouves(noeud):
            if successeur not in chemin:
                chemin.append(successeur)
                t = self.recherche(chemin, g + 1, limite)
                if t == -1:
                    return -1 #trouvé
                if t < minimum:
                    minimum = t
                chemin.pop()
        return minimum
    def cheminVersDirections(self, chemin):
        """
        Convertir une liste de noeuds (le chemin) en une liste de mouves (robot, derection).
        Exemple : [("R", "N"), ("G", "W")]
        """
        directionsInversee = {v:k for k,v in self.DIRECTIONS.items()}
        mouves = []
        for precedent, suivant in zip(chemin, chemin[1:]):
            if suivant.coup is not None:
                mouves.append(suivant.coup)  # direction de départ, même si une diagonale l'a dévié
                continue
            for robotKey, ancienne in precedent.robots.items():

                nouvelle = suivant.robots[robotKey]
                if nouvelle != ancienne:
                    dx = (nouvelle[0] > ancienne[0]) - (nouvelle[0] < ancienne[0])
                    dy = (nouvelle[1] > ancienne[1]) - (nouvelle[1] < ancienne[1])
                    mouves.append((robotKey, directionsInversee[dx,dy]))
                    break
        return mouves





# ---------------------------------------------------------------------------
# Entrée depuis la notation du jeu, et dialogue JSON (même protocole que bfs.py)
# ---------------------------------------------------------------------------

LETTRE_DIRECTION = {'N': 'N', 'E': 'E', 'S': 'S', 'W': 'O'}  # W de ce solveur = O du jeu


def noeudDepuisPosition(position):
    """Construit la racine à partir d'une position lue par plateau.lire_position."""
    def xy(case):
        return (case % TAILLE, case // TAILLE)

    walls = set()
    for case, bits in enumerate(position.murs):
        for d in range(4):
            if bits >> d & 1:
                walls.add(xy(case) + ("NESW"[d],))
    robots = {LETTRES_ROBOT[i]: xy(case) for i, case in enumerate(position.depart.positions)}
    diagonales = {xy(case): (LETTRES_ROBOT[couleur], sens)
                  for case, (couleur, sens) in position.diagonales.items()}
    gagnants = [LETTRES_ROBOT[r] for r in position.gagnants]
    return Noeud(robots, gagnants[0], xy(position.cible), walls, TAILLE,
                 diagonales, position.edition, gagnants)


def resoudre(texte, profondeurMax=30, limiteTemps=60.0, arret=None, progres=None):
    """Renvoie (solver, coups) avec coups = [("R", "N"), ...] dans les lettres du jeu.

    texte : la notation, ou une position déjà lue (plateau envoyé en entier par le jeu)."""
    solver = Solver(profondeurMax=profondeurMax, limiteTemps=limiteTemps,
                    arret=arret, progres=progres)
    position = lire_position(texte) if isinstance(texte, str) else texte
    chemin, _ = solver.ida_etoile(noeudDepuisPosition(position))
    coups = [(r, LETTRE_DIRECTION[d]) for r, d in solver.cheminVersDirections(chemin)]
    return solver, coups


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
            envoyer({"type": "version", "name": "IDA*", "language": "Python", "protocol": 1})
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
            solver, coups = resoudre(
                lire_demande(message),
                int(message.get("maxDepth", 30)),
                float(message.get("timeLimit", 60.0)),
                arret,
                lambda p, n: envoyer({"type": "progress", "depth": p, "explored": n}))
        except (KeyError, ValueError, TypeError, OSError) as erreur:
            envoyer({"type": "error", "message": str(erreur)})
            continue
        commun = {"explored": solver.noeuds_explores, "depth": len(coups),
                  "timeMs": round((time.monotonic() - solver.debut) * 1000)}
        if solver.statut == "solution":
            envoyer({"type": "solution", "moves": [list(c) for c in coups], "optimal": True, **commun})
        else:
            envoyer({"type": "no_solution", "reason": solver.statut, **commun})


def main():
    if len(sys.argv) < 2:
        servir()
        return
    try:
        solver, coups = resoudre(sys.argv[1])
    except (ValueError, OSError) as erreur:
        sys.exit(f"Erreur : {erreur}")
    if solver.statut == "solution":
        print(f"Solution en {len(coups)} coups :", " ".join(r + d for r, d in coups))
    else:
        print(f"Pas de solution ({solver.statut})")
    print(f"{solver.noeuds_explores} noeuds explores, {time.monotonic() - solver.debut:.2f} s")


if __name__ == "__main__":
    main()
