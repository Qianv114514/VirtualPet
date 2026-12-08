#include "PetAnimation.h"
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <cmath>

using garden::Activity;
using garden::ItemId;
using garden::Species;

namespace pet_animation {
namespace {

constexpr qreal pi = 3.141592653589793;

struct Keyframe {
    qreal phase;
    Pose pose;
};

constexpr Keyframe catMeal[]{
    {0, {}}, {.14, {{2,1}, {}, {-1,0}, {}, 3}},
    {.39, {{7,13}, {2,3}, {-2,-1}, {}, 10}},
    {.62, {{7,13}, {2,3}, {1,-1}, {}, 10}},
    {.85, {{2,1}, {0,1}, {2,-1}, {}, 3}}, {1, {}}
};
constexpr Keyframe dogMeal[]{
    {0, {}}, {.13, {{3,-2}, {0,1}, {-2,0}, {}, 4}},
    {.34, {{7,14}, {2,4}, {3,-1}, {}, 12}},
    {.60, {{8,13}, {2,3}, {-2,0}, {}, 8}},
    {.81, {{2,-3}, {0,-1}, {4,-2}, {}, -3}}, {.91, {{0,-1}, {}, {1,0}}}, {1, {}}
};
constexpr Keyframe bath[]{
    {0, {}}, {.18, {{2,-2}, {1,0}, {-1,0}, {}, 6}},
    {.40, {{6,4}, {3,3}, {-2,0}, {}, 17}},
    {.57, {{3,5}, {2,3}, {-1,-1}, {}, 12}},
    {.75, {{-2,-4}, {-1,-1}, {2,-1}, {}, -9}},
    {.88, {{0,-2}, {0,-1}, {1,0}, {}, -3}}, {1, {}}
};
constexpr Keyframe brushingTrack[]{
    {0, {}}, {.16, {{2,-2}, {}, {1,-1}}},
    {.37, {{7,5}, {3,3}, {-2,0}, {}, 19}},
    {.56, {{7,6}, {3,3}, {1,-1}, {}, 18}},
    {.79, {{3,-3}, {1,-1}, {2,-1}, {}, 4}}, {1, {}}
};
constexpr Keyframe catChase[]{
    {0, {}}, {.16, {{-6,-2}, {-1,1}, {-2,-2}, {}, -10}},
    {.34, {{-4,6}, {-2,4}, {1,-1}, {1,1}, -4}},
    {.52, {{7,-3}, {3,-5}, {-2,-3}, {7,-4}, 11}},
    {.65, {{7,3}, {3,1}, {3,-1}, {6,-1}, 12}},
    {.82, {{2,1}, {1,1}, {-1,0}, {}, 4}}, {1, {}}
};
constexpr Keyframe dogChase[]{
    {0, {}}, {.13, {{-5,-4}, {-1,0}, {-2,0}, {}, -13}},
    {.34, {{1,5}, {1,4}, {3,-1}, {1,1}, 5}},
    {.49, {{8,-8}, {5,-7}, {-2,-2}, {4,-3}, 13}},
    {.63, {{6,3}, {3,3}, {4,-1}, {4,1}, 10}},
    {.77, {{3,-2}, {1,0}, {-3,-1}, {}, 4}},
    {.90, {{1,-1}, {}, {1,0}}}, {1, {}}
};
constexpr Keyframe matStretch[]{
    {0, {}}, {.15, {{-3,-2}, {}, {-1,-1}}},
    {.37, {{-6,8}, {-2,4}, {2,-2}, {-3,1}, -14}},
    {.61, {{-5,10}, {-3,6}, {-2,-1}, {-4,3}, -10}},
    {.82, {{-1,2}, {-1,1}, {2,-1}, {-1,1}, -3}}, {1, {}}
};

qreal unit(qreal t) { return qBound(0.0, t, 1.0); }
qreal ease(qreal t) { const qreal u = unit(t); return u * u * (3 - 2 * u); }
qreal between(qreal time, qreal start, qreal end) { return unit((time - start) / (end - start)); }
qreal pulse(qreal time, qreal start, qreal end) { return std::sin(pi * between(time, start, end)); }
qreal visibility(qreal phase, qreal appear, qreal gone)
{
    return ease(between(phase, appear, appear + .10)) * (1 - ease(between(phase, gone - .12, gone)));
}

qreal tangent(qreal before, qreal after)
{
    return before * after > 0 ? 2 * before * after / (before + after) : 0;
}

template<size_t N>
Pose fromTrack(const Keyframe (&track)[N], qreal phase)
{
    for (size_t i = 1; i < N; ++i) {
        const auto& to = track[i];
        if (phase <= to.phase) {
            const auto& from = track[i - 1];
            const qreal span = to.phase - from.phase;
            const qreal u = between(phase, from.phase, to.phase);
            const auto value = [&](auto get) {
                const qreal start = get(from.pose);
                const qreal end = get(to.pose);
                const qreal slope = (end - start) / span;
                qreal startVelocity = 0;
                qreal endVelocity = 0;
                if (i > 1) {
                    const auto& previous = track[i - 2];
                    startVelocity = tangent((start - get(previous.pose)) / (from.phase - previous.phase), slope);
                }
                if (i + 1 < N) {
                    const auto& next = track[i + 1];
                    endVelocity = tangent(slope, (get(next.pose) - end) / (next.phase - to.phase));
                }
                const qreal result = start + (end - start) * ease(u)
                    + span * u * (1 - u) * (startVelocity * (1 - u) - endVelocity * u);
                return qBound(qMin(start, end), result, qMax(start, end));
            };
            const auto mix = [&](QPointF Pose::*member) {
                return QPointF(value([=](const Pose& p) { return (p.*member).x(); }),
                               value([=](const Pose& p) { return (p.*member).y(); }));
            };
            return {mix(&Pose::head), mix(&Pose::body), mix(&Pose::tail), mix(&Pose::paw),
                    value([](const Pose& p) { return p.tilt; }), {}};
        }
    }
    return {};
}

void ellipse(QPainter& p, const QRectF& area, const QBrush& brush)
{
    p.setPen(Qt::NoPen);
    p.setBrush(brush);
    p.drawEllipse(area);
}

void star(QPainter& p, QPointF center, qreal radius, const QColor& color)
{
    QPainterPath shape(center + QPointF(0, -radius));
    shape.quadTo(center, center + QPointF(radius, 0));
    shape.quadTo(center, center + QPointF(0, radius));
    shape.quadTo(center, center + QPointF(-radius, 0));
    shape.quadTo(center, center + QPointF(0, -radius));
    p.fillPath(shape, color);
}

void heart(QPainter& p, QPointF center, qreal size, const QColor& color)
{
    p.save();
    p.translate(center);
    p.scale(size, size);
    QPainterPath path(QPointF(0, .81));
    path.cubicTo(-1.32, -.06, -.75, -.88, 0, -.38);
    path.cubicTo(.75, -.88, 1.32, -.06, 0, .81);
    p.fillPath(path, color);
    p.restore();
}

void crumb(QPainter& p, qreal x, qreal y, bool deluxe, int index)
{
    const int tone = index % 3;
    const QColor color = deluxe ? QColor(tone == 0 ? "#bc5e48" : tone == 1 ? "#f1bd69" : "#74955f")
                                : QColor(tone == 0 ? "#be8450" : tone == 1 ? "#d69e62" : "#997042");
    ellipse(p, {x - 3, y - 2, 6, 4.8}, color);
}

void mealProps(QPainter& p, qreal phase, bool deluxe)
{
    const qreal slide = 1 - ease(between(phase, .00, .20));
    const qreal leave = ease(between(phase, .84, 1));
    p.save();
    p.setOpacity(visibility(phase, 0, 1));
    p.translate(340 + 81 * slide + 41 * leave, 243 + 10 * slide);
    ellipse(p, {-32, 7, 64, 12}, QColor(75, 45, 25, 63));

    QLinearGradient glaze(0, -6, 0, 16);
    glaze.setColorAt(0, QColor(deluxe ? "#d89178" : "#70a58a"));
    glaze.setColorAt(1, QColor(deluxe ? "#a95143" : "#315f51"));
    QPainterPath shape(QPointF(-34, -5));
    shape.quadTo(-28, 14, -17, 15);
    shape.lineTo(17, 15);
    shape.quadTo(28, 14, 34, -5);
    shape.closeSubpath();
    p.fillPath(shape, glaze);
    ellipse(p, {-34, -12, 68, 17}, QColor(deluxe ? "#ffdeab" : "#d6e9d7"));
    ellipse(p, {-28, -9, 56, 10}, QColor(deluxe ? "#955c45" : "#694938"));

    for (int i = 0; i < 9; ++i) {
        const qreal released = .095 + .013 * i;
        const qreal eaten = .38 + .05 * i;
        if (phase < released || phase >= eaten)
            continue;
        const qreal falling = between(phase, released, released + .22);
        crumb(p, (i - 4) * 5.6, -4 + (i % 3 - 1) * 1.25 - (1 - falling * falling) * 43, deluxe, i);
    }
    p.restore();

    for (int i = 0; i < 5; ++i) {
        const qreal t = between(phase, .35 + .065 * i, .47 + .065 * i);
        if (t > 0 && t < 1) {
            p.save();
            p.setOpacity(std::sin(pi * t));
            crumb(p, 329 - 23 * t - i * 3, 218 - 38 * t - 9 * std::sin(pi * t), deluxe, i);
            p.restore();
        }
    }
    for (int i = 0; i < (deluxe ? 3 : 2); ++i) {
        const qreal t = between(phase, .69 + .046 * i, 1);
        p.save();
        p.setOpacity(std::sin(pi * t));
        heart(p, {344 + 15.0 * i + 11 * t, 121 - 22.0 * i - 34 * t}, 6 + 2 * i,
              QColor(i % 2 ? "#ffd396" : "#f7a296"));
        p.restore();
    }
}

void brushTool(QPainter& p, bool dryBrush)
{
    QLinearGradient material(0, -10, 0, 13);
    material.setColorAt(0, QColor(dryBrush ? "#edbd82" : "#ffe7ab"));
    material.setColorAt(1, QColor(dryBrush ? "#aa6945" : "#da8e56"));
    p.setPen(QPen(QColor(dryBrush ? "#926040" : "#ac784b"), 1.3));
    p.setBrush(material);
    if (dryBrush) {
        p.drawRoundedRect(QRectF(10, -4, 25, 8), 4, 4);
        p.drawRoundedRect(QRectF(-18, -8, 38, 15), 5, 5);
        p.setPen(QPen(QColor("#634b3d"), 1.3, Qt::SolidLine, Qt::RoundCap));
        for (int i = -13; i < 16; i += 4)
            p.drawLine(QPointF(i, 6), QPointF(i + 1, 11));
    } else {
        p.drawRoundedRect(QRectF(-22, -9, 44, 18), 7, 7);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 245, 206, 175));
        p.drawRoundedRect(QRectF(-17, -7, 32, 4), 2, 2);
        for (int i = -13; i < 16; i += 8)
            ellipse(p, {qreal(i), -1, 3, 2}, QColor("#cb8955"));
    }
}

