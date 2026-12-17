"""Modèle de plateau utilisé par le DFS et outils de déplacement."""
import json
from pathlib import Path
from typing import NamedTuple

TAILLE = 16
LETTRES_DIR = "NESO"
LETTRES_ROBOT = "RVBJN"
COULEURS = ("rouge", "vert", "bleu", "jaune", "noir")
PAS = ((0, -1), (1, 0), (0, 1), (-1, 0))
DEPLACEMENTS = tuple(dx + TAILLE * dy for dx, dy in PAS)
CENTRE = {119, 120, 135, 136}
DOSSIER_FACES = Path(__file__).resolve().parents[2] / "logique" / "donnees" / "faces"


class Etat(NamedTuple):
    positions: tuple
    dernier: tuple | None = None
    axes: int = 0


class Position(NamedTuple):
    edition: int
    murs: list
    diagonales: dict
    cible: int
    gagnants: tuple
    depart: Etat


def _case(x, y):
    return y * TAILLE + x


def _placer(face, element):
    x, y = element["x"], element["y"]
    return (_case(x, y), _case(15-y, x),
            _case(15-x, 15-y), _case(y, 15-x))[face]


def construire_plateau(noms, dossier=DOSSIER_FACES):
    """Assemble les quatre quarts en coordonnées globales."""
    faces = [json.loads((Path(dossier) / f"{nom}.json").read_text(encoding="utf-8"))
             for nom in noms]
    if len({face["marque"] for face in faces}) != 4:
        raise ValueError("quatre marques distinctes sont nécessaires")

    murs = [0] * (TAILLE ** 2)
    diagonales, cibles = {}, {}

    def fermer(case, direction):
        murs[case] |= 1 << direction
        x, y = case % TAILLE, case // TAILLE
        dx, dy = PAS[direction]
        if 0 <= x + dx < TAILLE and 0 <= y + dy < TAILLE:
            murs[_case(x + dx, y + dy)] |= 1 << (direction ^ 2)

    for case in range(TAILLE ** 2):
        x, y = case % TAILLE, case // TAILLE
        for direction, (dx, dy) in enumerate(PAS):
            if case in CENTRE or not (0 <= x + dx < TAILLE and 0 <= y + dy < TAILLE):
                fermer(case, direction)

    for quart, face in enumerate(faces):
        for mur in face["murs"]:
            for cote in mur["cotes"]:
                fermer(_placer(quart, mur), (LETTRES_DIR.index(cote) + quart) % 4)
        for miroir in face["diagonales"]:
            # XOR 1 pour '/', XOR 3 pour '\'. Une rotation inverse la pente.
            deviation = (1 if miroir["sens"] == "/" else 3) ^ (2 * (quart % 2))
            diagonales[_placer(quart, miroir)] = COULEURS.index(miroir["couleur"]), deviation
        for cible in face["cibles"]:
            cibles[cible["couleur"], cible["forme"]] = _placer(quart, cible)
    return murs, diagonales, cibles


def lire_position(texte, dossier=DOSSIER_FACES):
    edition, quarts, robots, cible = (partie.strip() for partie in texte.split("|"))
    if edition not in ("1999", "2013"):
        raise ValueError("édition attendue : 1999 ou 2013")
    edition = int(edition)
    lettres_faces = "AB" if edition == 1999 else "ABCD"
    faces = quarts.split()
    if len(faces) != 4 or any(nom not in {i + j for i in "1234" for j in lettres_faces}
                             for nom in faces):
        raise ValueError("quatre faces valides sont attendues")
    murs, diagonales, cibles = construire_plateau(faces, dossier)
    noms = LETTRES_ROBOT[:4] if edition == 1999 else LETTRES_ROBOT
    jetons = robots.split()
    if len(jetons) != len(noms):
        raise ValueError(f"{len(noms)} robots attendus")
    positions = []
    for attendu, jeton in zip(noms, jetons):
        lettre, coordonnees = jeton.split(":")
        x, y = map(int, coordonnees.split(","))
        if lettre != attendu or not (0 <= x < TAILLE and 0 <= y < TAILLE):
            raise ValueError(f"robot mal placé : {jeton}")
        case = _case(x, y)
        if case in CENTRE or case in diagonales or case in positions:
            raise ValueError(f"case interdite : {jeton}")
        positions.append(case)

    prefixe, symbole = cible.split(":", 1)
    if prefixe != "cible":
        raise ValueError("cible attendue")
    if symbole == "vortex":
        cle = None, "vortex"
        gagnants = tuple(range(len(noms)))
    else:
        lettre, forme = symbole.split("-", 1)
        if lettre not in tuple(LETTRES_ROBOT[:4]):
            raise ValueError("couleur de cible inconnue")
        robot = LETTRES_ROBOT.index(lettre)
        cle = COULEURS[robot], forme
        gagnants = (robot,)
    if cle not in cibles:
        raise ValueError("cible absente du plateau")
    return Position(edition, murs, diagonales, cibles[cle], gagnants, Etat(tuple(positions)))


