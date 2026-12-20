"""Plateau et règles de Rasende Roboter, partagés par les solveurs Python.

Ces règles reproduisent celles du modèle C++ (Plateaux::glisser et verifierSolution).
Aucun algorithme de recherche ici : BFS, DFS, A* et IDA* peuvent tous l'importer.
"""
import json
from pathlib import Path
from typing import NamedTuple

TAILLE = 16
DOSSIER_FACES = Path(__file__).resolve().parents[2] / "logique" / "donnees" / "faces"

# Directions dans le sens horaire : un quart de tour = +1.
N, E, S, O = range(4)
LETTRES_DIR = "NESO"
PAS = ((0, -1), (1, 0), (0, 1), (-1, 0))

# Les robots sont des indices, dans l'ordre de la notation.
LETTRES_ROBOT = "RVBJN"
COULEURS = ("rouge", "vert", "bleu", "jaune", "noir")

VERTICAL, HORIZONTAL = 1, 2
RICOCHET = VERTICAL | HORIZONTAL

# Déviation par une diagonale, pour les directions N, E, S, O.
DEVIATION = {"/": (E, N, O, S), "\\": (O, S, E, N)}

# Coin haut-gauche de chaque quart : haut gauche, haut droite, bas droite, bas gauche.
DECALAGES = ((0, 0), (8, 0), (8, 8), (0, 8))


class Etat(NamedTuple):
    """Un état de la recherche. Une case est l'entier y * 16 + x."""
    positions: tuple          # case de chaque robot
    dernier: tuple = None     # (robot, direction d'arrivée), seulement en 1999
    axes: int = 0             # 2 bits par robot : a roulé à la verticale / à l'horizontale


class Position(NamedTuple):
    """Tout ce qu'il faut pour résoudre une manche."""
    edition: int
    murs: list                # murs[case] : bit d levé s'il y a un mur dans la direction d
    diagonales: dict          # case -> (couleur, "/" ou "\")
    cible: int                # case de la cible
    gagnants: tuple           # robots acceptés par la cible (tous pour le vortex)
    depart: Etat


def _ajouter_mur(murs, x, y, d):
    """Un mur sépare deux cases : on le pose des deux côtés."""
    murs[y * TAILLE + x] |= 1 << d
    vx, vy = x + PAS[d][0], y + PAS[d][1]
    if 0 <= vx < TAILLE and 0 <= vy < TAILLE:
        murs[vy * TAILLE + vx] |= 1 << ((d + 2) % 4)


def _placer(x, y, place):
    """Tourne une case de la face de `place` quarts de tour, puis la décale."""
    for _ in range(place):
        x, y = 7 - y, x
    dx, dy = DECALAGES[place]
    return x + dx, y + dy


def construire_plateau(noms_faces, dossier=DOSSIER_FACES):
    """Assemble les 4 faces. Renvoie (murs, diagonales, cibles)."""
    murs = [0] * (TAILLE * TAILLE)
    diagonales, cibles = {}, {}

    for i in range(TAILLE):                      # les bords
        _ajouter_mur(murs, i, 0, N)
        _ajouter_mur(murs, i, TAILLE - 1, S)
        _ajouter_mur(murs, 0, i, O)
        _ajouter_mur(murs, TAILLE - 1, i, E)
    for x in (7, 8):                             # le bloc central
        for y in (7, 8):
            for d in range(4):
                _ajouter_mur(murs, x, y, d)

    marques = set()
    for place, nom in enumerate(noms_faces):
        face = json.loads((Path(dossier) / f"{nom}.json").read_text(encoding="utf-8"))
        marques.add(face["marque"])
        for mur in face["murs"]:
            x, y = _placer(mur["x"], mur["y"], place)
            for lettre in mur["cotes"]:
                _ajouter_mur(murs, x, y, (LETTRES_DIR.index(lettre) + place) % 4)
        for diag in face["diagonales"]:
            x, y = _placer(diag["x"], diag["y"], place)
            sens = diag["sens"]
            if place % 2:                        # un quart de tour inverse la pente
                sens = "\\" if sens == "/" else "/"
            diagonales[y * TAILLE + x] = (COULEURS.index(diag["couleur"]), sens)
        for cible in face["cibles"]:
            x, y = _placer(cible["x"], cible["y"], place)
            cibles[(cible["couleur"], cible["forme"])] = y * TAILLE + x

    if len(marques) != 4:
        raise ValueError("deux faces ont la même marque : plateau impossible")
    return murs, diagonales, cibles


