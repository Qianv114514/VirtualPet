#pragma once

#include "CareModel.h"
#include <QMainWindow>
#include <QTimer>
#include <array>

class QLabel;
class QGridLayout;
class QProgressBar;
class QPushButton;
class QStackedWidget;
class QTableWidget;
class PetScene;

class MainWindow final : public QMainWindow {
public:
    MainWindow(garden::CareManager care, QString savePath, QString notice = {});

protected:
    void closeEvent(QCloseEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void select(garden::Species species);
    void interact(garden::ItemId id);
    void setTab(int index);
    void refresh();
    void renderJournal();
    void showInventory();
    void layoutDashboard();
    bool persist();
    void updateClock();

    garden::CareManager care_;
    QString savePath_, sessionNotice_, saveError_;
    PetScene* scene_;
    QLabel *petTitle_, *petSubtitle_, *statusBadge_, *statusHint_, *receipt_, *storage_, *clock_;
    QLabel *level_, *traitName_, *traitRule_, *exclusiveHint_;
    std::array<QLabel*, 5> values_;
    std::array<QProgressBar*, 5> bars_;
    std::array<QLabel*, 3> stats_;
    std::array<QPushButton*, 2> petButtons_, tabs_;
    QPushButton* exclusive_;
    QStackedWidget* pages_;
    QTableWidget* journal_;
    QLabel* journalEmpty_;
    QGridLayout* dashboard_ = nullptr;
    std::array<QWidget*, 4> cards_{};
    bool compact_ = false;
    QTimer careTimer_, countdown_;
};
