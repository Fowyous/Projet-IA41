#pragma once
// Langue de l'interface (décisions 26 et 40) : français (langue source) ou anglais.

#include <QCoreApplication>
#include <QString>
#include <QStringList>

// « --langue fr|en » l'emporte ; sinon la langue d'affichage de Windows (QLocale::system().uiLanguages(),
// et non le format régional) si elle est française ou anglaise ; sinon le français.
QString langueAuDemarrage(const QStringList& arguments, const QStringList& languesInterface);

// Installe nos traductions (le français ne contient que ses pluriels) et celles de Qt lui-même (menus des champs
// de texte), puis règle la locale par défaut, qui sert au format des nombres. Faux, sans rien changer,
// si notre fichier de traduction n'a pas pu être chargé.
bool installerTraduction(QCoreApplication& app, const QString& langue);

// Vrai si les textes de Qt lui-même sont dans la langue installée (toujours vrai en anglais, langue de Qt).
bool traductionQtChargee();
