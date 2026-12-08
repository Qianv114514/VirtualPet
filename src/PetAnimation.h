#pragma once

#include "CareModel.h"
#include <QPointF>

class QPainter;

namespace pet_animation {

constexpr int durationMs = 2350;

struct Pose {
    QPointF head, body, tail, paw;
    qreal tilt = 0;
    QPointF muzzle;

    bool isMoving() const;
};

Pose poseAt(garden::ItemId id, garden::Species species, qreal phase, bool alternate);
void drawProps(QPainter& painter, garden::ItemId id, garden::Species species, qreal phase, bool alternate);

} // namespace pet_animation
