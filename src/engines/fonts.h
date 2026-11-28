#pragma once
// Registers the embedded fonts once (IBM Plex Sans, IBM Plex Mono, Barlow
// Condensed) and returns their family names. Defined at global scope because
// Q_INIT_RESOURCE cannot be used inside a namespace.
#include <QString>

void bqs_loadFonts(QString &sans, QString &mono, QString &cond);
