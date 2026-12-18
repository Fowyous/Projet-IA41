"""Les quatre solveurs Python sur les mêmes positions, depuis ia/python :

    python -m unittest test_solveurs -v

Chaque solution doit avoir la longueur attendue (la plus courte, trouvée par le BFS)
et être rejouable avec les règles du plateau commun.
"""
import sys
import unittest
from pathlib import Path

ICI = Path(__file__).resolve().parent
for dossier in ("bfs", "dfs", "ida", "astar"):
    sys.path.insert(0, str(ICI / dossier))
sys.path.insert(0, str(ICI))

import astar
import bfs
import dfs
import IDARicochet
from plateau import LETTRES_DIR, LETTRES_ROBOT, est_but, lire_position, successeurs

# (position, longueur de la solution la plus courte)
POSITIONS = [
    ("1999 | 1B 3A 2A 4A | R:6,3 V:4,2 B:3,9 J:12,14 | cible:J-hexagone", 6),
    # Le rouge atteint la cible en 2 coups mais sans ricochet : il en faut 5.
    ("1999 | 3B 1B 4B 2A | R:14,3 V:10,8 B:9,3 J:9,2 | cible:R-cercle", 5),
    # Diagonales de 2013.
    ("2013 | 1D 3D 2D 4D | R:4,8 V:8,3 B:7,2 J:0,9 N:5,11 | cible:V-carre", 5),
    ("2013 | 1D 2C 3A 4C | R:8,2 V:7,9 B:13,6 J:5,4 N:9,9 | cible:V-triangle", 4),
    # Vortex : n'importe quel robot.
    ("1999 | 1A 2B 3A 4B | R:15,12 V:4,11 B:5,15 J:11,13 | cible:vortex", 4),
    ("2013 | 1C 2D 3B 4A | R:3,12 V:12,10 B:2,15 J:13,8 N:7,0 | cible:vortex", 6),
]


def rejouer(position, coups):
    """Rejoue des coups comme ("R", "N") ; échoue sur un coup interdit."""
    etat = position.depart
    for robot, direction in coups:
        etat = dict(successeurs(position, etat))[(LETTRES_ROBOT.index(robot),
                                                  LETTRES_DIR.index(direction))]
    return etat


def par_bfs(texte):
    return bfs.bfs(lire_position(texte)).coups


def par_dfs(texte):
    return dfs.dfs(lire_position(texte)).coups


def par_ida(texte):
    return IDARicochet.resoudre(texte)[1]


def par_astar(texte):
    return astar.a_etoile(lire_position(texte)).coups


class Solveurs(unittest.TestCase):
    def verifier(self, solveur):
        for texte, longueur in POSITIONS:
            with self.subTest(position=texte):
                coups = solveur(texte)
                self.assertEqual(len(coups), longueur)
                position = lire_position(texte)
                self.assertTrue(est_but(position, rejouer(position, coups)))

    def test_bfs(self):
        self.verifier(par_bfs)

    def test_dfs(self):
        self.verifier(par_dfs)

    def test_ida(self):
        self.verifier(par_ida)

    def test_astar(self):
        self.verifier(par_astar)


if __name__ == "__main__":
    unittest.main()