def glisser(position, positions, robot, direction):
    """Simule le trajet et repère les boucles sur les diagonales."""
    depart = case = positions[robot]
    obstacles = set(positions)
    obstacles.remove(depart)
    axes = 0
    traverses = set()
    while (case, direction) not in traverses:
        traverses.add((case, direction))
        suivante = case + DEPLACEMENTS[direction]
        if position.murs[case] & (1 << direction) or suivante in obstacles:
            if case != depart and case not in position.diagonales:
                return case, direction, axes
            break
        axes |= 1 << (direction % 2)
        case = suivante
        miroir = position.diagonales.get(case)
        if miroir is not None and miroir[0] != robot:
            direction ^= miroir[1]
    return None


def est_but(position, etat):
    for robot in position.gagnants:
        masque = 3 << (2 * robot)
        if etat.positions[robot] == position.cible and etat.axes & masque == masque:
            return True
    return False


def successeurs(position, etat):
    for robot, _ in enumerate(etat.positions):
        for direction in range(4):
            if etat.dernier == (robot, direction ^ 2):
                continue
            trajet = glisser(position, etat.positions, robot, direction)
            if trajet is None:
                continue
            case, arrivee, axes = trajet
            cases = list(etat.positions)
            cases[robot] = case
            historique = etat.axes
            if robot in position.gagnants:
                historique |= axes << (2 * robot)
            dernier = (robot, arrivee) if position.edition == 1999 else None
            yield (robot, direction), Etat(tuple(cases), dernier, historique)


def preparer_plateau(position):
    # Une diagonale peut changer la direction en cours de glissade.
    # Dans ce cas, utiliser le simulateur de glissade de ce module.
    if position.diagonales:
        return None, None
    rayons = []
    for case in range(TAILLE ** 2):
        lignes = []
        for d, (dx, dy) in enumerate(PAS):
            p, ligne = case, []
            while not (position.murs[p] & (1 << d)):
                p += dx + dy * TAILLE
                ligne.append(p)
            lignes.append((d, ligne))
        rayons.append(lignes)

    # Autoriser un arrêt partout donne un surensemble des arrivées possibles.
    # Hors de ces zones, même un robot aidé ne peut finir en 1, 2 ou 3 coups.
    zones = [{position.cible}]
    for _ in range(3):
        accessibles = zones[-1].copy()
        for case in zones[-1]:
            for direction, ligne in rayons[case]:
                accessibles.update(ligne)
        zones.append(accessibles)
    return rayons, zones


def cible_accessible(position, etat, zones, reste):
    """Le filtre géométrique porte sur les trois derniers coups en ligne droite."""
    if zones is None or reste > 3:
        return True
    for robot in position.gagnants:
        if etat.positions[robot] in zones[reste]:
            return True
    return False


def coups_dfs(position, etat, rayons, zones, reste):
    if rayons is None:
        yield from successeurs(position, etat)
        return

    positions, dernier, axes = etat
    gagnants = position.gagnants
    robots = range(len(positions))
    if reste == 1:
        robots = gagnants
    elif reste <= 4 and len(gagnants) == 1:
        # Si le robot cible doit utiliser tous les coups restants, il joue maintenant.
        robot_cible = gagnants[0]
        if positions[robot_cible] not in zones[reste - 1]:
            robots = gagnants

    for robot in robots:
        depart = positions[robot]
        for direction, ligne in rayons[depart]:
            opposee = (direction + 2) % 4
            if dernier == (robot, opposee):
                continue

            arrivee = depart
            for case in ligne:
                if case in positions:
                    break
                arrivee = case
            if arrivee == depart:
                continue
            if reste <= 4 and gagnants == (robot,) and arrivee not in zones[reste - 1]:
                continue

            nouvelles = list(positions)
            nouvelles[robot] = arrivee
            coup = (robot, direction)
            prochain = coup if position.edition == 1999 else None
            nouveaux_axes = axes
            if robot in gagnants:
                # Deux bits par robot : 1 vertical, 2 horizontal, 3 les deux.
                axe = 1 if direction in (0, 2) else 2
                nouveaux_axes |= axe << (2 * robot)
            yield coup, Etat(tuple(nouvelles), prochain, nouveaux_axes)
