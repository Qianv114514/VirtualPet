#pragma once

#include "CareModel.h"
#include <QElapsedTimer>
#include <QTimer>
#include <QWidget>

class PetScene final : public QWidget {
public:
    explicit PetScene(QWidget* parent = nullptr);
    void setPet(garden::Species species, bool needsCare);
    void celebrate(garden::ItemId id);
    static QIcon icon(garden::Species species);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    garden::Species species_ = garden::Species::Cat;
    garden::ItemId item_ = garden::ItemId::Kibble;
    bool alternate_ = false;
    bool needsCare_ = false;
    QElapsedTimer actionTime_;
    QTimer animation_;
};
