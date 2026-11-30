// Tire de ressources/icone.svg les PNG de la fenêtre et l'icône Windows (.ico, images PNG à l'intérieur).
// À relancer seulement si le dessin change. Compilation (MinGW de Qt, depuis le dossier frontend) :
//   g++ -std=c++20 outils/rendre_icone.cpp -IC:/Qt/6.11.2/mingw_64/include -IC:/Qt/6.11.2/mingw_64/include/QtCore
//       -IC:/Qt/6.11.2/mingw_64/include/QtGui -IC:/Qt/6.11.2/mingw_64/include/QtSvg -LC:/Qt/6.11.2/mingw_64/lib
//       -lQt6Svg -lQt6Gui -lQt6Core -o rendre_icone.exe
//   rendre_icone.exe ressources/icone.svg ressources
#include <QBuffer>
#include <QFile>
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QSvgRenderer>
#include <QtEndian>

#include <cstdio>
#include <vector>

int main(int argc, char** argv)
{
    QGuiApplication app(argc, argv);
    if (argc != 3) {
        std::fprintf(stderr, "usage : rendre_icone <icone.svg> <dossier>\n");
        return 2;
    }
    QSvgRenderer svg(QString::fromLocal8Bit(argv[1]));
    if (!svg.isValid()) {
        std::fprintf(stderr, "SVG illisible\n");
        return 1;
    }
    const QString dossier = QString::fromLocal8Bit(argv[2]);
    const std::vector<int> tailles{16, 24, 32, 48, 64, 128, 256};
    std::vector<QByteArray> pngs;
    for (const int t : tailles) {
        QImage image(t, t, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter peintre(&image);
        peintre.setRenderHint(QPainter::Antialiasing);
        svg.render(&peintre);
        peintre.end();
        QByteArray png;
        QBuffer tampon(&png);
        tampon.open(QIODevice::WriteOnly);
        image.save(&tampon, "PNG");
        pngs.push_back(png);
        if (t == 16 || t == 32 || t == 48 || t == 256)
            image.save(dossier + QStringLiteral("/icone-%1.png").arg(t));
    }

    // ICO : en-tête, une entrée de 16 octets par image, puis les PNG (format admis depuis Windows Vista).
    QByteArray ico;
    auto u16 = [&ico](quint16 v) { v = qToLittleEndian(v); ico.append(reinterpret_cast<const char*>(&v), 2); };
    auto u32 = [&ico](quint32 v) { v = qToLittleEndian(v); ico.append(reinterpret_cast<const char*>(&v), 4); };
    u16(0);
    u16(1);
    u16(static_cast<quint16>(tailles.size()));
    quint32 decalage = 6 + 16 * static_cast<quint32>(tailles.size());
    for (std::size_t i = 0; i < tailles.size(); ++i) {
        const char cote = tailles[i] >= 256 ? 0 : static_cast<char>(tailles[i]); // 0 veut dire 256
        ico.append(cote);
        ico.append(cote);
        ico.append('\0'); // pas de palette
        ico.append('\0');
        u16(1);  // plans
        u16(32); // bits par pixel
        u32(static_cast<quint32>(pngs[i].size()));
        u32(decalage);
        decalage += static_cast<quint32>(pngs[i].size());
    }
    for (const QByteArray& png : pngs)
        ico.append(png);
    QFile fichier(dossier + QStringLiteral("/icone.ico"));
    if (!fichier.open(QIODevice::WriteOnly) || fichier.write(ico) != ico.size()) {
        std::fprintf(stderr, "icone.ico impossible à écrire\n");
        return 1;
    }
    return 0;
}
