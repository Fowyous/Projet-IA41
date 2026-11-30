# Genere donnees/src/faces_donnees.cpp a partir de donnees/faces/*.json (16 faces, sources dans SOURCES.md).
# A relancer seulement si un fichier de face change : le .cpp genere est versionne.
# Aucun accent dans ce fichier : PowerShell 5 lit mal l'UTF-8 sans BOM.
# Usage (depuis le dossier logique) : powershell -ExecutionPolicy Bypass -File outils\generer_faces.ps1
$ErrorActionPreference = "Stop"
$racine = Split-Path -Parent $PSScriptRoot
$dossier = Join-Path $racine "donnees\faces"
$sortie = Join-Path $racine "donnees\src\faces_donnees.cpp"

$couleurs = @{ rouge = "ROUGE"; vert = "VERT"; bleu = "BLEU"; jaune = "JAUNE"; noir = "NOIR" }
$formes = @{ cercle = "CERCLE"; triangle = "TRIANGLE"; carre = "CARRE"; hexagone = "HEXAGONE"; vortex = "VORTEX" }
$bits = @{ N = 1; E = 2; S = 4; O = 8 }
$utf8 = New-Object System.Text.UTF8Encoding $false

function Get-Valeur($table, $cle, $quoi, $id) {
    if (-not $table.ContainsKey($cle)) { throw "Face ${id} : $quoi inconnu(e) : '$cle'" }
    return $table[$cle]
}

$faces = New-Object System.Collections.Generic.List[string]
foreach ($q in 1..4) {
    foreach ($cote in "A", "B", "C", "D") {
        $id = "$q$cote"
        $j = [System.IO.File]::ReadAllText((Join-Path $dossier "$id.json"), $utf8) | ConvertFrom-Json
        if ($j.id -ne $id) { throw "Fichier $id.json : id '$($j.id)' inattendu" }

        $editions = ($j.editions | ForEach-Object { "Edition::E$_" }) -join ", "
        $marque = Get-Valeur $couleurs $j.marque "marque" $id

        $murs = New-Object int[] 64
        foreach ($m in $j.murs) {
            if ($m.x -lt 0 -or $m.x -gt 7 -or $m.y -lt 0 -or $m.y -gt 7) { throw "Face ${id} : mur hors de la face" }
            foreach ($c in $m.cotes.ToCharArray()) { $murs[$m.y * 8 + $m.x] = $murs[$m.y * 8 + $m.x] -bor (Get-Valeur $bits ([string]$c) "cote" $id) }
        }

        $cibles = foreach ($c in $j.cibles) {
            $forme = Get-Valeur $formes $c.forme "forme" $id
            if ($forme -eq "VORTEX") {
                if ($null -ne $c.couleur) { throw "Face ${id} : vortex colore" }
                "Cible::vortex(Case{$($c.x), $($c.y)})"
            } else {
                "Cible::coloree(Couleur::$(Get-Valeur $couleurs $c.couleur 'couleur' $id), Forme::$forme, Case{$($c.x), $($c.y)})"
            }
        }

        $diagonales = foreach ($d in $j.diagonales) {
            $pente = switch ($d.sens) { "/" { "MONTANTE" } "\" { "DESCENDANTE" } default { throw "Face ${id} : sens '$($d.sens)'" } }
            "DiagonaleFace{Case{$($d.x), $($d.y)}, Diagonale{Pente::$pente, Couleur::$(Get-Valeur $couleurs $d.couleur 'couleur' $id)}}"
        }

        $lignesMurs = for ($y = 0; $y -lt 8; $y++) { "             " + (($murs[($y * 8)..($y * 8 + 7)]) -join ", ") + "," }
        $faces.Add(@"
        Face{"$id", {$editions}, Couleur::$marque,
             {
$($lignesMurs -join "`n")
             },
             {$((@($cibles)) -join ",`n              ")},
             {$((@($diagonales)) -join ",`n              ")}},
"@)
    }
}

$texte = @"
// Genere par outils/generer_faces.ps1 depuis donnees/faces/*.json : ne pas modifier a la main.
// Sources des faces : donnees/faces/SOURCES.md.
#include <rr/donnees/face.hpp>

namespace rr::donnees {

using namespace regles;

const std::vector<Face>& facesLivrees()
{
    static const std::vector<Face> faces{
$($faces -join "`n")
    };
    return faces;
}

} // namespace rr::donnees
"@
[System.IO.File]::WriteAllText($sortie, ($texte -replace "`r`n", "`n"), $utf8)
Write-Host "Ecrit : $sortie"
