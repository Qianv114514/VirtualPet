#include "CareModel.h"
#include "SaveStore.h"
#include <QCoreApplication>
#include <QFile>
#include <QTemporaryDir>
#include <iostream>
#include <stdexcept>

using namespace garden;

void check(bool ok, const char* message)
{
    if (!ok)
        throw std::runtime_error(message);
}

int main(int argc, char** argv)
{
    QCoreApplication application(argc, argv);
    const QDateTime now(QDate(2026, 12, 8), QTime(9, 0));
    try {
        CareManager care(now.date());
        check(care.current().state().vitals.hunger() == 30, "initial hunger");
        care.interact(ItemId::Kibble, now);
        check(care.current().state().vitals.hunger() == 18, "feeding changes hunger");
        care.interact(ItemId::Bath, now);
        check(care.current().state().vitals.clean() == 100, "bath caps cleanliness at 100");
        check(care.current().state().bond == 32 && care.current().state().totalXp == 38,
              "cat gets its bath bonus");
        care.interact(ItemId::Play, now);
        check(care.current().state().vitals.mood() == 86, "play changes mood");
        care.select(Species::Dog);
        care.interact(ItemId::Play, now);
        check(care.current().state().bond == 34 && care.current().state().totalXp == 26,
              "dog gets its play bonus");
        check(care.current().state().stats.interactions() == 1, "pet totals are independent");
        care.tick();
        check(care.current().state().vitals.hunger() == 32, "easy mode decays");
        care.setMode(Mode::Detailed);
        care.tick();
        check(care.current().state().vitals.hunger() == 36, "detailed mode decays faster");
        check(care.pet(Species::Cat).state().vitals.hunger() == 24, "inactive pet also decays");
        check(care.current().state().stats.days(now.date().addDays(2)) == 3, "calendar days");
        check(qAbs(care.current().state().stats.average() - (912.0 / 12)) < 0.001,
              "mean of initial, play, and two tick samples");

        auto staged = CareManager::demonstration(now.date());
        check(staged.current().state().warningMask != 0, "first demo pet is in recovery");
        check(staged.interact(ItemId::MintMat, now).status == ActionStatus::Locked,
              "special item is level gated");
        check(staged.interact(ItemId::Frisbee, now).status == ActionStatus::WrongPet,
              "other species cannot use special item");
        check(staged.current().state().stats.interactions() == 0, "failed actions don't count");
        staged.interact(ItemId::Feast, now);
        check(staged.current().state().vitals.hunger() == 50, "feast is stronger than kibble");
        check(staged.current().level() == 3 && staged.current().xpInLevel() == 6,
              "level-up preserves XP carry");
        check(staged.current().state().warningMask && staged.current().state().recoveryCare == 1,
              "one beneficial action cannot clear warning");
        check(staged.current().availability(ItemId::MintMat) == ActionStatus::Applied,
              "level-up grants stock");
        staged.interact(ItemId::Kibble, now);
        check(!staged.current().state().warningMask, "two targeted actions plus safe values recover");
        const auto xp = staged.current().state().totalXp;
        staged.interact(ItemId::MintMat, now);
        check(staged.current().state().totalXp == xp + 42, "exclusive item speeds growth");
        check(staged.current().state().history.size() == 3, "journal records successful actions");
        for (int i = 0; i < 80; ++i)
            care.tick();
        check(care.current().state().vitals.hunger() == 100 &&
              care.current().state().vitals.clean() == 0, "tick clamps extreme values");
        care.interact(ItemId::Groom, now);
        check(care.current().state().vitals.clean() == 14, "brush has its own effect");
        care.interact(ItemId::Bell, now);
        check(care.current().state().vitals.mood() == 23, "toy has its own effect");
        care.interact(ItemId::Bell, now);
        care.interact(ItemId::Bell, now);
        check(care.interact(ItemId::Bell, now).status == ActionStatus::Applied,
              "level-up restocks one regular toy");
        check(care.interact(ItemId::Bell, now).status == ActionStatus::Empty,
              "depleted items don't mutate the pet");

        QTemporaryDir temp;
        check(temp.isValid(), "temporary directory");
        SaveStore store(temp.filePath("care.json"));
        check(store.load().status == LoadStatus::Missing, "clean first launch");
        staged.setMode(Mode::Detailed);
        staged.select(Species::Dog);
        check(store.save(staged).isEmpty(), "JSON save");
        const auto loaded = store.load();
        check(loaded.status == LoadStatus::Loaded && loaded.data.has_value(), "JSON load");
        const CareManager restored(*loaded.data);
        const auto& cat = restored.pet(Species::Cat).state();
        check(restored.selected() == Species::Dog && restored.mode() == Mode::Detailed &&
              cat.totalXp == xp + 42 && cat.history.size() == 3 &&
              cat.stats.interactions() == 3 && cat.stock == staged.pet(Species::Cat).state().stock &&
              cat.stats.scoreCount() == 4 &&
              qAbs(cat.stats.average() - staged.pet(Species::Cat).state().stats.average()) < 0.001,
              "save restores both pet states, statistics, journal, mode, and item stock");
        QFile data(temp.filePath("care.json"));
        if (!data.open(QIODevice::ReadOnly))
            throw std::runtime_error("open saved fixture");
        QByteArray bytes = data.readAll();
        data.close();
        for (const auto& bad : {QByteArray("{broken"), QByteArray(R"({"schemaVersion":99})"),
                                QByteArray(R"({"schemaVersion":1,"mode":810,"selected":0,"pets":[]})")}) {
            check(data.open(QIODevice::WriteOnly | QIODevice::Truncate), "write malformed fixture");
            check(data.write(bad) == bad.size(), "write damage");
            data.close();
            check(store.load().status == LoadStatus::Invalid, "invalid data rejected");
            check(data.open(QIODevice::ReadOnly) && data.readAll() == bad, "invalid data preserved");
            data.close();
        }
        check(data.open(QIODevice::ReadOnly), "open invalid save before backup");
        const QByteArray invalidContents = data.readAll();
        data.close();
        const QString backupPath = store.preserveInvalid();
        check(!backupPath.isEmpty(), "damage has a separate backup path");
        check(store.save(staged).isEmpty() && store.load().status == LoadStatus::Loaded,
              "new progress can be committed after backup");
        QFile backup(backupPath);
        check(backup.open(QIODevice::ReadOnly) && backup.readAll() == invalidContents,
              "committing replacement leaves damaged backup intact");
        check(!SaveStore(temp.filePath("absent/care.json")).save(staged).isEmpty(), "write error reported");
        std::cout << "Model and persistence checks passed.\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