void washProps(QPainter& p, qreal phase, bool dryBrush, bool alternate)
{
    const qreal scrub = between(phase, .1, .69);
    const qreal direction = alternate ? -1 : 1;
    const qreal approach = (1 - ease(scrub * 4)) + ease(between(phase, .62, .80));
    const qreal sway = std::sin(2.8 * pi * scrub);
    const QPointF brush(315 + direction * (sway * 24 + 61 * approach), 163 - 18 * scrub + 17 * std::abs(sway));

    p.save();
    p.setOpacity(visibility(phase, 0, .80));
    p.translate(brush);
    p.rotate(direction * (sway * 19 - 16));
    brushTool(p, dryBrush);
    p.restore();

    for (int i = 0; i < (dryBrush ? 9 : 14); ++i) {
        const qreal born = .13 + (i % 10) * .043;
        const qreal drift = between(phase, born, born + (dryBrush ? .29 : .37));
        if (drift <= 0 || drift >= 1)
            continue;
        const QPointF point(241 + (i * 31 % 136) + std::cos(i + drift * 5) * 15,
                            183 - (i % 4) * 12 - drift * (dryBrush ? 47 : 76));
        const qreal size = (5 + i % 4 * 2.4) * ease(drift * 5);
        p.save();
        p.setOpacity(qMin(1.0, (1 - drift) * 4.0));
        if (dryBrush || drift > .85) {
            star(p, point, size * .59, QColor(dryBrush ? "#ffdf99" : "#fff6da"));
        } else {
            QRadialGradient glint(point - QPointF(size * .28, size * .40), size * 1.45);
            glint.setColorAt(0, QColor(255, 252, 231, 220));
            glint.setColorAt(.36, QColor(215, 240, 228, 85));
            glint.setColorAt(1, QColor(128, 194, 219, 177));
            p.setBrush(glint);
            p.setPen(QPen(QColor("#f9fffb"), 1.1));
            p.drawEllipse(point, size, size);
            ellipse(p, {point.x() - size * .52, point.y() - size * .54, size * .54, size * .27}, Qt::white);
        }
        p.restore();
    }

    const qreal rinse = between(phase, .62, .98);
    if (!dryBrush && rinse > 0 && rinse < 1) {
        for (int i = 0; i < 9; ++i) {
            const qreal angle = -pi + i * pi / 8;
            const QPointF drop(291 + std::cos(angle) * (32 + rinse * 51),
                               146 + std::sin(angle) * (21 + rinse * 14) + rinse * rinse * 48);
            p.save();
            p.setOpacity(.92 * (1 - rinse));
            p.translate(drop);
            p.rotate(angle * 180 / pi + 90);
            ellipse(p, {-2, -5, 4, 10}, QColor("#d6f8fd"));
            p.restore();
        }
    }
}

