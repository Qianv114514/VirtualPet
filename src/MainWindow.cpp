#include "MainWindow.h"
#include "PetScene.h"
#include "SaveStore.h"
#include <QCloseEvent>
#include <QComboBox>
#include <QDialog>
#include <QFocusEvent>
#include <QFrame>
#include <QGridLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QProgressBar>
#include <QPushButton>
#include <QScreen>
#include <QScrollArea>
#include <QStackedWidget>
#include <QStyle>
#include <QStyleOptionButton>
#include <QStylePainter>
#include <QTableWidget>
#include <QVBoxLayout>
#include <utility>

using namespace garden;

namespace {

class ModePicker final : public QComboBox {
public:
    using QComboBox::QComboBox;

protected:
    void paintEvent(QPaintEvent* event) override
    {
        QComboBox::paintEvent(event);
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(QPen(QColor("#496654"), 1.7, Qt::SolidLine, Qt::RoundCap));
        const QPointF center(width() - 15, height() / 2.0);
        painter.drawLine(center + QPointF(-4, -2), center + QPointF(0, 2));
        painter.drawLine(center + QPointF(0, 2), center + QPointF(4, -2));
    }
};

class CareButton final : public QPushButton {
public:
    using QPushButton::QPushButton;

protected:
    void focusInEvent(QFocusEvent* event) override
    {
        keyboardFocus_ = event->reason() != Qt::MouseFocusReason;
        QPushButton::focusInEvent(event);
    }

    void mousePressEvent(QMouseEvent* event) override
    {
        keyboardFocus_ = false;
        QPushButton::mousePressEvent(event);
        update();
    }

    void paintEvent(QPaintEvent*) override
    {
        QStyleOptionButton option;
        initStyleOption(&option);
        option.state.setFlag(QStyle::State_HasFocus, false);

        QStylePainter painter(this);
        painter.drawControl(QStyle::CE_PushButton, option);
        if (hasFocus() && keyboardFocus_) {
            painter.setRenderHint(QPainter::Antialiasing);
            painter.setPen(QPen(QColor("#527f69"), 1.6));
            painter.setBrush(Qt::NoBrush);
            painter.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), 15, 15);
        }
    }

private:
    bool keyboardFocus_ = false;
};

