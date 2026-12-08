#include "MainWindow.h"
#include "SaveStore.h"
#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QLockFile>
#include <QMessageBox>
#include <QStandardPaths>
#include <utility>

using namespace garden;

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    app.setApplicationName("PetGarden");
    app.setApplicationDisplayName("爪印小屋");
    app.setApplicationVersion("1.0");
    QCommandLineParser parser;
    parser.setApplicationDescription("P04 宠物养成模拟系统");
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption demo("demo", "使用独立的临时演示进度。");
    const QCommandLineOption dataDir("data-dir", "指定独立存档目录。", "directory");
    parser.addOption(demo);
    parser.addOption(dataDir);
    parser.process(app);

    const QDate today = QDate::currentDate();
    if (parser.isSet(demo)) {
        MainWindow window(CareManager::demonstration(today), {},
                          "演示存档 · 栗栗从 2 级和低状态开始，退出后清空本次进度。");
        window.show();
        return app.exec();
    }

    const QString directory = parser.isSet(dataDir)
        ? parser.value(dataDir) : QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (directory.isEmpty() || !QDir().mkpath(directory)) {
        QMessageBox::warning(nullptr, "存档目录不可用", "小屋将以临时会话启动。");
        MainWindow window(CareManager(today), {}, "存档目录不可用 · 当前为临时会话");
        window.show();
        return app.exec();
    }

    const QString path = QDir(directory).filePath("garden.json");
    QLockFile lock(path + ".lock");
    lock.setStaleLockTime(0);
    if (!lock.tryLock()) {
        QMessageBox::warning(nullptr, "无法打开存档", "存档正在使用或无法加锁。请关闭另一个小屋窗口后再试。");
        return 2;
    }

    const SaveStore store(path);
    const LoadResult loaded = store.load();
    auto care = loaded.data ? CareManager(*loaded.data) : CareManager(today);
    QString savePath = path;
    QString notice;
    if (loaded.status == LoadStatus::Invalid) {
        const QString backup = store.preserveInvalid();
        if (backup.isEmpty()) {
            savePath.clear();
            notice = loaded.message + " · 无法创建备份，当前为临时会话。";
        } else {
            notice = loaded.message + " · 原存档已备份，本次从新进度开始。";
        }
        QMessageBox::warning(nullptr, "存档恢复提示", backup.isEmpty() ? notice : notice + "\n" + backup);
    }
    MainWindow window(std::move(care), savePath, notice);
    window.show();
    return app.exec();
}
