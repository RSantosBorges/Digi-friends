#include <QActionGroup>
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
#include <QSettings>
#include <QStandardPaths>
#include <QSystemTrayIcon>
#include <QTimer>
#include <cstdio>

namespace {
const auto plugin = QStringLiteral("io.prismstation.digifriends");
// Only applets created by this tray are managed; never remove manually
// placed applets or those left by the earlier KDE edition.
const auto isManaged = QStringLiteral(
    "const isManaged=p=>{p.currentConfigGroup=['General'];"
    "return String(p.readConfig('digiFriendsManaged','false'))==='true';}; ");
const auto target = QStringLiteral("const name='%1'; ").arg(plugin) + isManaged + QStringLiteral(
    "const ds=desktopsForActivity(currentActivity()); "
    "const d=ds.find(x=>x.widgets(name).some(isManaged))||ds.find(x=>x.screen===0)||ds[0]; "
    "if(!d) throw Error('Área de trabalho não encontrada'); "
    "let w=d.widgets(name).find(isManaged); ");
const auto ensure = QStringLiteral(
    "if(!w){ "
    "if(ds.some(x=>x.widgets(name).length>0)) throw Error('Widget manual do DigiFriends'); "
    "w=d.addWidget(name,28,280,48,48); "
    "if(!w) throw Error('O widget DigiFriends não foi encontrado'); "
    "w.currentConfigGroup=['General']; w.writeConfig('digiFriendsManaged',true); "
    "} w.currentConfigGroup=['General']; ");
const auto removeManaged = QStringLiteral(
    "ds.forEach(d=>d.widgets(name).filter(isManaged).forEach(w=>w.remove())); print('ok');");
const auto applets = QStringLiteral("const name='%1'; const ds=desktops(); ").arg(plugin) + isManaged;
const auto hideAll = applets + removeManaged;
const auto removeForUninstall = applets + QStringLiteral(
    "if(ds.some(d=>d.widgets(name).some(w=>!isManaged(w)))){ print('manual'); } else { ")
    + removeManaged + QStringLiteral("}");
const auto widgetConflict = QStringLiteral("const name='%1'; ").arg(plugin) + isManaged + QStringLiteral(
    // Adapter for an old applet, including one installed by hand.
    "const old='io.prismstation.digibobos'; "
    "const ds=desktops(); "
    "print(ds.some(d=>d.widgets(old).length>0)?'old':"
    "ds.some(d=>d.widgets(name).some(w=>!isManaged(w)))?'manual':'clear');");
// Applets are removed by Quit. Keep the user's choice outside any one widget.
const auto localeKey = QStringLiteral("language");
constexpr const char *languageIds[] = {"pt", "en", "es"};
constexpr const char *languageNames[] = {"Português", "English", "Español"};

struct Labels {
    const char *language;
    const char *showGroup;
    const char *hideGroup;
    const char *resume;
    const char *pause;
    const char *showPet;
    const char *hidePet;
    const char *trio;
    const char *duos;
    const char *lopmonVeemon;
    const char *lopmonGrowlmon;
    const char *veemonGrowlmon;
    const char *quit;
};

const Labels labels[] = {
    {"Idioma", "Mostrar a turma", "Guardar a turma", "Retomar", "Pausar",
     "Mostrar %1", "Guardar %1", "Juntar o trio", "Juntar uma dupla",
     "Lopmon e Veemon", "Lopmon e Growlmon", "Veemon e Growlmon", "Sair"},
    {"Language", "Show the group", "Hide the group", "Resume", "Pause",
     "Show %1", "Hide %1", "Gather the trio", "Invite a pair",
     "Lopmon and Veemon", "Lopmon and Growlmon", "Veemon and Growlmon", "Quit"},
    {"Idioma", "Mostrar al grupo", "Ocultar al grupo", "Reanudar", "Pausar",
     "Mostrar a %1", "Ocultar a %1", "Reunir al trío", "Invitar a una pareja",
     "Lopmon y Veemon", "Lopmon y Growlmon", "Veemon y Growlmon", "Salir"},
};

int languageIndex(const QString &value) {
    for (int index = 0; index < 3; ++index) {
        if (value == QLatin1String(languageIds[index])) return index;
    }
    return 0;
}

const auto updateLocale = QStringLiteral(
    "desktops().forEach(d=>d.widgets(name).filter(isManaged).forEach(p=>{"
    "p.currentConfigGroup=['General'];p.writeConfig('language','%1');p.reloadConfig();}));");

bool enabledFlag(const QJsonValue &value) {
    return value.isBool() ? value.toBool() : value.toString() == QStringLiteral("true");
}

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
            QLockFile lock(QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation)+"/digifriends-kde.lock");
            if (!lock.tryLock(50)) {
                std::fputs("Feche DigiFriends pela bandeja antes de desinstalar.\n",stderr);
                return 3;
            }
            const auto result = evaluate(removeForUninstall);
            if (result == "manual")
                std::fputs("Há um widget do DigiFriends adicionado manualmente. Retire-o antes de desinstalar.\n",stderr);
            return result=="ok"?0:3;
        }
        std::fputs("Uso: digifriends-kde [--check-plasma | --remove-widget]\n", stderr);
        return 2;
    }
    QApplication app(argc,argv);
    app.setApplicationName("digifriends-kde");
    app.setDesktopFileName(plugin + QStringLiteral(".kde"));
    app.setApplicationDisplayName("DigiFriends");
    QApplication::setQuitOnLastWindowClosed(false);
    if (!installed()) {
        std::fputs("Instale DigiFriends com bash instalar.sh --instalar.\n",stderr);
        return 3;
    }
    QLockFile lock(QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation)+"/digifriends-kde.lock");
    if (!lock.tryLock(50)) return 0;
    auto run=[&](const QString &js){return evaluate(target+js);};
    auto write=[&](const QString &key,const QString &value){
        run(ensure+"w.writeConfig('"+key+"',"+value+"); w.reloadConfig();");
    };
    const auto iconPath=QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)+"/digifriends-kde/icone.png";
    QSystemTrayIcon tray(QFileInfo(iconPath).isFile()?QIcon(iconPath):QIcon::fromTheme("face-smile"));
    tray.setToolTip("DigiFriends");
    // Keep the same settings key as previous KDE builds so the language survives.
    QSettings settings(QSettings::IniFormat, QSettings::UserScope,
                       QStringLiteral("DigiFriends"), QStringLiteral("KDE"));
    int language = languageIndex(settings.value(localeKey).toString());
    QMenu menu;
    QAction *visibility = menu.addAction(QString());
    QAction *paused = menu.addAction(QString());
    QAction *veemon = menu.addAction(QString());
    QAction *growlmon = menu.addAction(QString());
    QAction *trio = menu.addAction(QString());
    QMenu *duos = menu.addMenu(QString());
    QAction *lopmonVeemon = duos->addAction(QString());
    QAction *lopmonGrowlmon = duos->addAction(QString());
    QAction *veemonGrowlmon = duos->addAction(QString());
    menu.addSeparator();
    QMenu *languages = menu.addMenu(QString());
    QActionGroup languageGroup(languages);
    languageGroup.setExclusive(true);
    for (int index = 0; index < 3; ++index) {
        auto *action = languages->addAction(QString::fromUtf8(languageNames[index]));
        action->setCheckable(true);
        action->setData(index);
        languageGroup.addAction(action);
    }
    QAction *quit = menu.addAction(QString());
    QJsonArray flags;
    auto updateMenu = [&]() {
        const auto &strings = labels[language];
        const bool tucked = flags.size() > 0 && enabledFlag(flags.at(0));
        const bool stopped = flags.size() > 1 && enabledFlag(flags.at(1));
        const bool veemonHidden = flags.size() > 2 && enabledFlag(flags.at(2));
        const bool growlmonHidden = flags.size() > 3 && enabledFlag(flags.at(3));
        visibility->setText(QString::fromUtf8(tucked ? strings.showGroup : strings.hideGroup));
        paused->setText(QString::fromUtf8(stopped ? strings.resume : strings.pause));
        veemon->setText(QString::fromUtf8(veemonHidden ? strings.showPet : strings.hidePet).arg("Veemon"));
        growlmon->setText(QString::fromUtf8(growlmonHidden ? strings.showPet : strings.hidePet).arg("Growlmon"));
        const bool canMeet = flags.size() == 4 && !tucked && !stopped;
        const bool hasVeemon = canMeet && !veemonHidden;
        const bool hasGrowlmon = canMeet && !growlmonHidden;
        trio->setText(QString::fromUtf8(strings.trio));
        trio->setEnabled(hasVeemon && hasGrowlmon);
        duos->setTitle(QString::fromUtf8(strings.duos));
        lopmonVeemon->setText(QString::fromUtf8(strings.lopmonVeemon));
        lopmonVeemon->setEnabled(hasVeemon);
        lopmonGrowlmon->setText(QString::fromUtf8(strings.lopmonGrowlmon));
        lopmonGrowlmon->setEnabled(hasGrowlmon);
        veemonGrowlmon->setText(QString::fromUtf8(strings.veemonGrowlmon));
        veemonGrowlmon->setEnabled(hasVeemon && hasGrowlmon);
        languages->setTitle(QString::fromUtf8(strings.language));
        for (auto *action : languageGroup.actions()) {
            action->setChecked(action->data().toInt() == language);
        }
        quit->setText(QString::fromUtf8(strings.quit));
    };
    auto refreshMenu = [&]() {
        const auto state = run(ensure+"print(JSON.stringify([w.readConfig('tuckedAway','false'),"
            "w.readConfig('paused','false'),w.readConfig('veemonHidden','false'),"
            "w.readConfig('growlmonHidden','false')]));");
        flags = QJsonDocument::fromJson(state.toUtf8()).array();
        updateMenu();
    };
    updateMenu();
    QObject::connect(&menu, &QMenu::aboutToShow, refreshMenu);
    QObject::connect(&languageGroup, &QActionGroup::triggered, [&](QAction *action) {
        const int selected = action->data().toInt();
        if (selected == language) return;
        const auto code = QLatin1String(languageIds[selected]);
        settings.setValue(localeKey, QString(code));
        settings.sync();
        if (settings.status() != QSettings::NoError) {
            settings.setValue(localeKey, QString::fromLatin1(languageIds[language]));
            updateMenu();
            std::fputs("Não foi possível salvar o idioma do DigiFriends.\\n", stderr);
            return;
        }
        language = selected;
        run(ensure + updateLocale.arg(code));
        refreshMenu();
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
            const auto conflict = evaluate(widgetConflict);
            if (conflict == "old" || conflict == "manual") {
                const char *message = conflict == "old"
                    ? "Feche a edição KDE antiga e remova seu widget antes de usar esta bandeja."
                    : "Já existe um widget do DigiFriends adicionado manualmente. Retire-o antes de usar esta bandeja.";
                std::fprintf(stderr, "%s\n", message);
                if (QSystemTrayIcon::isSystemTrayAvailable() && QSystemTrayIcon::supportsMessages()) {
                    tray.show();
                    tray.showMessage("DigiFriends", QString::fromUtf8(message));
                    QTimer::singleShot(1500, &app, [&app](){ app.exit(3); });
                } else app.exit(3);
                startup.stop();
                return;
            }
            if (conflict == "clear") {
                const QString name=qEnvironmentVariable("USER",QStringLiteral("amigo"));
                const auto json=QJsonDocument(QJsonArray{name}).toJson(QJsonDocument::Compact);
                const auto code = QLatin1String(languageIds[language]);
                widgetReady = run(ensure + QString("w.writeConfig('accountName',%1[0]);")
                    .arg(QString::fromUtf8(json)) + updateLocale.arg(code) + "print('ok');") == "ok";
                if (widgetReady) refreshMenu();
            }
        }
        if (!tray.isVisible() && QSystemTrayIcon::isSystemTrayAvailable()) tray.show();
        if (widgetReady && tray.isVisible()) {startup.stop(); return;}
        if (++attempts < 20) return;
        startup.stop();
        if (!tray.isVisible()) std::fputs("A bandeja do KDE não está disponível.\n",stderr);
        if (!widgetReady) {
            std::fputs("DigiFriends não encontrou o widget ou a sessão do Plasma.\n",stderr);
            if (tray.isVisible() && QSystemTrayIcon::supportsMessages())
                tray.showMessage("DigiFriends","Não foi possível abrir o widget. Consulte o LEIA-ME.");
            else app.exit(3);
        }
    });
    startup.start();
    return app.exec();
}