def lire_position(texte, dossier=DOSSIER_FACES):
    """Lit la notation « 1999 | 1B 3A 2A 4A | R:15,7 ... | cible:R-hexagone »."""
    parties = [p.strip() for p in texte.split("|")]
    if len(parties) != 4 or parties[0] not in ("1999", "2013"):
        raise ValueError("notation attendue : édition | 4 faces | robots | cible")
    edition = int(parties[0])
    faces = parties[1].split()
    valides = "AB" if edition == 1999 else "ABCD"
    if len(faces) != 4 or any(
            len(f) != 2 or f[0] not in "1234" or f[1] not in valides for f in faces):
        raise ValueError("4 faces valides pour cette édition sont attendues")
    murs, diagonales, cibles = construire_plateau(faces, dossier)

    robots = parties[2].split()
    attendus = 4 if edition == 1999 else 5
    if len(robots) != attendus:
        raise ValueError(f"{attendus} robots attendus en {edition}")
    positions = []
    for lettre, robot in zip(LETTRES_ROBOT, robots):
        nom, coordonnees = robot.split(":")
        x, y = (int(v) for v in coordonnees.split(","))
        case = y * TAILLE + x
        if nom != lettre or not (0 <= x < TAILLE and 0 <= y < TAILLE):
            raise ValueError(f"robot mal écrit : {robot}")
        if case in positions or case in diagonales or (x in (7, 8) and y in (7, 8)):
            raise ValueError(f"case interdite pour le robot {robot}")
        positions.append(case)

    if not parties[3].startswith("cible:"):
        raise ValueError("cible attendue : cible:B-triangle ou cible:vortex")
    nom = parties[3][len("cible:"):]
    if nom == "vortex":
        symbole, gagnants = (None, "vortex"), tuple(range(attendus))
    else:
        lettre, _, forme = nom.partition("-")
        if len(lettre) != 1 or lettre not in "RVBJ":
            raise ValueError(f"cible inconnue : {nom}")
        robot = LETTRES_ROBOT.index(lettre)
        symbole, gagnants = (COULEURS[robot], forme), (robot,)
    if symbole not in cibles:
        raise ValueError(f"cible absente de ce plateau : {nom}")

    return Position(edition, murs, diagonales, cibles[symbole], gagnants,
                    Etat(tuple(positions)))