void ballToy(QPainter& p, Species species, bool bell)
{
    const bool kitten = species == Species::Cat;
    QRadialGradient ball(QPointF(-6, -7), 24);
    ball.setColorAt(0, QColor(bell ? "#ffe4a1" : kitten ? "#f09c94" : "#d2e8a1"));
    ball.setColorAt(1, QColor(bell ? "#aa673c" : kitten ? "#ad524e" : "#5d7b49"));
    ellipse(p, {-16, -16, 32, 32}, ball);
    p.setPen(QPen(QColor(bell ? "#865534" : kitten ? "#ffcdba" : "#f0f5d2"), 2.3,
                  Qt::SolidLine, Qt::RoundCap));
    p.setBrush(Qt::NoBrush);
    if (bell) {
        p.drawLine(QPointF(-10, 3), QPointF(10, 3));
        ellipse(p, {-3, 1, 6, 5}, QColor("#775139"));
    } else if (kitten) {
        for (int i = -7; i <= 7; i += 7) {
            QPainterPath thread(QPointF(-12, i - 4));
            thread.quadTo(0, i - 7, 13, i + 1);
            p.drawPath(thread);
        }
    } else {
        QPainterPath stitch(QPointF(-12,-9));
        stitch.cubicTo(-4,-6, -5,4, 9,12);
        p.drawPath(stitch);
    }
}

