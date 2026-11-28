#include "fonts.h"

#include <QFile>
#include <QFontDatabase>
#include <QStringList>

void bqs_loadFonts(QString &sans, QString &mono, QString &cond) {
    static bool loaded = false;
    static QString s, m, c;
    if (!loaded) {
        loaded = true;
        if (!QFile::exists(":/bonates/fonts/IBMPlexSans-Regular.ttf")) Q_INIT_RESOURCE(bonates_fonts);
        auto add = [](const char *file, QString &family) {
            const int id = QFontDatabase::addApplicationFont(QString(":/bonates/fonts/") + file);
            const QStringList families = id >= 0 ? QFontDatabase::applicationFontFamilies(id) : QStringList();
            if (!families.isEmpty() && family.isEmpty()) family = families.first();
        };
        for (const char *f : {"IBMPlexSans-Regular.ttf", "IBMPlexSans-Medium.ttf", "IBMPlexSans-SemiBold.ttf"}) add(f, s);
        for (const char *f : {"IBMPlexMono-Regular.ttf", "IBMPlexMono-Medium.ttf"}) add(f, m);
        for (const char *f : {"BarlowCondensed-Medium.ttf", "BarlowCondensed-SemiBold.ttf"}) add(f, c);
    }
    if (!s.isEmpty()) sans = s;
    if (!m.isEmpty()) mono = m;
    if (!c.isEmpty()) cond = c;
}
