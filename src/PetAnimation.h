#pragma once

#include "CareModel.h"
#include <QPointF>

class QPainter;

namespace pet_animation {

constexpr int durationMs = 2350;

enum class Frame { Idle, Eating, Relaxed, Reaching };

struct Pose {
    QPointF offset;
    qreal tilt = 0;
    Frame frame = Frame::Idle;
    qreal frameOpacity = 0;

    bool isMoving() const;
};

Pose poseAt(garden::ItemId id, garden::Species species, qreal phase, bool alternate);
void drawProps(QPainter& painter, garden::ItemId id, garden::Species species, qreal phase, bool alternate);

} // namespace pet_animation
