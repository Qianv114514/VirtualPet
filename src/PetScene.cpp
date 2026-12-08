#include "PetScene.h"
#include "PetAnimation.h"
#include <QIcon>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QResource>
#include <array>

using garden::ItemId;
using garden::Species;
using pet_animation::Frame;
using pet_animation::Pose;

static void initializeRoomResources()
{
    Q_INIT_RESOURCE(rooms);
}

namespace {

constexpr qreal artWidth = 580;
constexpr qreal artHeight = 290;

struct RoomArt {
    QPixmap background;
    std::array<QPixmap, 4> frames;
};

const RoomArt& roomArt(Species species)
{
    static const bool initialized = [] {
        initializeRoomResources();
        return true;
    }();
    Q_UNUSED(initialized);
    static const RoomArt cat{
        QPixmap(":/rooms/cat-room.png"),
        {QPixmap(":/rooms/cat-idle.png"), QPixmap(":/rooms/cat-eating.png"),
         QPixmap(":/rooms/cat-relaxed.png"), QPixmap(":/rooms/cat-reaching.png")}
    };
    static const RoomArt dog{
        QPixmap(":/rooms/dog-room.png"),
        {QPixmap(":/rooms/dog-idle.png"), QPixmap(":/rooms/dog-eating.png"),
         QPixmap(":/rooms/dog-relaxed.png"), QPixmap(":/rooms/dog-reaching.png")}
    };
    return species == Species::Cat ? cat : dog;
}

QPixmap characterFrame(const RoomArt& art, const Pose& pose)
{
    const auto& idle = art.frames[static_cast<int>(Frame::Idle)];
    const auto& active = art.frames[static_cast<int>(pose.frame)];
    if (pose.frame == Frame::Idle || pose.frameOpacity < .01 || active.isNull())
        return idle;
    if (pose.frameOpacity > .99)
        return active;

    // 先在透明图层合成角色过渡，底下的房间一直单独绘制。
    QPixmap blended(idle.size());
    blended.fill(Qt::transparent);
    QPainter painter(&blended);
    painter.setOpacity(1 - pose.frameOpacity);
    painter.drawPixmap(0, 0, idle);
    painter.setCompositionMode(QPainter::CompositionMode_Plus);
    painter.setOpacity(pose.frameOpacity);
    painter.drawPixmap(0, 0, active);
    return blended;
}

void drawCharacter(QPainter& painter, const RoomArt& art, Species species, const Pose& pose)
{
    const QPointF floor(species == Species::Cat ? 289 : 286, 259);
    const qreal jump = qBound(0.0, -pose.offset.y() / 14.0, 1.0);
    const QPointF shadowCenter = floor + QPointF(pose.offset.x() * .65, 1);
    QRadialGradient shadow(QPointF(0, 0), 1);
    shadow.setColorAt(0, QColor(81, 48, 29, qRound(103 - 49 * jump)));
    shadow.setColorAt(.60, QColor(101, 62, 37, qRound(67 - 35 * jump)));
    shadow.setColorAt(1, QColor(97, 62, 41, 0));

    painter.save();
    painter.translate(shadowCenter);
    painter.scale(49 - 10 * jump, 14 - 3 * jump);
    painter.setBrush(shadow);
    painter.setPen(Qt::NoPen);
    painter.drawEllipse(QRectF(-1, -1, 2, 2));
    painter.restore();

    const QPixmap frame = characterFrame(art, pose);
    if (frame.isNull())
        return;
    const qreal drawHeight = species == Species::Cat ? 259 : 251;
    const qreal drawWidth = drawHeight * frame.width() / frame.height();
    painter.save();
    painter.translate(floor + pose.offset);
    painter.rotate(pose.tilt);
    const QRectF rectangle(-drawWidth / 2, -drawHeight * 484 / 520, drawWidth, drawHeight);
    painter.drawPixmap(rectangle, frame, QRectF(frame.rect()));
    painter.restore();
}

} // namespace

PetScene::PetScene(QWidget* parent) : QWidget(parent)
{
    setMinimumHeight(250);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setAccessibleName("宠物的房间");
    animation_.setInterval(24);
    connect(&animation_, &QTimer::timeout, this, [this] {
        if (actionTime_.elapsed() >= pet_animation::durationMs)
            animation_.stop();
        update();
    });
}

void PetScene::setPet(Species species, bool needsCare)
{
    if (species_ != species) {
        actionTime_.invalidate();
        animation_.stop();
        alternate_ = false;
    }
    species_ = species;
    needsCare_ = needsCare;
    update();
}

void PetScene::celebrate(ItemId id)
{
    alternate_ = id == item_ && actionTime_.isValid() && !alternate_;
    item_ = id;
    actionTime_.start();
    animation_.start();
    update();
}

QIcon PetScene::icon(Species species)
{
    QPixmap avatar(120, 120);
    avatar.fill(Qt::transparent);
    QPainter painter(&avatar);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    QPainterPath circle;
    circle.addEllipse(QRectF(1, 1, 118, 118));
    painter.setClipPath(circle);
    painter.fillRect(avatar.rect(), QColor(species == Species::Cat ? "#efe0c5" : "#e1e7d1"));
    const QPixmap& frame = roomArt(species).frames[static_cast<int>(Frame::Idle)];
    if (!frame.isNull()) {
        const QRectF detail = species == Species::Cat ? QRectF(135, 45, 211, 211)
                                                     : QRectF(107, 47, 254, 254);
        painter.drawPixmap(QRectF(avatar.rect()), frame, detail);
    }
    return QIcon(avatar);
}

void PetScene::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    QPainterPath clip;
    clip.addRoundedRect(QRectF(rect()), 17, 17);
    painter.setClipPath(clip);

    const qreal phase = actionTime_.isValid() ? actionTime_.elapsed() / qreal(pet_animation::durationMs) : 1.0;
    const auto& art = roomArt(species_);
    const QSizeF size = QSizeF(artWidth, artHeight).scaled(QSizeF(rect().size()), Qt::KeepAspectRatioByExpanding);
    const QRectF picture((width() - size.width()) / 2, (height() - size.height()) / 2, size.width(), size.height());
    painter.fillRect(rect(), QColor("#e8d2b2"));
    if (!art.background.isNull())
        painter.drawPixmap(picture, art.background, QRectF(art.background.rect()));

    painter.save();
    painter.translate(picture.topLeft());
    painter.scale(picture.width() / artWidth, picture.height() / artHeight);
    const bool playing = phase < 1;
    const bool mat = playing && item_ == ItemId::MintMat;
    if (mat)
        pet_animation::drawProps(painter, item_, species_, phase, alternate_);
    const Pose pose = playing ? pet_animation::poseAt(item_, species_, phase, alternate_) : Pose{};
    drawCharacter(painter, art, species_, pose);
    if (playing && !mat)
        pet_animation::drawProps(painter, item_, species_, phase, alternate_);
    painter.restore();

    if (!playing && needsCare_) {
        const QPointF center(width() * .69, height() * .24);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor("#fff2d7"));
        painter.drawEllipse(center, 13, 13);
        painter.setPen(QPen(QColor("#9b603c"), 2.1, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(center + QPointF(0, -5), center + QPointF(0, 1));
        painter.drawPoint(center + QPointF(0, 5));
    }
}
