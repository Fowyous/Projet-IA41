from collections import deque

class Noeud:
    def __init__(self, robots, target, goal, walls, size=16):
        self.robots = robots
        self.target = target#couleur du goal
        self.goal = goal#Position (x,y) du goal.
        self.walls = walls
        self.size = size

    def etat(self):
        return tuple(sorted(self.robots.items()))
    def __eq__(self, other):
        return isinstance(other, Noeud) and self.etat() == other.etat()
    def __hash__(self):
        return hash(self.etat())
class Solver:
    def __init__(self, verbose=False, intervalle=10000, heuristiqueApprofondie=True):
        self.verbose = verbose
        self.intervalle = intervalle
        self.noeuds_explores = 0
        self.heuristiqueApprofondie = heuristiqueApprofondie
        self.heuristiques = {}
    DIRECTIONS = {
    'E': (1, 0),
    'W': (-1, 0),
    'N': (0, -1),
    'S': (0, 1),
    }
    OPPOSE = {'E': 'W', 'W': 'E', 'N': 'S', 'S': 'N'}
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
    def calcHeuristicTotal(self, noeud):
        """
        Retourne un dictionnaire {(x,y):mouves} pour chaque carreau de la grille NxN.
        mouves c'est l'heuristique. C'est le nombre minimum de mouves necessaire pour arriver a noeud.goal en supposant que le robot peut arreter sur n'importe quelle carreau.
        Sinon None si le goal n'est pas atteignable de ce carreau
        """
        taille = noeud.size
        bloque = self.mettreCoinsBloquants(noeud.walls)
        gx, gy = noeud.goal
        distance = {(x,y): None for x in range(taille) for y in range(taille)}
        distance[(gx,gy)] = 0
        queue = deque([(gx,gy)])
        while queue:
            actuel = queue.popleft()
            for dx,dy in self.DIRECTIONS.values():
                x,y = actuel
                while True:
                    nx,ny = x+dx, y+dy
                    if not ( 0 <= nx < taille and 0 <= ny < taille):
                        break
                    if frozenset({(x,y),(nx,ny)}) in bloque:
                        break
                    x,y = nx,ny
                    if distance[(x,y)] is None:
                        distance[(x,y)] = distance[actuel] + 1
                        queue.append((x,y))
        return distance
    def calcHeuristic(self, noeud):
        """
        calcul une approctimation de h : retourne 0 si sur goal. Retourne 1 si le robot est dans la meme ligne ou colonne que le goal et sinon retourne 2
        Si l'heuristique approfondie est appliqué on utilise la valeure dans le dictionnaire fourni par calcHeuristicTotal
        """
        if self.heuristiqueApprofondie == True:
            h = self.heuristiques[noeud.robots[noeud.target]]
            return float('inf') if h is None else h
        if noeud.goal == noeud.robots[noeud.target]:
            return 0
        elif noeud.goal[0] == noeud.robots[noeud.target][0] or noeud.goal[1] == noeud.robots[noeud.target][1]:
            return 1
        return 2
    def estBloque(self, noeud,x,y ,direction):
        """vrai si le robot dans la position (x,y) est bloqué par un mur ou un robot dans la direction (N,S,E,W)"""
        nx, ny = x + self.DIRECTIONS[direction][0], y + self.DIRECTIONS[direction][1]
        # Bord du plateau
        if not (0 <= nx < noeud.size and 0 <= ny < noeud.size):
            return True

        if ((x,y,direction) in noeud.walls or
        (nx,ny, self.OPPOSE[direction]) in noeud.walls):
            return True
        return any(position == (nx, ny)
        for key, position in noeud.robots.items()
        )

    def glisser(self, noeud, robotKey, direction):
        """glisser un robot a la position (x,y) jusqu'a ce qu'il rencontre un mur et renvoi cette position
        Un robot n'est pas forcement glissé vers cette position, c'est juste un calcul de la position
        que le rebot peut avoir"""
        (x,y) = noeud.robots[robotKey]
        while not self.estBloque(noeud,x,y,direction):
            x += self.DIRECTIONS[direction][0]
            y += self.DIRECTIONS[direction][1]
        return (x,y)


    def prochainMouves(self, noeud):
        """Retourne une liste de nouveaux noeuds chaque noeud est un coup ou le rebot a change de position"""
        toReturn = []
        for robotKey,position in noeud.robots.items():
            for direction in self.DIRECTIONS:
                nouvellePosition = self.glisser(noeud, robotKey, direction)
                if nouvellePosition == noeud.robots[robotKey]:
                    continue
                nouveauxRobots = dict(noeud.robots)
                nouveauxRobots[robotKey] = nouvellePosition
                toReturn.append(Noeud(nouveauxRobots, noeud.target,noeud.goal, noeud.walls, noeud.size))
        return toReturn

    def ida_etoile(self, racine):
        """prend la racine du graphe et retourne le chemin si trouvé sinon retourne ([], -1)"""
        if (self.heuristiqueApprofondie == True):
            self.heuristiques = self.calcHeuristicTotal(racine)
        limite = self.calcHeuristic(racine)
        chemin = [racine]
        while True:
            if self.verbose:
                print(f"--- Nouvelle itération, limite f={limite} "
                      f"(noeuds explorés: {self.noeuds_explores}) ---")
            t = self.recherche(chemin, 0, limite)
            if t == -1:
                return (chemin, len(chemin)-1)
            if t == float('inf'):
                return ([], -1)
            limite = t


    def recherche(self, chemin, g, limite):
        """ retourne la limite si pas trouvé et sinon retourne -1 si trouvé"""
        self.noeuds_explores += 1
        noeud = chemin[-1]
        h = self.calcHeuristic(noeud)
        f = g + h
        if self.verbose and self.noeuds_explores % self.intervalle == 0:
            print(f"  explorés={self.noeuds_explores}  profondeur={g}  "
                  f"f={f}  limite={limite}")

        if f > limite:
            return f
        if h == 0:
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
            for robotKey, ancienne in precedent.robots.items():
                nouvelle = suivant.robots[robotKey]
                if nouvelle != ancienne:
                    dx = (nouvelle[0] > ancienne[0]) - (nouvelle[0] < ancienne[0])
                    dy = (nouvelle[1] > ancienne[1]) - (nouvelle[1] < ancienne[1])
                    mouves.append((robotKey, directionsInversee[dx,dy]))
                    break
        return mouves



