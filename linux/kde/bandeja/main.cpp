#include <QApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QFileInfo>
#include <QIcon>
#include <QLockFile>
#include <QMenu>
#include <QStandardPaths>
#include <QSystemTrayIcon>
#include <QTimer>
#include <cstdio>

namespace {
const auto plugin = QStringLiteral("io.prismstation.digibobos");
const auto target = QStringLiteral(
    "const name='io.prismstation.digibobos'; "
    "const ds=desktopsForActivity(currentActivity()); "
    "const d=ds.find(x=>x.widgets(name).length>0)||ds.find(x=>x.screen===0)||ds[0]; "
    "if(!d) throw Error('Área de trabalho não encontrada'); "
    "let w=d.widgets(name)[0]; ");
const auto ensure = QStringLiteral(
    "if(!w) w=d.addWidget(name,28,280,48,48); "
    "if(!w) throw Error('O widget Digibobos não foi encontrado'); "
    "w.currentConfigGroup=['General']; ");
const auto hideAll = QStringLiteral(
    "const name='io.prismstation.digibobos'; "
    "desktops().forEach(d=>d.widgets(name).forEach(w=>w.remove())); print('ok');");
QString evaluate(const QString &js) {
    auto msg = QDBusMessage::createMethodCall(QStringLiteral("org.kde.plasmashell"),
       QStringLiteral("/PlasmaShell"), QStringLiteral("org.kde.PlasmaShell"),
       QStringLiteral("evaluateScript"));
    msg << js;
    const auto reply = QDBusConnection::sessionBus().call(msg, QDBus::Block, 1800);
    if (reply.type()==QDBusMessage::ErrorMessage || reply.arguments().isEmpty())
        return {};
    return reply.arguments().first().toString().trimmed();
}
bool installed() {
    const auto widget = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
        + "/plasma/plasmoids/" + plugin + "/metadata.json";
    return QFileInfo(widget).isFile();
}
}

