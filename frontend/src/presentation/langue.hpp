#pragma once
// Langue de l'interface (décisions 26 et 40) : français (langue source) ou anglais.

#include <QCoreApplication>
#include <QLocale>
#include <QString>
#include <QStringList>

// « --langue fr|en » l'emporte ; sinon la langue du système si elle est française ou anglaise ; sinon le français.
QString langueAuDemarrage(const QStringList& arguments, const QLocale& systeme);

// Installe la traduction (rien pour le français, langue source) et règle la locale par défaut,
// qui sert au format des nombres. Faux si le fichier de traduction n'a pas pu être chargé.
bool installerTraduction(QCoreApplication& app, const QString& langue);
