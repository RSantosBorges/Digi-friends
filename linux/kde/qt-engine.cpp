#include <QtQml/QQmlExtensionPlugin>
#include <QtQml/qqml.h>

extern "C" double digi_plasma_meet_x(double,double,double,double,double);
extern "C" double digi_plasma_step(double,double,double);
extern "C" int digi_plasma_pick(int,int,double);

class Behavior : public QObject {
    Q_OBJECT

public:
    using QObject::QObject;
    Q_INVOKABLE double meetX(double anchor,double current,double distance,double maxX,double blocked) const {
        return digi_plasma_meet_x(anchor,current,distance,maxX,blocked);
    }
    Q_INVOKABLE double step(double from,double to,double maxDelta) const {
        return digi_plasma_step(from,to,maxDelta);
    }
    Q_INVOKABLE int pick(int count,int previous,double random) const {
        return digi_plasma_pick(count,previous,random);
    }
};

class DigiPlugin final : public QQmlExtensionPlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QQmlExtensionInterface_iid)

public:
    void registerTypes(const char *uri) override {
        qmlRegisterType<Behavior>(uri,1,0,"Behavior");
    }
};

#include "qt-engine.moc"
