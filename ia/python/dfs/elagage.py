"""Coupes propres au DFS d'Elio : rayons, zones de la cible et coups filtrés.

Le plateau et les règles viennent du module commun ia/python/plateau.py.
"""
from plateau import PAS, TAILLE, Etat, successeurs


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
