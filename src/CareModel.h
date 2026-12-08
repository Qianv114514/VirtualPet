#pragma once

#include <QDateTime>
#include <QString>
#include <array>
#include <memory>
#include <vector>

namespace garden {

enum class Species { Cat, Dog };
enum class Mode { Easy, Detailed };
enum class Activity { Feed, Wash, Play };
enum class ItemId { Kibble, Feast, Bath, Play, Groom, Bell, MintMat, Frisbee, Count };
enum class ActionStatus { Applied, Locked, WrongPet, Empty };
enum Warning { Hungry = 1, Dirty = 2, Bored = 4 };

constexpr int itemCount = static_cast<int>(ItemId::Count);
constexpr int xpPerLevel = 100;
constexpr int historyLimit = 50;
constexpr int tickSeconds = 15;

struct Effect {
    int hunger = 0;
    int clean = 0;
    int mood = 0;
    int xp = 0;
    int bond = 0;
};

struct Item {
    ItemId id;
    QString name;
    QString description;
    Activity activity;
    Effect effect;
    bool limited = false;
    int requiredLevel = 1;
    Species owner = Species::Cat;
};

const Item& item(ItemId id);
QString speciesName(Species species);
QString petName(Species species);

class Vitals {
public:
    Vitals(int hunger = 30, int clean = 80, int mood = 70);
    int hunger() const { return hunger_; }
    int clean() const { return clean_; }
    int mood() const { return mood_; }
    int scoreSum() const { return 100 - hunger_ + clean_ + mood_; }
    double score() const { return scoreSum() / 3.0; }
    int warningMask() const;
    bool isSafe() const;
    void apply(const Effect& effect);

private:
    int hunger_, clean_, mood_;
};

class CareStats {
public:
    explicit CareStats(QDate adopted = {}, qint64 interactions = 0,
                       qint64 scoreTotal = 0, qint64 scoreCount = 0);
    int days(QDate now) const;
    QDate adopted() const { return adopted_; }
    qint64 interactions() const { return interactions_; }
    qint64 scoreTotal() const { return scoreTotal_; }
    qint64 scoreCount() const { return scoreCount_; }
    double average() const;
    void record(const Vitals& vitals, bool interaction);

private:
    QDate adopted_;
    qint64 interactions_, scoreTotal_, scoreCount_;
};

struct JournalEntry {
    QDateTime time;
    ItemId item;
    int xp;
    int level;
    int scoreSum;
};

struct PetState {
    Vitals vitals;
    int bond = 20;
    int totalXp = 0;
    int warningMask = 0;
    int recoveryCare = 0;
    std::array<int, itemCount> stock{0, 4, 0, 0, 3, 3, 0, 0};
    CareStats stats{};
    std::vector<JournalEntry> history;
};

struct ActionResult {
    ActionStatus status = ActionStatus::Applied;
    Effect actual;
    int levelsGained = 0;
    bool exclusiveUnlocked = false;
    bool recovered = false;
};

class Pet {
public:
    virtual ~Pet() = default;
    virtual Species species() const = 0;
    virtual QString traitName() const = 0;
    virtual QString traitRule() const = 0;

    const PetState& state() const { return state_; }
    int level() const { return 1 + state_.totalXp / xpPerLevel; }
    int xpInLevel() const { return state_.totalXp % xpPerLevel; }
    ItemId exclusiveItem() const;
    ActionStatus availability(ItemId id) const;
    ActionResult interact(ItemId id, const QDateTime& time);
    void tick(Mode mode);

protected:
    explicit Pet(PetState state);
    virtual void addGrowthBonus(Activity activity, Effect& effect) const = 0;

private:
    PetState state_;
};

class Cat final : public Pet {
public:
    explicit Cat(PetState state);
    Species species() const override { return Species::Cat; }
    QString traitName() const override;
    QString traitRule() const override;

private:
    void addGrowthBonus(Activity activity, Effect& effect) const override;
};

class Dog final : public Pet {
public:
    explicit Dog(PetState state);
    Species species() const override { return Species::Dog; }
    QString traitName() const override;
    QString traitRule() const override;

private:
    void addGrowthBonus(Activity activity, Effect& effect) const override;
};

struct GardenData {
    Mode mode = Mode::Easy;
    Species selected = Species::Cat;
    std::array<PetState, 2> pets;
};

class CareManager {
public:
    explicit CareManager(QDate adopted);
    explicit CareManager(const GardenData& data);
    static CareManager demonstration(QDate adopted);

    const Pet& pet(Species species) const;
    const Pet& current() const { return pet(selected_); }
    void select(Species species) { selected_ = species; }
    Species selected() const { return selected_; }
    void setMode(Mode mode) { mode_ = mode; }
    Mode mode() const { return mode_; }
    ActionResult interact(ItemId id, const QDateTime& time);
    void tick();
    GardenData snapshot() const;

private:
    Mode mode_;
    Species selected_;
    std::array<std::unique_ptr<Pet>, 2> pets_;
};

} // namespace garden
