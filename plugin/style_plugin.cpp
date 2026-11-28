// Qt style plugin: any Qt Widgets app can load a variant by name, for example
// `app -style bonates-qt-style-mint`. The panel widgets (panels.h) need the library.
#include "panel_style.h"
#include <QStylePlugin>

class BonatesStylePlugin : public QStylePlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QStyleFactoryInterface_iid FILE "bonatesqtstyle.json")
public:
    QStyle *create(const QString &key) override {
        const auto variant = BonatesQtStyle::variantFromKey(key);
        return variant ? BonatesQtStyle::createStyle(*variant) : nullptr;
    }
};

#include "style_plugin.moc"