const QString styles = R"(
QWidget { color: #2c4036; font-family: "Microsoft YaHei UI"; font-size: 13px; }
QWidget#canvas, QDialog { background: #f5f3eb; }
QFrame#panel { background: #fffdf7; border: 1px solid #e4e5d9; border-radius: 18px; }
QFrame#exclusivePanel { background: #f3f3e8; border: 1px solid #eaebdf; border-radius: 12px; }
QFrame#statTile { background: #f5f5e9; border: 1px solid #eceddf; border-radius: 10px; }
QLabel#brand { font-size: 31px; font-weight: 700; color: #2b493a; }
QLabel#petTitle { font-size: 25px; font-weight: 700; }
QLabel#section { font-size: 16px; font-weight: 700; }
QLabel#number { font-size: 19px; font-weight: 700; color: #385d48; }
QLabel#muted, QLabel#caption { color: #65766b; }
QLabel#caption, QLabel#receipt, QLabel#storage, QLabel#clock { font-size: 12px; }
QLabel#level, QLabel[role="good"] { background: #e5eee2; color: #375d44; border-radius: 9px; padding: 5px 10px; font-weight: 700; }
QLabel[role="warning"] { background: #f7e7d0; color: #865a35; border-radius: 9px; padding: 5px 10px; font-weight: 700; }
QLabel#receipt { color: #3d6550; }
QLabel#storage, QLabel#clock { color: #5b6c60; }
QLabel#storage[error="true"] { color: #913f32; }
QPushButton, QComboBox { background: #f0f0e6; border: 1px solid #e0e4d7; border-radius: 9px; padding: 7px 13px; font-weight: 600; }
QPushButton:hover, QComboBox:hover { background: #e8eee3; border-color: #aabfae; }
QComboBox::drop-down { subcontrol-origin: padding; subcontrol-position: top right; width: 24px; border: none; }
QPushButton:focus, QComboBox:focus { border-color: #527f69; }
QPushButton:pressed { background: #dce9db; }
QPushButton:checked { background: #dfece0; border-color: #b8cdbb; color: #315943; }
QPushButton:disabled { color: #68756c; background: #efeee7; border-color: #e9e8df; }
QPushButton#switchCat, QPushButton#switchDog { text-align: left; padding: 5px 12px; }
QPushButton#actFeed { background: #f1e4cf; border-color: #ead7b8; color: #6d4c30; }
QPushButton#actBath { background: #e4edf0; border-color: #d5e3e8; color: #376473; }
QPushButton#actPlay { background: #e4ede0; border-color: #d9e7d7; color: #3e644c; }
QPushButton#actFeed, QPushButton#actBath, QPushButton#actPlay { padding: 9px 14px; border-radius: 16px; font-size: 14px; }
QPushButton#actFeed:hover, QPushButton#actBath:hover, QPushButton#actPlay:hover { border-color: #829984; }
QPushButton#actFeed:hover { background: #f3e1c6; }
QPushButton#actBath:hover { background: #dfecef; }
QPushButton#actPlay:hover { background: #dcead9; }
QPushButton#actFeed:pressed { background: #ead0a9; }
QPushButton#actBath:pressed { background: #cfe3e9; }
QPushButton#actPlay:pressed { background: #cbdfc9; }
QPushButton#inventory { background: #416952; color: white; border-color: #416952; }
QPushButton#inventory:hover { background: #315741; }
QPushButton#exclusive:enabled { background: #426c54; color: #fffdf5; border-color: #426c54; }
QPushButton#exclusive:enabled:hover { background: #315741; }
QProgressBar { border: 0; border-radius: 4px; background: #edf0e7; min-height: 8px; max-height: 8px; }
QProgressBar::chunk { border-radius: 4px; background: #7da487; }
QProgressBar#hunger::chunk { background: #d7a66b; }
QProgressBar#clean::chunk { background: #80a9b7; }
QProgressBar#mood::chunk { background: #8ba67d; }
QProgressBar#trait::chunk { background: #ac96b7; }
QProgressBar#xp::chunk { background: #5e9777; }
QHeaderView::section { background: #edf0e7; border: none; padding: 5px; font-weight: 600; }
QTableWidget { background: #fffdf7; border: none; alternate-background-color: #f6f5ed; }
QScrollArea { background: #f5f3eb; border: none; }
)";

QLabel* label(const QString& text = {}, const char* name = nullptr)
{
    auto* widget = new QLabel(text);
    if (name)
        widget->setObjectName(name);
    return widget;
}

QPushButton* button(const QString& text, const char* name)
{
    auto* widget = new QPushButton(text);
    widget->setObjectName(name);
    widget->setCursor(Qt::PointingHandCursor);
    return widget;
}

QFrame* panel(QVBoxLayout*& layout, int spacing = 9)
{
    auto* card = new QFrame;
    card->setObjectName("panel");
    layout = new QVBoxLayout(card);
    layout->setContentsMargins(17, 13, 17, 13);
    layout->setSpacing(spacing);
    return card;
}

void repolish(QWidget* widget)
{
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
}

QString oneDecimal(double value)
{
    return QString::number(value, 'f', 1);
}

QString difference(const QString& name, int amount)
{
    return QString("%1 %2%3").arg(name, amount < 0 ? "−" : "+").arg(qAbs(amount));
}

QString warningNames(int mask)
{
    QStringList messages;
    if (mask & Hungry)
        messages << "饥饿过高";
    if (mask & Dirty)
        messages << "清洁过低";
    if (mask & Bored)
        messages << "心情过低";
    return messages.join("、");
}

QPixmap pawMark()
{
    QPixmap mark(84, 84);
    mark.fill(Qt::transparent);
    QPainter p(&mark);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#416952"));
    p.drawRoundedRect(QRectF(0, 0, 84, 84), 24, 24);
    p.setBrush(QColor("#f6e3b9"));
    const std::array<QRectF, 4> toes{{{18, 29, 10, 14}, {30, 20, 11, 15},
                                     {44, 20, 11, 15}, {56, 29, 10, 14}}};
    for (const auto& toe : toes)
        p.drawEllipse(toe);
    QPainterPath pad(QPointF(42, 41));
    pad.cubicTo(32, 40, 24, 55, 27, 61);
    pad.cubicTo(31, 69, 39, 62, 42, 62);
    pad.cubicTo(47, 62, 53, 69, 58, 61);
    pad.cubicTo(61, 55, 52, 40, 42, 41);
    p.drawPath(pad);
    return mark;
}

QIcon careIcon(Activity activity)
{
    QPixmap mark(60, 60);
    mark.fill(Qt::transparent);
    QPainter p(&mark);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(activity == Activity::Feed ? QColor("#a36e43")
                  : activity == Activity::Wash ? QColor("#4d8091") : QColor("#52795a"),
                  4.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    if (activity == Activity::Feed) {
        QPainterPath bowl(QPointF(9, 29));
        bowl.lineTo(51, 29);
        bowl.quadTo(47, 48, 35, 48);
        bowl.lineTo(25, 48);
        bowl.quadTo(13, 48, 9, 29);
        p.drawPath(bowl);
        p.drawLine(21, 21, 23, 17);
        p.drawLine(34, 20, 37, 15);
    } else if (activity == Activity::Wash) {
        p.drawEllipse(QRectF(11, 27, 25, 25));
        p.drawEllipse(QRectF(36, 12, 16, 16));
        p.drawEllipse(QRectF(17, 10, 7, 7));
    } else {
        p.drawEllipse(QRectF(12, 12, 36, 36));
        QPainterPath seam(QPointF(15, 27));
        seam.cubicTo(32, 23, 42, 28, 46, 39);
        p.drawPath(seam);
    }
    return QIcon(mark);
}

} // namespace

MainWindow::MainWindow(CareManager care, QString savePath, QString notice)
    : care_(std::move(care)), savePath_(std::move(savePath)), sessionNotice_(std::move(notice))
{
    setWindowTitle("爪印小屋  |  宠物养成模拟系统");
    setWindowIcon(PetScene::icon(Species::Cat));
    setMinimumSize(620, 525);

    auto* scroller = new QScrollArea;
    scroller->setWidgetResizable(true);
    setCentralWidget(scroller);
    auto* canvas = new QWidget;
    canvas->setObjectName("canvas");
    scroller->setWidget(canvas);
    setStyleSheet(styles);
    auto* root = new QVBoxLayout(canvas);
    root->setContentsMargins(24, 15, 24, 10);
    root->setSpacing(12);

    auto* header = new QHBoxLayout;
    header->setSpacing(10);
    auto* mark = label();
    mark->setPixmap(pawMark().scaled(48, 48, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    header->addWidget(mark);
    auto* brand = new QVBoxLayout;
    brand->setSpacing(1);
    brand->addWidget(label("爪印小屋", "brand"));
    brand->addWidget(label("宠物养成模拟系统", "muted"));
    header->addLayout(brand);
    header->addStretch();
    header->addWidget(label("养成模式", "muted"));
    auto* modes = new ModePicker;
    modes->setObjectName("mode");
    modes->addItems({"简易养成", "精细养成"});
    modes->setCurrentIndex(static_cast<int>(care_.mode()));
    modes->setAccessibleName("养成模式");
    modes->setMinimumWidth(115);
    header->addWidget(modes);
    auto* inventory = button("打开物品柜", "inventory");
    header->addWidget(inventory);
    root->addLayout(header);

    auto* pets = new QHBoxLayout;
    pets->setSpacing(10);
    for (int i = 0; i < 2; ++i) {
        const auto species = static_cast<Species>(i);
        auto* pet = button(petName(species) + "   ·   " + speciesName(species),
                           i == 0 ? "switchCat" : "switchDog");
        pet->setCheckable(true);
        pet->setIcon(PetScene::icon(species));
        pet->setIconSize(QSize(29, 29));
        pet->setMinimumWidth(164);
        connect(pet, &QPushButton::clicked, this, [this, species] { select(species); });
        pets->addWidget(pet);
        petButtons_[i] = pet;
    }
    pets->addStretch();
    clock_ = label({}, "clock");
    pets->addWidget(clock_);
    root->addLayout(pets);

    dashboard_ = new QGridLayout;
    dashboard_->setHorizontalSpacing(14);
    dashboard_->setVerticalSpacing(12);
    QVBoxLayout *room, *state;
    auto* roomCard = panel(room, 8);
    auto* stateCard = panel(state, 7);
    stateCard->setMinimumWidth(320);
    root->addLayout(dashboard_, 1);

    auto* title = new QHBoxLayout;
    petTitle_ = label({}, "petTitle");
    petSubtitle_ = label({}, "muted");
    statusBadge_ = label();
    statusBadge_->setObjectName("statusBadge");
    title->addWidget(petTitle_);
    title->addWidget(petSubtitle_);
    title->addStretch();
    title->addWidget(statusBadge_);
    room->addLayout(title);
    scene_ = new PetScene;
    room->addWidget(scene_, 1);
    statusHint_ = label({}, "caption");
    statusHint_->setWordWrap(true);
    statusHint_->setMinimumHeight(30);
    room->addWidget(statusHint_);

    auto* stateHeading = new QHBoxLayout;
    stateHeading->addWidget(label("状态与成长", "section"));
    stateHeading->addStretch();
    level_ = label({}, "level");
    stateHeading->addWidget(level_);
    state->addLayout(stateHeading);
    const std::array<const char*, 5> names{"饥饿值（越低越好）", "清洁度", "心情值", "", "成长经验"};
    const std::array<const char*, 5> ids{"hunger", "clean", "mood", "trait", "xp"};
    for (int i = 0; i < 5; ++i) {
        auto* row = new QHBoxLayout;
        auto* key = label(names[i], "muted");
        if (i == 3)
            traitName_ = key;
        values_[i] = label();
        row->addWidget(key);
        row->addStretch();
        row->addWidget(values_[i]);
        state->addLayout(row);
        auto* bar = new QProgressBar;
        bar->setObjectName(ids[i]);
        bar->setAccessibleName(names[i]);
        bar->setRange(0, 100);
        bar->setTextVisible(false);
        bars_[i] = bar;
        state->addWidget(bar);
    }
    traitRule_ = label({}, "caption");
    traitRule_->setWordWrap(true);
    state->addWidget(traitRule_);
    state->addStretch();
    auto* specialCard = new QFrame;
    specialCard->setObjectName("exclusivePanel");
    auto* special = new QHBoxLayout(specialCard);
    special->setContentsMargins(12, 8, 9, 8);
    auto* specialText = new QVBoxLayout;
    specialText->setSpacing(3);
    specialText->addWidget(label("专属道具", "section"));
    exclusiveHint_ = label({}, "caption");
    specialText->addWidget(exclusiveHint_);
    special->addLayout(specialText);
    special->addStretch();
    exclusive_ = button({}, "exclusive");
    special->addWidget(exclusive_);
    state->addWidget(specialCard);

    QVBoxLayout *actions, *stats;
    auto* actionCard = panel(actions, 6);
    auto* statCard = panel(stats, 6);
    statCard->setMinimumWidth(320);
    cards_ = {roomCard, stateCard, actionCard, statCard};
    layoutDashboard();

    auto* tabRow = new QHBoxLayout;
    tabs_ = {button("日常护理", "tabCare"), button("养成日志", "tabJournal")};
    for (int i = 0; i < 2; ++i) {
        tabs_[i]->setCheckable(true);
        tabRow->addWidget(tabs_[i]);
        connect(tabs_[i], &QPushButton::clicked, this, [this, i] { setTab(i); });
    }
    tabRow->addStretch();
    actions->addLayout(tabRow);
    pages_ = new QStackedWidget;
    pages_->setFixedHeight(111);
    actions->addWidget(pages_);
    auto* actionPage = new QWidget;
    auto* actionGrid = new QGridLayout(actionPage);
    actionGrid->setContentsMargins(0, 7, 0, 0);
    actionGrid->setHorizontalSpacing(8);
    const std::array<const char*, 3> buttons{"喂食", "洗澡", "玩耍"};
    const std::array<const char*, 3> buttonIds{"actFeed", "actBath", "actPlay"};
    const std::array<ItemId, 3> daily{ItemId::Kibble, ItemId::Bath, ItemId::Play};
    for (int i = 0; i < 3; ++i) {
        auto* act = new CareButton(buttons[i]);
        act->setObjectName(buttonIds[i]);
        act->setCursor(Qt::PointingHandCursor);
        act->setIcon(careIcon(item(daily[i]).activity));
        act->setIconSize(QSize(20, 20));
        auto* detail = label(item(daily[i]).description, "caption");
        detail->setAlignment(Qt::AlignCenter);
        actionGrid->addWidget(act, 0, i);
        actionGrid->addWidget(detail, 1, i);
        connect(act, &QPushButton::clicked, this, [this, id = daily[i]] { interact(id); });
    }
    receipt_ = label("给它喂食、洗澡，或者陪它玩一会儿。", "receipt");
    receipt_->setWordWrap(true);
    receipt_->setMinimumHeight(34);
    actionGrid->addWidget(receipt_, 2, 0, 1, 3);
    pages_->addWidget(actionPage);

    auto* logPage = new QWidget;
    auto* logLayout = new QVBoxLayout(logPage);
    logLayout->setContentsMargins(0, 4, 0, 0);
    journalEmpty_ = label("完成一次护理后，日志会出现在这里。", "muted");
    logLayout->addWidget(journalEmpty_);
    journal_ = new QTableWidget(0, 4);
    journal_->setHorizontalHeaderLabels({"时间", "互动", "经验", "状态评分"});
    journal_->verticalHeader()->hide();
    journal_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    journal_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    journal_->setSelectionMode(QAbstractItemView::NoSelection);
    journal_->setAlternatingRowColors(true);
    journal_->setShowGrid(false);
    journal_->verticalHeader()->setDefaultSectionSize(23);
    journal_->setMinimumHeight(40);
    journal_->setAccessibleName("近期护理记录");
    logLayout->addWidget(journal_);
    pages_->addWidget(logPage);
    setTab(0);

    stats->addWidget(label("养成统计", "section"));
    auto* numbers = new QGridLayout;
    numbers->setContentsMargins(0, 4, 0, 2);
    const std::array<const char*, 3> metricNames{"养成天数", "互动次数", "平均状态"};
    const std::array<const char*, 3> statIds{"statDays", "statActions", "statAverage"};
    for (int i = 0; i < 3; ++i) {
        auto* tile = new QFrame;
        tile->setObjectName("statTile");
        auto* tileLayout = new QVBoxLayout(tile);
        tileLayout->setContentsMargins(10, 5, 8, 6);
        tileLayout->setSpacing(0);
        stats_[i] = label({}, "number");
        stats_[i]->setObjectName(statIds[i]);
        stats_[i]->setStyleSheet("font-size: 21px; font-weight: 700; color: #385d48");
        stats_[i]->setAccessibleName(metricNames[i]);
        tileLayout->addWidget(stats_[i]);
        tileLayout->addWidget(label(metricNames[i], "caption"));
        numbers->addWidget(tile, 0, i);
        numbers->setColumnStretch(i, 1);
    }
    stats->addLayout(numbers);
    stats->addStretch();
    auto* method = label("统计按只记录，评分来自领养、定时刷新和成功互动。", "caption");
    method->setWordWrap(true);
    stats->addWidget(method);

    storage_ = label({}, "storage");
    storage_->setWordWrap(true);
    root->addWidget(storage_);

    connect(inventory, &QPushButton::clicked, this, &MainWindow::showInventory);
    connect(exclusive_, &QPushButton::clicked, this, [this] { interact(care_.current().exclusiveItem()); });
    connect(modes, &QComboBox::currentIndexChanged, this, [this](int index) {
        care_.setMode(static_cast<Mode>(index));
        persist();
        updateClock();
    });
    careTimer_.setTimerType(Qt::PreciseTimer);
    careTimer_.setInterval(tickSeconds * 1000);
    connect(&careTimer_, &QTimer::timeout, this, [this] {
        care_.tick();
        refresh();
        persist();
        updateClock();
    });
    connect(&countdown_, &QTimer::timeout, this, &MainWindow::updateClock);
    careTimer_.start();
    countdown_.start(500);
    updateClock();
    refresh();
    persist();

    const QSize available = screen()->availableGeometry().size();
    resize(qMin(1120, available.width() - 36), qMin(770, available.height() - 40));
}

void MainWindow::resizeEvent(QResizeEvent* event)
{
    QMainWindow::resizeEvent(event);
    if (cards_[0])
        layoutDashboard();
}

void MainWindow::layoutDashboard()
{
    const bool compact = width() < 880;
    if (dashboard_->count() && compact == compact_)
        return;

    for (auto* card : cards_)
        dashboard_->removeWidget(card);

    compact_ = compact;
    if (compact) {
        dashboard_->setColumnStretch(0, 1);
        dashboard_->setColumnStretch(1, 0);
        dashboard_->setRowStretch(0, 0);
        dashboard_->addWidget(cards_[0], 0, 0, 1, 2);
        dashboard_->addWidget(cards_[2], 1, 0, 1, 2);
        dashboard_->addWidget(cards_[1], 2, 0, 1, 2);
        dashboard_->addWidget(cards_[3], 3, 0, 1, 2);
    } else {
        dashboard_->setColumnStretch(0, 3);
        dashboard_->setColumnStretch(1, 2);
        dashboard_->setRowStretch(0, 1);
        dashboard_->addWidget(cards_[0], 0, 0);
        dashboard_->addWidget(cards_[1], 0, 1);
        dashboard_->addWidget(cards_[2], 1, 0);
        dashboard_->addWidget(cards_[3], 1, 1);
    }
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    if (!persist() && QMessageBox::question(this, "存档写入失败",
            QString("无法保存本次进度。仍要退出吗？\n%1").arg(saveError_),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::No) {
        event->ignore();
        return;
    }
    QMainWindow::closeEvent(event);
}

void MainWindow::select(Species species)
{
    if (care_.selected() != species)
        receipt_->setText(QString("已切换到 %1。").arg(petName(species)));
    care_.select(species);
    refresh();
    persist();
}

void MainWindow::interact(ItemId id)
{
    const ActionResult result = care_.interact(id, QDateTime::currentDateTime());
    if (result.status != ActionStatus::Applied) {
        switch (result.status) {
        case ActionStatus::Locked: receipt_->setText("该道具在 3 级解锁。"); break;
        case ActionStatus::Empty: receipt_->setText("道具已用完，继续升级可以补货。"); break;
        case ActionStatus::WrongPet: receipt_->setText("这件道具只适用于另一只宠物。"); break;
        case ActionStatus::Applied: break;
        }
        return;
    }
    QStringList lines{item(id).name};
    const Effect& delta = result.actual;
    if (delta.hunger)
        lines << difference("饥饿", delta.hunger);
    if (delta.clean)
        lines << difference("清洁", delta.clean);
    if (delta.mood)
        lines << difference("心情", delta.mood);
    if (delta.bond)
        lines << difference(care_.current().traitName(), delta.bond);
    lines << difference("经验", delta.xp);
    if (result.exclusiveUnlocked)
        lines << "已解锁专属道具";
    else if (result.levelsGained)
        lines << "升级，物品已补充";
    if (result.recovered)
        lines << "恢复平稳";
    receipt_->setText(lines.join(" · "));
    setTab(0);
    scene_->celebrate(id);
    refresh();
    persist();
}

void MainWindow::setTab(int index)
{
    pages_->setCurrentIndex(index);
    for (int i = 0; i < 2; ++i)
        tabs_[i]->setChecked(index == i);
    if (index == 1)
        renderJournal();
}

void MainWindow::refresh()
{
    const Pet& pet = care_.current();
    const PetState& state = pet.state();
    const Vitals& vitals = state.vitals;

    for (int i = 0; i < 2; ++i)
        petButtons_[i]->setChecked(i == static_cast<int>(pet.species()));
    petTitle_->setText(petName(pet.species()));
    petSubtitle_->setText(speciesName(pet.species()) + "的房间");
    scene_->setPet(pet.species(), state.warningMask != 0);
    level_->setText(QString("Lv. %1").arg(pet.level()));
    statusBadge_->setProperty("role", state.warningMask ? "warning" : "good");
    repolish(statusBadge_);
    if (state.warningMask) {
        const int active = vitals.warningMask();
        statusBadge_->setText(active ? "待护理" : "恢复中");
        const QString warning = active ? warningNames(active) : "先前异常：" + warningNames(state.warningMask);
        statusHint_->setText(QString("%1 · 有效护理 %2/2。恢复需饥饿 ≤60，清洁与心情 ≥40。")
                             .arg(warning)
                             .arg(state.recoveryCare));
    } else {
        statusBadge_->setText("状态平稳");
        statusHint_->setText(QString("当前状态评分 %1 / 100").arg(oneDecimal(vitals.score())));
    }

    traitName_->setText(pet.traitName());
    bars_[3]->setAccessibleName(pet.traitName());
    traitRule_->setText(pet.traitRule());
    const std::array<int, 5> numbers{vitals.hunger(), vitals.clean(), vitals.mood(), state.bond, pet.xpInLevel()};
    for (int i = 0; i < 5; ++i) {
        bars_[i]->setValue(numbers[i]);
        values_[i]->setText(QString("%1 / 100").arg(numbers[i]));
    }

    const ItemId id = pet.exclusiveItem();
    const auto availability = pet.availability(id);
    const QString title = item(id).name;
    if (availability == ActionStatus::Applied) {
        exclusive_->setText(QString("%1 ×%2").arg(title).arg(state.stock[static_cast<int>(id)]));
        exclusiveHint_->setText("可使用");
    } else if (availability == ActionStatus::Locked) {
        exclusive_->setText(title + " · 3 级锁定");
        const int remaining = (item(id).requiredLevel - 1) * xpPerLevel - state.totalXp;
        exclusiveHint_->setText(QString("还差 %1 XP").arg(remaining));
    } else {
        exclusive_->setText(title + " · 已用完");
        exclusiveHint_->setText("下次升级补货");
    }
    exclusive_->setToolTip(item(id).description);
    exclusive_->setEnabled(availability == ActionStatus::Applied);
    stats_[0]->setText(QString::number(state.stats.days(QDate::currentDate())));
    stats_[1]->setText(QString::number(state.stats.interactions()));
    stats_[2]->setText(oneDecimal(state.stats.average()));
    if (pages_->currentIndex() == 1)
        renderJournal();
}

void MainWindow::renderJournal()
{
    const auto& entries = care_.current().state().history;
    journalEmpty_->setVisible(entries.empty());
    journal_->setVisible(!entries.empty());
    journal_->setRowCount(static_cast<int>(entries.size()));
    int row = 0;
    for (auto it = entries.rbegin(); it != entries.rend(); ++it, ++row) {
        const std::array<QString, 4> cells{it->time.toLocalTime().toString("MM-dd HH:mm"), item(it->item).name,
                                          QString("+%1").arg(it->xp), oneDecimal(it->scoreSum / 3.0)};
        for (int column = 0; column < 4; ++column) {
            auto* cell = new QTableWidgetItem(cells[column]);
            cell->setTextAlignment(Qt::AlignCenter);
            journal_->setItem(row, column, cell);
        }
    }
}

void MainWindow::showInventory()
{
    const Pet& pet = care_.current();
    auto* dialog = new QDialog(this);
    dialog->setObjectName("inventoryDialog");
    dialog->setWindowTitle("物品柜");
    dialog->setWindowModality(Qt::WindowModal);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    auto* layout = new QVBoxLayout(dialog);
    layout->setContentsMargins(19, 16, 19, 16);
    layout->setSpacing(8);
    layout->addWidget(label(QString("%1的物品柜").arg(petName(pet.species())), "petTitle"));
    layout->addWidget(label("升级补充有限物品。专属道具从 3 级开始领取。", "muted"));

    for (ItemId id : {ItemId::Kibble, ItemId::Feast, ItemId::Groom, ItemId::Bell, pet.exclusiveItem()}) {
        const Item& supply = item(id);
        QVBoxLayout* details;
        auto* rowCard = panel(details, 2);
        auto* row = new QHBoxLayout;
        auto* entry = new QVBoxLayout;
        entry->addWidget(label(supply.name, "section"));
        entry->addWidget(label(supply.description, "caption"));
        row->addLayout(entry);
        row->addStretch();
        const int quantity = pet.state().stock[static_cast<int>(id)];
        const auto status = pet.availability(id);
        QString action = supply.limited ? QString("使用 ×%1").arg(quantity) : "使用";
        if (status == ActionStatus::Locked)
            action = "3 级解锁";
        else if (status == ActionStatus::Empty)
            action = "已用完";
        const QByteArray name = QString("item%1").arg(static_cast<int>(id)).toLatin1();
        auto* use = button(action, name.constData());
        use->setAccessibleName(supply.name + "，" + action);
        use->setEnabled(status == ActionStatus::Applied);
        row->addWidget(use);
        details->addLayout(row);
        layout->addWidget(rowCard);
        connect(use, &QPushButton::clicked, dialog, [this, dialog, id] {
            interact(id);
            dialog->accept();
        });
    }
    auto* close = button("返回小屋", "closeInventory");
    layout->addWidget(close, 0, Qt::AlignRight);
    connect(close, &QPushButton::clicked, dialog, &QDialog::reject);
    dialog->resize(530, dialog->sizeHint().height());
    dialog->open();
}

bool MainWindow::persist()
{
    if (savePath_.isEmpty()) {
        storage_->setText(sessionNotice_.isEmpty() ? QString("临时会话 · 进度仅保留在本次运行") : sessionNotice_);
        return true;
    }
    saveError_ = SaveStore(savePath_).save(care_);
    storage_->setProperty("error", !saveError_.isEmpty());
    repolish(storage_);
    if (!saveError_.isEmpty()) {
        storage_->setText("自动保存失败 · " + saveError_);
    } else {
        const QString status = QString("本地进度已保存  ·  %1").arg(QTime::currentTime().toString("HH:mm:ss"));
        storage_->setText(sessionNotice_.isEmpty() ? status : sessionNotice_ + "\n" + status);
    }
    storage_->setToolTip(savePath_);
    return saveError_.isEmpty();
}

void MainWindow::updateClock()
{
    const int seconds = qMax(0, (careTimer_.remainingTime() + 999) / 1000);
    clock_->setText(QString("下次刷新 %1 秒").arg(seconds));
    clock_->setToolTip(care_.mode() == Mode::Easy ? "每 15 秒：饥饿 +2，清洁 −1，心情 −1。"
                                                : "每 15 秒：饥饿 +4，清洁 −2，心情 −2。");
}
