#include "PetScene.h"
#include "PetAnimation.h"
#include <QIcon>
#include <QPainter>
#include <QPainterPath>
#include <QResource>
#include <array>
#include <cmath>

using garden::ItemId;
using garden::Species;
using pet_animation::Pose;

static void initializeRoomResources()
{
    Q_INIT_RESOURCE(rooms);
}

namespace {

constexpr int motionWidth = 960;
constexpr int motionHeight = 480;
constexpr qreal artWidth = 580;
constexpr qreal artHeight = 290;

const QPixmap& roomPicture(Species species)
{
    static const bool initialized = [] {
        initializeRoomResources();
        return true;
    }();
    Q_UNUSED(initialized);
    static const QPixmap cat(":/rooms/chestnut-room.png");
    static const QPixmap dog(":/rooms/wheat-room.png");
    return species == Species::Cat ? cat : dog;
}

const QImage& motionSource(Species species)
{
    const auto scaled = [](Species animal) {
        return roomPicture(animal).toImage()
            .scaled(motionWidth, motionHeight, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
            .convertToFormat(QImage::Format_RGB32);
    };
    static const QImage cat = scaled(Species::Cat);
    static const QImage dog = scaled(Species::Dog);
    return species == Species::Cat ? cat : dog;
}

float feather(float distance, float plateau, float edge)
{
    const float t = qBound(0.0f, (edge - std::abs(distance)) / (edge - plateau), 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// 静态插画中的头、躯干、尾巴与前爪分别有一个平滑衰减的影响区域。
struct Region {
    std::array<float, motionWidth> columns;
    std::array<float, motionHeight> rows;
    float centerY;

    Region(float centerX, float cy, float flatX, float edgeX, float flatY, float edgeY)
        : centerY(cy)
    {
        for (int x = 0; x < motionWidth; ++x)
            columns[x] = feather(float(x) / motionWidth - centerX, flatX, edgeX);
        for (int y = 0; y < motionHeight; ++y)
            rows[y] = feather(float(y) / motionHeight - centerY, flatY, edgeY);
    }
};

enum MotionRegion { Head, Body, Tail, Paw, Muzzle };

const std::array<Region, 5>& regions(Species species)
{
    static const std::array<Region, 5> cat{
        Region(.499f, .253f, .089f, .158f, .175f, .281f),
        Region(.488f, .660f, .092f, .142f, .179f, .302f),
        Region(.376f, .828f, .045f, .093f, .042f, .089f),
        Region(.530f, .858f, .035f, .070f, .045f, .093f),
        Region(.519f, .347f, .023f, .047f, .024f, .059f)
    };
    static const std::array<Region, 5> dog{
        Region(.483f, .313f, .112f, .166f, .153f, .253f),
        Region(.491f, .655f, .084f, .135f, .168f, .298f),
        Region(.375f, .793f, .039f, .083f, .068f, .124f),
        Region(.523f, .861f, .038f, .065f, .050f, .102f),
        Region(.495f, .387f, .025f, .064f, .034f, .077f)
    };
    return species == Species::Cat ? cat : dog;
}

int sampleColor(int topLeft, int topRight, int bottomLeft, int bottomRight, float x, float y)
{
    const float top = float(topLeft) + float(topRight - topLeft) * x;
    const float bottom = float(bottomLeft) + float(bottomRight - bottomLeft) * x;
    return qRound(top + (bottom - top) * y);
}

QRgb sample(const QImage& source, float x, float y)
{
    const float sx = qBound(0.0f, x, motionWidth - 1.001f);
    const float sy = qBound(0.0f, y, motionHeight - 1.001f);
    const int left = int(sx);
    const int top = int(sy);
    const float fx = sx - float(left);
    const float fy = sy - float(top);
    const auto* upper = reinterpret_cast<const QRgb*>(source.constScanLine(top)) + left;
    const auto* lower = reinterpret_cast<const QRgb*>(source.constScanLine(top + 1)) + left;
    return qRgb(sampleColor(qRed(upper[0]), qRed(upper[1]), qRed(lower[0]), qRed(lower[1]), fx, fy),
                sampleColor(qGreen(upper[0]), qGreen(upper[1]), qGreen(lower[0]), qGreen(lower[1]), fx, fy),
                sampleColor(qBlue(upper[0]), qBlue(upper[1]), qBlue(lower[0]), qBlue(lower[1]), fx, fy));
}

QImage animatedRoom(Species species, const Pose& pose)
{
    const QImage& source = motionSource(species);
    if (source.isNull())
        return {};
    QImage frame(source.size(), QImage::Format_ARGB32_Premultiplied);
    frame.fill(Qt::transparent);
    const auto& field = regions(species);
    const float scaleX = float(motionWidth / artWidth);
    const float scaleY = float(motionHeight / artHeight);
    const float headX = float(pose.head.x()) * scaleX;
    const float headY = float(pose.head.y()) * scaleY;
    const float bodyX = float(pose.body.x()) * scaleX;
    const float bodyY = float(pose.body.y()) * scaleY;
    const float tailX = float(pose.tail.x()) * scaleX;
    const float tailY = float(pose.tail.y()) * scaleY;
    const float pawX = float(pose.paw.x()) * scaleX;
    const float pawY = float(pose.paw.y()) * scaleY;
    const float muzzleY = float(pose.muzzle.y()) * scaleY;
    const float tilt = float(pose.tilt) * scaleX;
    // 影响范围只覆盖插画中央，书架和窗边不参与逐像素计算。
    constexpr int firstColumn = motionWidth * 27 / 100;
    constexpr int lastColumn = motionWidth * 68 / 100;
    for (int y = 0; y < motionHeight; ++y) {
        const float headWeight = field[Head].rows[y];
        const float bodyWeight = field[Body].rows[y];
        const float tailWeight = field[Tail].rows[y];
        const float pawWeight = field[Paw].rows[y];
        const float muzzleWeight = field[Muzzle].rows[y];
        if (headWeight + bodyWeight + tailWeight + pawWeight + muzzleWeight == 0)
            continue;
        const float leaningHead = headX + tilt * (float(y) / motionHeight - field[Head].centerY);
        auto* pixels = reinterpret_cast<QRgb*>(frame.scanLine(y));
        for (int x = firstColumn; x < lastColumn; ++x) {
            const float head = headWeight * field[Head].columns[x];
            const float body = bodyWeight * field[Body].columns[x] * (1 - head);
            const float tail = tailWeight * field[Tail].columns[x];
            const float paw = pawWeight * field[Paw].columns[x];
            const float muzzle = muzzleWeight * field[Muzzle].columns[x];
            const float dx = leaningHead * head + bodyX * body + tailX * tail + pawX * paw;
            const float dy = headY * head + bodyY * body + tailY * tail + pawY * paw + muzzleY * muzzle;
            const float displacement = std::abs(dx) + std::abs(dy);
            if (displacement > .04f) {
                const auto rgb = sample(source, float(x) - dx, float(y) - dy);
                const int alpha = qRound(qMin(1.0f, displacement * 1.3f) * 255);
                pixels[x] = qPremultiply(qRgba(qRed(rgb), qGreen(rgb), qBlue(rgb), alpha));
            }
        }
    }
    return frame;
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
    const QPixmap& picture = roomPicture(species);
    if (picture.isNull()) {
        painter.fillRect(avatar.rect(), QColor("#e8b87e"));
    } else {
        const bool isCat = species == Species::Cat;
        const qreal side = picture.width() * (isCat ? 0.22 : 0.27);
        const QRectF detail(picture.width() * (isCat ? 0.388 : 0.354),
                            picture.height() * (isCat ? 0.027 : 0.096), side, side);
        painter.drawPixmap(QRectF(avatar.rect()), picture, detail);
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
    const QPixmap& picture = roomPicture(species_);
    QRectF pictureArea(rect());
    painter.fillRect(rect(), QColor("#e8d2b2"));
    if (!picture.isNull()) {
        const QSizeF size = QSizeF(picture.size()).scaled(QSizeF(rect().size()), Qt::KeepAspectRatioByExpanding);
        pictureArea = QRectF((width() - size.width()) / 2, (height() - size.height()) / 2,
                             size.width(), size.height());
        const Pose pose = phase < 1 ? pet_animation::poseAt(item_, species_, phase, alternate_) : Pose{};
        painter.drawPixmap(pictureArea, picture, QRectF(picture.rect()));
        if (pose.isMoving())
            painter.drawImage(pictureArea, animatedRoom(species_, pose));
    }

    if (phase < 1.0) {
        painter.translate(pictureArea.topLeft());
        painter.scale(pictureArea.width() / artWidth, pictureArea.height() / artHeight);
        pet_animation::drawProps(painter, item_, species_, phase, alternate_);
    } else if (needsCare_) {
        const QPointF center(width() * 0.69, height() * 0.24);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor("#fff2d7"));
        painter.drawEllipse(center, 13, 13);
        painter.setPen(QPen(QColor("#9b603c"), 2.1, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(center + QPointF(0, -5), center + QPointF(0, 1));
        painter.drawPoint(center + QPointF(0, 5));
    }
}
