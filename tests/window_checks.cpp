#include "MainWindow.h"
#include "PetScene.h"
#include "PetAnimation.h"
#include "SaveStore.h"
#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QElapsedTimer>
#include <QLabel>
#include <QPainter>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QStackedWidget>
#include <QTemporaryDir>
#include <QtTest>
#include <memory>
#include <stdexcept>

using namespace garden;

template<class T>
T* control(QWidget& window, const char* name)
{
    auto* result = window.findChild<T*>(name);
    if (!result)
        qFatal("Missing control: %s", name);
    return result;
}

void click(QWidget& window, const char* name)
{
    auto* button = control<QPushButton>(window, name);
    if (!button->isVisible() || !button->isEnabled())
        qFatal("Unavailable control: %s", name);
    QTest::mouseClick(button, Qt::LeftButton);
}

void capture(QWidget& window, const QString& name)
{
    const QString path = qEnvironmentVariable("P04_TEST_EVIDENCE");
    if (path.isEmpty())
        return;
    QApplication::processEvents();
    if (!QDir().mkpath(path) || !window.grab().save(QDir(path).filePath(name + ".png")))
        qFatal("Could not write evidence file");
}

class WindowChecks final : public QObject {
    Q_OBJECT

private slots:
    void distinctSuppliesAndRepeatPaths()
    {
        const auto overlay = [](ItemId id, bool alternate = false) {
            QImage result(580, 290, QImage::Format_ARGB32_Premultiplied);
            result.fill(Qt::transparent);
            QPainter painter(&result);
            const Species species = id == ItemId::Frisbee ? Species::Dog : Species::Cat;
            pet_animation::drawProps(painter, id, species, .42, alternate);
            painter.end();
            return result;
        };
        QCOMPARE(pet_animation::poseAt(ItemId::Play, Species::Cat, 1, false).isMoving(), false);
        QVERIFY(pet_animation::poseAt(ItemId::Kibble, Species::Cat, .50, false).frame
                == pet_animation::Frame::Eating);
        QVERIFY(pet_animation::poseAt(ItemId::Bath, Species::Dog, .50, false).frame
                == pet_animation::Frame::Relaxed);
        QVERIFY(pet_animation::poseAt(ItemId::Play, Species::Dog, .50, false).frame
                == pet_animation::Frame::Reaching);
        QVERIFY(overlay(ItemId::Kibble) != overlay(ItemId::Feast));
        QVERIFY(overlay(ItemId::Bath) != overlay(ItemId::Groom));
        QVERIFY(overlay(ItemId::Play) != overlay(ItemId::Bell));
        QVERIFY(overlay(ItemId::Play) != overlay(ItemId::Frisbee));
        QVERIFY(overlay(ItemId::Play) != overlay(ItemId::MintMat));
        QVERIFY(overlay(ItemId::Play) != overlay(ItemId::Play, true));

        if (qEnvironmentVariableIsSet("P04_TEST_EVIDENCE")) {
            PetScene scene;
            scene.resize(580, 290);
            scene.show();
            const std::array<ItemId, 5> items{ItemId::Feast, ItemId::Groom, ItemId::Bell,
                                               ItemId::MintMat, ItemId::Frisbee};
            const std::array<QString, 5> screenshots{"11-feast", "12-groom", "13-bell",
                                                      "14-mint", "15-frisbee"};
            for (size_t i = 0; i < items.size(); ++i) {
                scene.setPet(items[i] == ItemId::Frisbee ? Species::Dog : Species::Cat, false);
                scene.celebrate(items[i]);
                QTest::qWait(920);
                capture(scene, screenshots[i]);
            }
        }
    }