void playProps(QPainter& p, qreal phase, Species species, ItemId id, bool alternate)
{
    const bool frisbee = id == ItemId::Frisbee;
    const bool bell = id == ItemId::Bell;
    const qreal travel = between(phase, .04, .88);
    const qreal direction = alternate ? -1 : 1;
    const qreal x = 288 + direction * (-119 + travel * 223);
    const qreal bounce = std::abs(std::sin(3.0 * pi * travel)) * (56 - 34 * travel);
    const qreal y = 242 - (frisbee ? 126 * std::sin(pi * travel) : bounce);
    p.save();
    p.setOpacity(visibility(phase, 0, 1));
    ellipse(p, {x - 16, 251, 32, 8}, QColor(70, 49, 29, frisbee ? 44 : 79));
    if (frisbee) {
        for (int i = 1; i <= 3; ++i) {
            p.setPen(QPen(QColor(255, 231, 158, 160 - i * 34), 1.7, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(QPointF(x - direction * (11 + 14.0 * i), y + 6.0 * i),
                       QPointF(x - direction * (29 + 16.0 * i), y + 5.0 * i));
        }
    }
    p.translate(x, y);
    p.rotate(frisbee ? direction * (17 - travel * 40) : direction * travel * 450);
    if (frisbee) {
        ellipse(p, {-22, -5, 44, 13}, QColor("#ad5f54"));
        ellipse(p, {-22, -9, 44, 14}, QColor("#e3a577"));
        ellipse(p, {-15, -7, 30, 8}, QColor("#f3cc93"));
        ellipse(p, {-9, -5, 18, 5}, QColor("#d88b69"));
    } else {
        ballToy(p, species, bell);
    }
    p.restore();

    if (bell) {
        const qreal ring = std::fmod(travel * 4.0, 1.0);
        p.save();
        p.setOpacity(visibility(phase, .1, .95) * (1 - ring));
        p.setPen(QPen(QColor("#fff0b6"), 1.8, Qt::SolidLine, Qt::RoundCap));
        p.setBrush(Qt::NoBrush);
        const qreal r = 22 + ring * 18;
        p.drawArc(QRectF(x-r, y-r, 2*r, 2*r), 30 * 16, 73 * 16);
        p.drawArc(QRectF(x-r, y-r, 2*r, 2*r), 158 * 16, 65 * 16);
        p.restore();
    }
    for (int i = 0; i < 3; ++i) {
        const qreal t = between(phase, .46 + .07 * i, .76 + .07 * i);
        p.save();
        p.setOpacity(std::sin(pi * t));
        star(p, {330 + direction * (9 * i + 17 * t), 151 - 13.0 * i - 18 * t},
             5 + i, QColor("#fae5aa"));
        p.restore();
    }
}

void catnipProps(QPainter& p, qreal phase)
{
    const qreal open = ease(between(phase, 0, .24));
    p.save();
    p.setOpacity(visibility(phase, 0, 1));
    p.translate(276, 250);
    ellipse(p, {-62 * open, -4, 124 * open, 18}, QColor(63, 48, 37, 70));
    QLinearGradient mat(0, -10, 0, 9);
    mat.setColorAt(0, QColor("#bdaccc"));
    mat.setColorAt(1, QColor("#9380ae"));
    ellipse(p, {-65 * open, -10, 130 * open, 21}, mat);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor("#e8d7ec"), 1.4, Qt::DashLine));
    p.drawEllipse(QRectF(-59 * open, -7, 118 * open, 15));
    p.restore();

    for (int i = 0; i < 6; ++i) {
        const qreal t = between(phase, .18 + .045 * i, .90 + .012 * i);
        const QPointF center(246 + 12.0 * i + 13 * std::sin(i + t * 4), 211 - 86 * t);
        QPainterPath leaf(center);
        leaf.quadTo(center + QPointF(-7, -3), center + QPointF(0, -12));
        leaf.quadTo(center + QPointF(8, -8), center);
        p.save();
        p.setOpacity(.9 * std::sin(pi * t));
        p.fillPath(leaf, QColor(i % 2 ? "#a3c195" : "#d4e5b2"));
        p.restore();
    }
}

} // namespace

