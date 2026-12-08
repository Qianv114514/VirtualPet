#include "SaveStore.h"
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <algorithm>
#include <stdexcept>
#include <utility>

namespace garden {
namespace {

constexpr int schemaVersion = 1;
constexpr qint64 maxSamples = 1'000'000'000'000;
constexpr qint64 maxFileBytes = 1024 * 1024;

qint64 integer(const QJsonObject& object, const QString& key, qint64 low, qint64 high)
{
    const QJsonValue value = object.value(key);
    const qint64 number = value.toInteger(-1);
    if (!value.isDouble() || number < low || number > high)
        throw std::runtime_error(key.toStdString());
    return number;
}

int number(const QJsonObject& object, const QString& key, int limit)
{
    return static_cast<int>(integer(object, key, 0, limit));
}

void require(bool valid, const char* field)
{
    if (!valid)
        throw std::runtime_error(field);
}

QJsonObject encode(const PetState& pet)
{
    QJsonArray stock;
    for (const int quantity : pet.stock)
        stock.append(quantity);
    QJsonArray journal;
    for (const auto& record : pet.history) {
        journal.append(QJsonObject{{"time", record.time.toUTC().toString(Qt::ISODateWithMs)},
                                   {"item", static_cast<int>(record.item)}, {"xp", record.xp},
                                   {"level", record.level}, {"score", record.scoreSum}});
    }
    return {{"hunger", pet.vitals.hunger()}, {"clean", pet.vitals.clean()},
            {"mood", pet.vitals.mood()}, {"bond", pet.bond}, {"totalXp", pet.totalXp},
            {"warning", pet.warningMask}, {"recovery", pet.recoveryCare}, {"stock", stock},
            {"adopted", pet.stats.adopted().toString(Qt::ISODate)},
            {"actions", pet.stats.interactions()}, {"scoreTotal", pet.stats.scoreTotal()},
            {"scoreCount", pet.stats.scoreCount()}, {"journal", journal}};
}

PetState decode(const QJsonObject& object, Species species)
{
    PetState pet;
    pet.vitals = Vitals(number(object, "hunger", 100), number(object, "clean", 100),
                        number(object, "mood", 100));
    pet.bond = number(object, "bond", 100);
    pet.totalXp = number(object, "totalXp", 1'000'000'000);
    pet.warningMask = number(object, "warning", 7);
    pet.recoveryCare = number(object, "recovery", 2);
    require((pet.warningMask & pet.vitals.warningMask()) == pet.vitals.warningMask() &&
            (pet.warningMask || !pet.recoveryCare) &&
            !(pet.recoveryCare == 2 && pet.vitals.isSafe()), "warning/recovery");

    const QJsonArray stock = object.value("stock").toArray();
    require(stock.size() == itemCount, "stock");
    for (int i = 0; i < itemCount; ++i) {
        const qint64 quantity = stock[i].toInteger(-1);
        const Item& supply = item(static_cast<ItemId>(i));
        const bool canStock = supply.limited &&
            (supply.requiredLevel == 1 ||
             (supply.owner == species && pet.totalXp >= (supply.requiredLevel - 1) * xpPerLevel));
        require(quantity >= 0 && quantity <= (canStock ? 10'000'004 : 0), "stock quantity");
        pet.stock[i] = static_cast<int>(quantity);
    }

    const QDate date = QDate::fromString(object.value("adopted").toString(), Qt::ISODate);
    require(date.isValid(), "adopted");
    const qint64 samples = integer(object, "scoreCount", 1, maxSamples);
    const qint64 actions = integer(object, "actions", 0, samples - 1);
    const qint64 points = integer(object, "scoreTotal", 0, 300 * samples);
    pet.stats = CareStats(date, actions, points, samples);

    const QJsonArray journal = object.value("journal").toArray();
    require(object.value("journal").isArray() &&
            journal.size() == std::min<qint64>(actions, historyLimit), "journal");
    for (const auto& value : journal) {
        const QJsonObject row = value.toObject();
        const QDateTime time = QDateTime::fromString(row.value("time").toString(), Qt::ISODateWithMs);
        require(time.isValid(), "journal time");
        const ItemId id = static_cast<ItemId>(number(row, "item", itemCount - 1));
        const auto& entryItem = item(id);
        const int level = static_cast<int>(integer(row, "level", entryItem.requiredLevel, 1 + pet.totalXp / xpPerLevel));
        require(entryItem.requiredLevel == 1 || entryItem.owner == species, "journal species");
        pet.history.push_back({time, id, static_cast<int>(integer(row, "xp", 1, 100)),
                               level, number(row, "score", 300)});
    }
    return pet;
}
} // namespace

SaveStore::SaveStore(QString path) : path_(std::move(path)) {}

QString SaveStore::save(const CareManager& care) const
{
    const GardenData state = care.snapshot();
    const QJsonDocument document(QJsonObject{
        {"schemaVersion", schemaVersion}, {"mode", static_cast<int>(state.mode)},
        {"selected", static_cast<int>(state.selected)},
        {"pets", QJsonArray{encode(state.pets[0]), encode(state.pets[1])}}});
    const QByteArray bytes = document.toJson();
    QSaveFile file(path_);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit())
        return file.errorString();
    return {};
}

LoadResult SaveStore::load() const
{
    QFile file(path_);
    if (!file.exists())
        return {LoadStatus::Missing, {}, {}};
    if (!file.open(QIODevice::ReadOnly))
        return {LoadStatus::Invalid, {}, file.errorString()};
    if (file.size() > maxFileBytes)
        return {LoadStatus::Invalid, {}, "存档文件超出大小限制"};
    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError || !document.isObject())
        return {LoadStatus::Invalid, {}, "无法解析存档 JSON"};
    try {
        const auto root = document.object();
        if (root.value("schemaVersion").toInteger(-1) != schemaVersion)
            return {LoadStatus::Invalid, {}, "当前程序不支持这个存档版本"};
        const QJsonArray pets = root.value("pets").toArray();
        require(pets.size() == 2, "pets");
        GardenData data;
        data.mode = static_cast<Mode>(number(root, "mode", 1));
        data.selected = static_cast<Species>(number(root, "selected", 1));
        data.pets[0] = decode(pets[0].toObject(), Species::Cat);
        data.pets[1] = decode(pets[1].toObject(), Species::Dog);
        return {LoadStatus::Loaded, std::move(data), {}};
    } catch (const std::exception& error) {
        return {LoadStatus::Invalid, {}, QString("存档字段无效（%1）").arg(QString::fromUtf8(error.what()))};
    }
}

QString SaveStore::preserveInvalid() const
{
    const QString backup = path_ + "." + QDateTime::currentDateTimeUtc().toString("yyyyMMdd-hhmmss-zzz") + ".bak";
    return QFile::copy(path_, backup) ? backup : QString();
}

} // namespace garden