    void nursingActionsMoveEachPet()
    {
        PetScene scene;
        scene.resize(580, 290);
        scene.show();
        QTest::qWait(50);
        const auto face = [&scene] {
            const QImage frame = scene.grab().toImage();
            return frame.copy(QRect(frame.width() * 46 / 100, frame.height() * 23 / 100,
                                    frame.width() * 6 / 100, frame.height() * 5 / 100));
        };
        const auto background = [&scene] {
            const QImage frame = scene.grab().toImage();
            return frame.copy(QRect(frame.width() * 29 / 100, frame.height() / 8,
                                    frame.width() / 20, frame.height() / 4));
        };
        const QString recording = qEnvironmentVariable("P04_MOTION_RECORDING");
        if (!recording.isEmpty())
            QVERIFY(QDir().mkpath(recording));
        for (Species species : {Species::Cat, Species::Dog}) {
            scene.setPet(species, false);
            const QImage restingFace = face();
            const QImage restingBackground = background();
            for (ItemId id : {ItemId::Kibble, ItemId::Bath, ItemId::Play}) {
                const Activity activity = item(id).activity;
                scene.celebrate(id);
                QTest::qWait(85);
                const QImage early = face();
                bool moved = false;
                for (int i = 0; i < 4 && !moved; ++i) {
                    QTest::qWait(95);
                    const QImage later = face();
                    moved = later != early && later != restingFace;
                }
                const QString context = QString("宠物 %1 的护理 %2 应产生不同的动作帧")
                    .arg(int(species)).arg(int(activity));
                QVERIFY2(moved, qPrintable(context));
                QCOMPARE(background(), restingBackground);
                if (!recording.isEmpty()) {
                    scene.celebrate(id);
                    QElapsedTimer time;
                    time.start();
                    for (int i = 0; i <= (pet_animation::durationMs + 99) / 100; ++i) {
                        const int remaining = i * 100 - int(time.elapsed());
                        if (remaining > 0)
                            QTest::qWait(remaining);
                        const QString name = QString("motion-%1-%2-%3.png")
                            .arg(int(species)).arg(int(activity)).arg(i);
                        const QPixmap frame = scene.grab().scaled(392, 196, Qt::KeepAspectRatio,
                                                                  Qt::SmoothTransformation);
                        QVERIFY(frame.save(QDir(recording).filePath(name)));
                    }
                }
            }
        }
    }

    void compactLayoutKeepsCareWithinReach()
    {
        MainWindow window(CareManager(QDate::currentDate()), {}, "布局测试");
        window.resize(680, 620);
        window.show();
        QTest::qWait(80);
        auto* scroll = window.findChild<QScrollArea*>();
        QVERIFY(scroll);
        auto* care = control<QPushButton>(window, "actFeed");
        auto* progress = control<QProgressBar>(window, "hunger");
        QCOMPARE(scroll->horizontalScrollBar()->maximum(), 0);
        QVERIFY(care->mapTo(scroll, QPoint()).y() < progress->mapTo(scroll, QPoint()).y());
        scroll->ensureWidgetVisible(care, 0, 0);
        click(window, "actFeed");
        QCOMPARE(progress->value(), 18);
        capture(window, "08-compact");
        window.resize(1120, 770);
        QTest::qWait(50);
        QVERIFY(progress->mapTo(scroll, QPoint()).x() > care->mapTo(scroll, QPoint()).x());
        QCOMPARE(progress->value(), 18);
    }

    void careButtonsSupportKeyboardActivation()
    {
        MainWindow window(CareManager(QDate::currentDate()), {}, "键盘操作测试");
        window.resize(1120, 770);
        window.show();
        QTest::qWait(80);
        auto* feed = control<QPushButton>(window, "actFeed");
        feed->setFocus(Qt::TabFocusReason);
        QTest::keyClick(feed, Qt::Key_Space);
        QCOMPARE(control<QProgressBar>(window, "hunger")->value(), 18);
        capture(window, "16-care-keyboard");

        click(window, "actBath");
        QCOMPARE(control<QProgressBar>(window, "clean")->value(), 100);
    }