bool Pose::isMoving() const
{
    return head.manhattanLength() + body.manhattanLength() + tail.manhattanLength()
        + paw.manhattanLength() + muzzle.manhattanLength() + qAbs(tilt) > 0.12;
}

Pose poseAt(ItemId id, Species species, qreal phase, bool alternate)
{
    const bool kitten = species == Species::Cat;
    switch (garden::item(id).activity) {
    case Activity::Feed: {
        Pose pose = kitten ? fromTrack(catMeal, phase) : fromTrack(dogMeal, phase);
        if (id == ItemId::Feast)
            pose.head += QPointF(1, 2) * pulse(phase, .15, .75);
        const qreal eating = between(phase, .31, .71);
        const qreal chew = .5 - .5 * std::cos(eating * (kitten ? 4 : 6) * pi);
        pose.muzzle.setY(chew * (kitten ? 1.9 : 2.5) * pulse(phase, .28, .74));
        return pose;
    }
    case Activity::Wash: {
        Pose pose = id == ItemId::Groom ? fromTrack(brushingTrack, phase) : fromTrack(bath, phase);
        if (!kitten) {
            pose.head *= 1.14;
            pose.tail *= 1.21;
            pose.tilt *= 1.12;
        }
        if (alternate) {
            pose.head.setX(-pose.head.x());
            pose.body.setX(-pose.body.x());
            pose.tilt = -pose.tilt;
        }
        return pose;
    }
    case Activity::Play: {
        if (id == ItemId::MintMat)
            return fromTrack(matStretch, phase);
        Pose pose = kitten ? fromTrack(catChase, phase) : fromTrack(dogChase, phase);
        if (id == ItemId::Frisbee)
            pose.head.ry() -= 3 * pulse(phase, .12, .58);
        if (alternate) {
            pose.head.setX(-pose.head.x());
            pose.body.setX(-pose.body.x());
            pose.paw.setX(-pose.paw.x());
            pose.tilt = -pose.tilt;
        }
        return pose;
    }
    }
    return {};
}

void drawProps(QPainter& painter, ItemId id, Species species, qreal phase, bool alternate)
{
    switch (garden::item(id).activity) {
    case Activity::Feed:
        mealProps(painter, phase, id == ItemId::Feast);
        break;
    case Activity::Wash:
        washProps(painter, phase, id == ItemId::Groom, alternate);
        break;
    case Activity::Play:
        if (id == ItemId::MintMat)
            catnipProps(painter, phase);
        else
            playProps(painter, phase, species, id, alternate);
        break;
    }
}

} // namespace pet_animation