int main(int argc,char **argv) {
    // The installer can check and remove its own applet without opening a tray.
    if (argc==2) {
        QCoreApplication app(argc,argv);
        const auto arg = app.arguments().at(1);
        if (arg == "--check-plasma") {
            if (evaluate("print(String(desktopsForActivity(currentActivity()).length>0));") == "true") {
                std::puts("Sessão do Plasma disponível.");
                return 0;
            }
            std::fputs("Abra uma sessão do KDE Plasma 6 e tente novamente.\n", stderr);
            return 3;
        }
        if (arg == "--remove-widget") {
            QLockFile lock(QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation)+"/digibobos.lock");
            if (!lock.tryLock(50)) {
                std::fputs("Feche Digibobos pela bandeja antes de desinstalar.\n",stderr);
                return 3;
            }
            return evaluate(hideAll)=="ok"?0:3;
        }
        std::fputs("Uso: digibobos [--check-plasma | --remove-widget]\n", stderr);
        return 2;
    }
    QApplication app(argc,argv);
    app.setApplicationName("digibobos");
    const auto kdeDesktop = plugin + QStringLiteral(".kde");
    const auto desktopPath = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
        + QStringLiteral("/applications/") + kdeDesktop + QStringLiteral(".desktop");
    app.setDesktopFileName(QFileInfo::exists(desktopPath) ? kdeDesktop : plugin);
    app.setApplicationDisplayName("Digibobos");
    QApplication::setQuitOnLastWindowClosed(false);
    if (!installed()) {
        std::fputs("Instale Digibobos com bash instalar.sh --instalar.\n",stderr);
        return 3;
    }
    QLockFile lock(QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation)+"/digibobos.lock");
    if (!lock.tryLock(50)) return 0;
    auto run=[&](const QString &js){return evaluate(target+js);};
    auto write=[&](const QString &key,const QString &value){
        run(ensure+"w.writeConfig('"+key+"',"+value+"); w.reloadConfig();");
    };
    const auto iconPath=QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)+"/digibobos/icone.png";
    QSystemTrayIcon tray(QFileInfo(iconPath).isFile()?QIcon(iconPath):QIcon::fromTheme("face-smile"));
    tray.setToolTip("Digibobos");
    QMenu menu;
    QAction* visibility=menu.addAction("Guardar a turma");
    QAction* paused=menu.addAction("Pausar");
    QAction* veemon=menu.addAction("Guardar Veemon");
    QAction* growlmon=menu.addAction("Guardar Growlmon");
    QAction* trio=menu.addAction("Juntar o trio");
    QMenu* duos=menu.addMenu("Juntar uma dupla");
    QAction* lopmonVeemon=duos->addAction("Lopmon e Veemon");
    QAction* lopmonGrowlmon=duos->addAction("Lopmon e Growlmon");
    QAction* veemonGrowlmon=duos->addAction("Veemon e Growlmon");
    menu.addSeparator();
    QAction* quit=menu.addAction("Sair");
    QObject::connect(&menu,&QMenu::aboutToShow,[&](){
        const auto f=run(ensure+"print(JSON.stringify([w.readConfig('tuckedAway','false'),"
            "w.readConfig('paused','false'),w.readConfig('veemonHidden','false'),"
            "w.readConfig('growlmonHidden','false')]));").split(',');
        visibility->setText(f.value(0).contains("true")?"Mostrar a turma":"Guardar a turma");
        paused->setText(f.value(1).contains("true")?"Retomar":"Pausar");
        veemon->setText(f.value(2).contains("true")?"Mostrar Veemon":"Guardar Veemon");
        growlmon->setText(f.value(3).contains("true")?"Mostrar Growlmon":"Guardar Growlmon");
        const bool canMeet=f.size()==4 && !f.value(0).contains("true") && !f.value(1).contains("true");
        const bool hasVeemon=canMeet && !f.value(2).contains("true");
        const bool hasGrowlmon=canMeet && !f.value(3).contains("true");
        trio->setEnabled(hasVeemon && hasGrowlmon);
        lopmonVeemon->setEnabled(hasVeemon);
        lopmonGrowlmon->setEnabled(hasGrowlmon);
        veemonGrowlmon->setEnabled(hasVeemon && hasGrowlmon);
    });
    auto flip=[&](const QString& key){ write(key,QString("String(w.readConfig('%1','false'))!=='true'").arg(key)); };
    QObject::connect(visibility,&QAction::triggered,[&](){flip("tuckedAway");});
    QObject::connect(paused,&QAction::triggered,[&](){flip("paused");});
    QObject::connect(veemon,&QAction::triggered,[&](){flip("veemonHidden");});
    QObject::connect(growlmon,&QAction::triggered,[&](){flip("growlmonHidden");});
    auto request=[&](QAction* action, const QString &key){
        QObject::connect(action,&QAction::triggered,[&, key](){
            write(key,QString("(Number(w.readConfig('%1','0'))+1)%2147483647 || 1").arg(key));
        });
    };
    request(trio,QStringLiteral("trioRequest"));
    request(lopmonVeemon,QStringLiteral("partyRequest"));
    request(lopmonGrowlmon,QStringLiteral("lopmonGrowlmonRequest"));
    request(veemonGrowlmon,QStringLiteral("veemonGrowlmonRequest"));
    QObject::connect(quit,&QAction::triggered,[&](){evaluate(hideAll); tray.hide(); app.quit();});
    QObject::connect(&tray,&QSystemTrayIcon::activated,[&](QSystemTrayIcon::ActivationReason why){
        if(why==QSystemTrayIcon::Trigger) flip("tuckedAway");
    });
    tray.setContextMenu(&menu);
    // At login, the shell and status notifier host may not have started yet.
    QTimer startup;
    startup.setInterval(1000);
    int attempts=0;
    bool widgetReady=false;
    QObject::connect(&startup,&QTimer::timeout,[&](){
        if (!widgetReady) {
            const QString name=qEnvironmentVariable("USER",QStringLiteral("amigo"));
            const auto json=QJsonDocument(QJsonArray{name}).toJson(QJsonDocument::Compact);
            widgetReady=run(ensure+QString("w.writeConfig('accountName',%1[0]);w.reloadConfig();print('ok');")
                .arg(QString::fromUtf8(json)))=="ok";
        }
        if (!tray.isVisible() && QSystemTrayIcon::isSystemTrayAvailable()) tray.show();
        if (widgetReady && tray.isVisible()) {startup.stop(); return;}
        if (++attempts < 20) return;
        startup.stop();
        if (!tray.isVisible()) std::fputs("A bandeja do KDE não está disponível.\n",stderr);
        if (!widgetReady) {
            std::fputs("Digibobos não encontrou o widget ou a sessão do Plasma.\n",stderr);
            if (tray.isVisible() && QSystemTrayIcon::supportsMessages())
                tray.showMessage("Digibobos","Não foi possível abrir o widget. Consulte o LEIA-ME.");
            else app.exit(3);
        }
    });
    startup.start();
    return app.exec();
}