    void newGardenAndReload()
    {
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QString path = temporary.filePath("care.json");
        {
            MainWindow window(CareManager(QDate::currentDate()), path);
            window.resize(1120, 770);
            window.show();
            QTest::qWait(80);
            QCOMPARE(control<QProgressBar>(window, "hunger")->value(), 30);
            capture(window, "01-home");
            click(window, "actFeed");
            QCOMPARE(control<QProgressBar>(window, "hunger")->value(), 18);
            if (qEnvironmentVariableIsSet("P04_TEST_EVIDENCE"))
                QTest::qWait(690);
            capture(window, "02-feed");
            click(window, "actBath");
            QCOMPARE(control<QProgressBar>(window, "clean")->value(), 100);
            if (qEnvironmentVariableIsSet("P04_TEST_EVIDENCE"))
                QTest::qWait(820);
            capture(window, "09-bath");
            click(window, "actPlay");
            QCOMPARE(control<QProgressBar>(window, "mood")->value(), 86);
            if (qEnvironmentVariableIsSet("P04_TEST_EVIDENCE"))
                QTest::qWait(1140);
            capture(window, "10-play");
            click(window, "switchDog");
            click(window, "actPlay");
            QCOMPARE(control<QProgressBar>(window, "xp")->value(), 26);
            auto* mode = control<QComboBox>(window, "mode");
            QTest::keyClick(mode, Qt::Key_Down);
            QCOMPARE(mode->currentIndex(), 1);
            click(window, "tabJournal");
            if (qEnvironmentVariableIsSet("P04_TEST_EVIDENCE"))
                QTest::qWait(900);
            capture(window, "03-dog-journal");
            // 等待正常模式的真实计时信号，使用宽裕超时避免机器负载误报。
            QTRY_COMPARE_WITH_TIMEOUT(control<QProgressBar>(window, "hunger")->value(), 34, 18500);
            QVERIFY(window.close());
        }
        const LoadResult loaded = SaveStore(path).load();
        QVERIFY(loaded.status == LoadStatus::Loaded);
        MainWindow reopened(CareManager(*loaded.data), path);
        reopened.resize(1120, 770);
        reopened.show();
        QTest::qWait(80);
        QCOMPARE(control<QProgressBar>(reopened, "hunger")->value(), 34);
        QCOMPARE(control<QProgressBar>(reopened, "xp")->value(), 26);
        QCOMPARE(control<QComboBox>(reopened, "mode")->currentIndex(), 1);
        QCOMPARE(control<QLabel>(reopened, "statActions")->text(), QString("1"));
        click(reopened, "switchCat");
        QCOMPARE(control<QLabel>(reopened, "statActions")->text(), QString("3"));
        QCOMPARE(control<QProgressBar>(reopened, "hunger")->value(), 22);
        capture(reopened, "04-reopened");
    }

    void recoveryUnlockAndInventory()
    {
        MainWindow window(CareManager::demonstration(QDate::currentDate()), {}, "演示数据");
        window.resize(1120, 770);
        window.show();
        QTest::qWait(80);
        QVERIFY(control<QLabel>(window, "statusBadge")->text().contains("待护理"));
        QVERIFY(control<QPushButton>(window, "exclusive")->text().contains("锁定"));
        click(window, "inventory");
        auto* shop = control<QWidget>(window, "inventoryDialog");
        QVERIFY(shop->isVisible());
        QVERIFY(!control<QPushButton>(*shop, "item6")->isEnabled());
        capture(*shop, "05-inventory");
        click(*shop, "item1");
        QCOMPARE(control<QProgressBar>(window, "hunger")->value(), 50);
        QCOMPARE(control<QProgressBar>(window, "xp")->value(), 6);
        QVERIFY(control<QLabel>(window, "statusBadge")->text().contains("恢复中"));
        capture(window, "06-recovery");
        click(window, "actFeed");
        QVERIFY(control<QLabel>(window, "statusBadge")->text().contains("状态平稳"));
        QVERIFY(control<QPushButton>(window, "exclusive")->text().contains("×2"));
        click(window, "exclusive");
        QCOMPARE(control<QProgressBar>(window, "xp")->value(), 62);
        capture(window, "07-exclusive");
    }
};

QTEST_MAIN(WindowChecks)
#include "window_checks.moc"
