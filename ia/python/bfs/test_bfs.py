"""Tests du BFS, depuis ia/python/bfs :  python -m unittest test_bfs -v"""

import unittest

from bfs import bfs
from plateau import (LETTRES_DIR, LETTRES_ROBOT, N, E, S, Etat, Position,
                     est_but, glisser, lire_position, successeurs)

# Position de David Hansel (solution publiée à 24 coups sur BoardGameGeek).
BGG = "1999 | 1A 4B 3B 2B | R:14,2 V:1,2 B:13,11 J:15,0 | cible:"
COUPS_BGG = ("RE RS RO RS RE JS JO VS BS BO BN BE BS BO BS JS RO BN VN VO VS BO BS BE").split()


def rejouer(position, coups):
    """Rejoue des coups comme « RE » en refusant tout coup interdit."""
    etat = position.depart
    for coup in coups:
        voulu = (LETTRES_ROBOT.index(coup[0]), LETTRES_DIR.index(coup[1]))
        etat = dict(successeurs(position, etat))[voulu]
    return etat


class Regles(unittest.TestCase):
    def test_solution_publiee_24_coups(self):
        p = lire_position(BGG + "R-cercle")
        bleue = next(s for s in ("cercle", "triangle", "carre", "hexagone")
                     if lire_position(BGG + "B-" + s).cible == 9 * 16 + 3)
        p = lire_position(BGG + "B-" + bleue)
        self.assertTrue(est_but(p, rejouer(p, COUPS_BGG)))

    def test_diagonales(self):
        murs = [0] * 256
        for case in range(240, 256):
            murs[case] |= 1 << S
        for case in range(16):
            murs[case] |= 1 << N
        for case in range(15, 256, 16):
            murs[case] |= 1 << E
        p = Position(2013, murs, {3: (1, "\\")}, 0, (0,), Etat((0, 200)))
        # Le rouge est dévié vers le sud ; le vert (même couleur) traverse.
        self.assertEqual(glisser(p, (0, 200), 0, E)[0], 243)
        self.assertEqual(glisser(p, (200, 0), 1, E)[0], 15)
        # Arrêt sur une diagonale : coup interdit.
        self.assertIsNone(glisser(p, (0, 19), 0, E))

    def test_solution_rejouable(self):
        p = lire_position("1999 | 1B 3A 2A 4A | R:15,7 V:11,2 B:5,12 J:15,5 | cible:R-hexagone")
        r = bfs(p)
        self.assertEqual(r.statut, "solution")
        self.assertTrue(est_but(p, rejouer(p, [a + b for a, b in r.coups])))

    def test_limite_et_erreur(self):
        p = lire_position(BGG + "R-cercle")
        self.assertEqual(bfs(p, profondeur_max=1).statut, "profondeur")
        with self.assertRaises(ValueError):
            lire_position("1999 | 1A")


if __name__ == "__main__":
    unittest.main()
