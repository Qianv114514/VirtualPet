#include "CareModel.h"
#include <algorithm>
#include <utility>

namespace garden {
namespace {

int index(ItemId id) { return static_cast<int>(id); }
int bounded(int value) { return std::clamp(value, 0, 100); }

const std::array<Item, itemCount> catalog{{
    {ItemId::Kibble, "日常粮", "饥饿 −12", Activity::Feed, {-12, 0, 0, 14, 0}},
    {ItemId::Feast, "鲜食拼盘", "饥饿 −28 · 心情 +3", Activity::Feed, {-28, 0, 3, 26, 0}, true},
    {ItemId::Bath, "温水浴", "清洁 +20", Activity::Wash, {0, 20, 0, 16, 0}},
    {ItemId::Play, "陪伴玩耍", "心情 +16", Activity::Play, {0, 0, 16, 16, 0}},
    {ItemId::Groom, "软毛刷", "清洁 +14 · 心情 +5", Activity::Wash, {0, 14, 5, 12, 0}, true},
    {ItemId::Bell, "摇铃球", "心情 +18 · 清洁 −3", Activity::Play, {0, -3, 18, 20, 0}, true},
    {ItemId::MintMat, "猫薄荷软垫", "心情 +32 · 亲密 +22 · 经验 +42",
     Activity::Play, {0, 0, 32, 42, 22}, true, 3, Species::Cat},
    {ItemId::Frisbee, "训练飞盘", "心情 +29 · 活力 +22 · 经验 +34（狗另加 10）",
     Activity::Play, {0, 0, 29, 34, 22}, true, 3, Species::Dog},
}};

GardenData newGarden(QDate date)
{
    GardenData data;
    for (auto& pet : data.pets) {
        pet.stats = CareStats(date);
        pet.stats.record(pet.vitals, false);
    }
    return data;
}

} // namespace

const Item& item(ItemId id) { return catalog.at(index(id)); }
QString speciesName(Species species) { return species == Species::Cat ? "橘猫" : "小狗"; }
QString petName(Species species) { return species == Species::Cat ? "栗栗" : "小麦"; }

Vitals::Vitals(int hunger, int clean, int mood)
    : hunger_(bounded(hunger)), clean_(bounded(clean)), mood_(bounded(mood))
{
}

void Vitals::apply(const Effect& effect)
{
    hunger_ = bounded(hunger_ + effect.hunger);
    clean_ = bounded(clean_ + effect.clean);
    mood_ = bounded(mood_ + effect.mood);
}

int Vitals::warningMask() const
{
    int warning = 0;
    if (hunger_ >= 75)
        warning |= Hungry;
    if (clean_ <= 25)
        warning |= Dirty;
    if (mood_ <= 25)
        warning |= Bored;
    return warning;
}

bool Vitals::isSafe() const
{
    return hunger_ <= 60 && clean_ >= 40 && mood_ >= 40;
}

CareStats::CareStats(QDate adopted, qint64 interactions, qint64 scoreTotal, qint64 scoreCount)
    : adopted_(adopted), interactions_(interactions), scoreTotal_(scoreTotal), scoreCount_(scoreCount)
{
}

int CareStats::days(QDate now) const
{
    return static_cast<int>(std::max<qint64>(1, adopted_.daysTo(now) + 1));
}

double CareStats::average() const
{
    return scoreCount_ > 0 ? scoreTotal_ / (3.0 * scoreCount_) : 0.0;
}

void CareStats::record(const Vitals& vitals, bool interaction)
{
    if (interaction)
        ++interactions_;
    scoreTotal_ += vitals.scoreSum();
    ++scoreCount_;
}

Pet::Pet(PetState state) : state_(std::move(state)) {}
ItemId Pet::exclusiveItem() const { return species() == Species::Cat ? ItemId::MintMat : ItemId::Frisbee; }

ActionStatus Pet::availability(ItemId id) const
{
    const Item& tool = item(id);
    if (tool.requiredLevel > 1 && tool.owner != species())
        return ActionStatus::WrongPet;
    if (level() < tool.requiredLevel)
        return ActionStatus::Locked;
    if (tool.limited && state_.stock[index(id)] == 0)
        return ActionStatus::Empty;
    return ActionStatus::Applied;
}

ActionResult Pet::interact(ItemId id, const QDateTime& time)
{
    ActionResult result;
    result.status = availability(id);
    if (result.status != ActionStatus::Applied)
        return result;
    const Item& tool = item(id);
    const Vitals before = state_.vitals;
    const int oldBond = state_.bond;
    const int oldLevel = level();
    if (tool.limited)
        --state_.stock[index(id)];

    Effect effect = tool.effect;
    addGrowthBonus(tool.activity, effect);
    state_.vitals.apply(effect);
    state_.bond = bounded(state_.bond + effect.bond);
    state_.totalXp += effect.xp;

    result.actual = {state_.vitals.hunger() - before.hunger(),
                     state_.vitals.clean() - before.clean(),
                     state_.vitals.mood() - before.mood(), effect.xp, state_.bond - oldBond};
    result.levelsGained = level() - oldLevel;
    result.exclusiveUnlocked = oldLevel < 3 && level() >= 3;
    if (result.levelsGained > 0) {
        ++state_.stock[index(ItemId::Feast)];
        ++state_.stock[index(ItemId::Groom)];
        ++state_.stock[index(ItemId::Bell)];
        if (level() >= 3)
            state_.stock[index(exclusiveItem())] += result.exclusiveUnlocked ? 2 : 1;
    }

    // 保留本轮曾触发的警告，直到数值和护理次数都合格。
    const int priorWarning = state_.warningMask;
    state_.warningMask |= state_.vitals.warningMask();
    const Effect& delta = result.actual;
    const bool targeted = ((priorWarning & Hungry) && delta.hunger < 0)
                       || ((priorWarning & Dirty) && delta.clean > 0)
                       || ((priorWarning & Bored) && delta.mood > 0);
    if (targeted)
        state_.recoveryCare = std::min(2, state_.recoveryCare + 1);
    if (state_.warningMask && state_.recoveryCare >= 2 && state_.vitals.isSafe()) {
        state_.warningMask = 0;
        state_.recoveryCare = 0;
        result.recovered = true;
    }

    state_.stats.record(state_.vitals, true);
    state_.history.push_back({time, id, effect.xp, level(), state_.vitals.scoreSum()});
    if (static_cast<int>(state_.history.size()) > historyLimit)
        state_.history.erase(state_.history.begin());
    return result;
}

void Pet::tick(Mode mode)
{
    const int rate = mode == Mode::Easy ? 1 : 2;
    state_.vitals.apply({2 * rate, -rate, -rate});
    state_.warningMask |= state_.vitals.warningMask();
    state_.stats.record(state_.vitals, false);
}

Cat::Cat(PetState state) : Pet(std::move(state)) {}
QString Cat::traitName() const { return "亲密度"; }
QString Cat::traitRule() const { return "清洁护理额外获得 8 经验与 12 亲密度"; }

void Cat::addGrowthBonus(Activity activity, Effect& effect) const
{
    if (activity == Activity::Wash) {
        effect.xp += 8;
        effect.bond += 12;
    }
}

Dog::Dog(PetState state) : Pet(std::move(state)) {}
QString Dog::traitName() const { return "活力"; }
QString Dog::traitRule() const { return "玩耍互动额外获得 10 经验与 14 活力"; }

void Dog::addGrowthBonus(Activity activity, Effect& effect) const
{
    if (activity == Activity::Play) {
        effect.xp += 10;
        effect.bond += 14;
    }
}

CareManager::CareManager(QDate adopted) : CareManager(newGarden(adopted)) {}

CareManager::CareManager(const GardenData& data)
    : mode_(data.mode), selected_(data.selected),
      pets_{std::make_unique<Cat>(data.pets[0]), std::make_unique<Dog>(data.pets[1])}
{
}

CareManager CareManager::demonstration(QDate adopted)
{
    GardenData data = newGarden(adopted);
    auto& cat = data.pets[0];
    cat.vitals = Vitals(78, 74, 67);
    cat.totalXp = 180;
    cat.warningMask = Hungry;
    cat.stats = CareStats(adopted);
    cat.stats.record(cat.vitals, false);
    return CareManager(data);
}

const Pet& CareManager::pet(Species species) const
{
    return *pets_.at(static_cast<int>(species));
}

ActionResult CareManager::interact(ItemId id, const QDateTime& time)
{
    return pets_.at(static_cast<int>(selected_))->interact(id, time);
}

void CareManager::tick()
{
    for (const auto& pet : pets_)
        pet->tick(mode_);
}

GardenData CareManager::snapshot() const
{
    return {mode_, selected_, {pets_[0]->state(), pets_[1]->state()}};
}

} // namespace garden