def lire_plateau(plateau):
    """Lit un plateau envoyé en entier par le jeu (Atelier : plateau modifié, sans notation).

    {"edition": 1999, "walls": [256 masques, bit d = mur dans la direction d],
     "diagonals": [{"x": 3, "y": 5, "robot": "V", "sens": "/"}],
     "robots": [[x, y], ...] dans l'ordre R V B J (N),
     "target": {"x": 9, "y": 4, "robot": "R"}}   robot null : vortex
    """
    if not isinstance(plateau, dict) or plateau.get("edition") not in (1999, 2013):
        raise ValueError("plateau invalide : édition 1999 ou 2013 attendue")
    edition = plateau["edition"]

    def case_de(x, y):
        if not (isinstance(x, int) and isinstance(y, int) and 0 <= x < TAILLE and 0 <= y < TAILLE):
            raise ValueError(f"case hors du plateau : {x},{y}")
        return y * TAILLE + x

    masques = plateau.get("walls")
    if not isinstance(masques, list) or len(masques) != TAILLE * TAILLE \
            or any(not isinstance(m, int) or not 0 <= m < 16 for m in masques):
        raise ValueError("plateau invalide : 256 masques de murs attendus")
    murs = [0] * (TAILLE * TAILLE)
    for case, masque in enumerate(masques):      # posés des deux côtés, comme les faces
        for d in range(4):
            if masque >> d & 1:
                _ajouter_mur(murs, case % TAILLE, case // TAILLE, d)
    for i in range(TAILLE):                      # les bords, même s'ils manquent
        _ajouter_mur(murs, i, 0, N)
        _ajouter_mur(murs, i, TAILLE - 1, S)
        _ajouter_mur(murs, 0, i, O)
        _ajouter_mur(murs, TAILLE - 1, i, E)

    diagonales = {}
    for diag in plateau.get("diagonals", []):
        if diag.get("robot") not in tuple(LETTRES_ROBOT) or diag.get("sens") not in ("/", "\\"):
            raise ValueError(f"diagonale invalide : {diag}")
        diagonales[case_de(diag.get("x"), diag.get("y"))] = (LETTRES_ROBOT.index(diag["robot"]), diag["sens"])

    robots = plateau.get("robots")
    attendus = 4 if edition == 1999 else 5
    if not isinstance(robots, list) or len(robots) != attendus:
        raise ValueError(f"{attendus} robots attendus en {edition}")
    positions = []
    for lettre, robot in zip(LETTRES_ROBOT, robots):
        if not isinstance(robot, list) or len(robot) != 2:
            raise ValueError(f"robot mal écrit : {robot}")
        case = case_de(*robot)
        if case in positions or case in diagonales or (robot[0] in (7, 8) and robot[1] in (7, 8)):
            raise ValueError(f"case interdite pour le robot {lettre}")
        positions.append(case)

    cible = plateau.get("target")
    if not isinstance(cible, dict):
        raise ValueError("cible absente")
    if cible.get("robot") is None:
        gagnants = tuple(range(attendus))
    elif cible["robot"] in tuple("RVBJ"):
        gagnants = (LETTRES_ROBOT.index(cible["robot"]),)
    else:
        raise ValueError(f"cible invalide : {cible}")
    return Position(edition, murs, diagonales, case_de(cible.get("x"), cible.get("y")), gagnants,
                    Etat(tuple(positions)))


def lire_demande(message):
    """La position d'une demande « solve » : sa notation, ou le plateau entier."""
    if "board" in message:
        return lire_plateau(message["board"])
    if not isinstance(message.get("position"), str):
        raise ValueError("position absente ou invalide")
    return lire_position(message["position"])

def glisser(position, positions, robot, d):
    """Fait glisser un robot.

    Renvoie (case d'arrivée, direction d'arrivée, axes parcourus),
    ou None si le coup est interdit.
    """
    murs, diagonales = position.murs, position.diagonales
    depart = case = positions[robot]
    autres = {c for i, c in enumerate(positions) if i != robot}
    axes = 0
    for _ in range(TAILLE * TAILLE * 4 + 1):
        if murs[case] >> d & 1:
            break
        suivante = case + PAS[d][0] + PAS[d][1] * TAILLE
        if suivante in autres:
            break
        axes |= VERTICAL if d in (N, S) else HORIZONTAL
        case = suivante
        diagonale = diagonales.get(case)
        if diagonale and diagonale[0] != robot:  # sa propre couleur : il traverse
            d = DEVIATION[diagonale[1]][d]
    else:
        return None                              # tourne en rond entre des diagonales
    if case == depart or case in diagonales:     # immobile, ou arrêt sur une diagonale
        return None
    return case, d, axes


def successeurs(position, etat):
    """Génère les couples (coup, nouvel état), avec coup = (robot, direction)."""
    for robot in range(len(etat.positions)):
        for d in range(4):
            # 1999 : pas de demi-tour immédiat avec le même robot.
            if etat.dernier == (robot, (d + 2) % 4):
                continue
            resultat = glisser(position, etat.positions, robot, d)
            if resultat is None:
                continue
            case, arrivee, axes_du_coup = resultat
            positions = etat.positions[:robot] + (case,) + etat.positions[robot + 1:]
            dernier = (robot, arrivee) if position.edition == 1999 else None
            axes = etat.axes
            # Les axes ne comptent que pour les robots qui peuvent gagner : ne pas
            # les noter pour les autres évite de distinguer des états équivalents.
            if robot in position.gagnants:
                axes |= axes_du_coup << (2 * robot)
            yield (robot, d), Etat(positions, dernier, axes)


def est_but(position, etat):
    """Un robot accepté est sur la cible et a roulé sur les deux axes (ricochet)."""
    return any(etat.positions[r] == position.cible
               and etat.axes >> (2 * r) & RICOCHET == RICOCHET
               for r in position.gagnants)
