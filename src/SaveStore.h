#pragma once

#include "CareModel.h"
#include <optional>

namespace garden {

enum class LoadStatus { Missing, Loaded, Invalid };
struct LoadResult {
    LoadStatus status;
    std::optional<GardenData> data;
    QString message;
};

class SaveStore {
public:
    explicit SaveStore(QString path);
    QString save(const CareManager& care) const;
    LoadResult load() const;
    QString preserveInvalid() const;
    const QString& path() const { return path_; }

private:
    QString path_;
};

} // namespace garden
