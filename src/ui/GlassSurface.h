#pragma once

#include <QWidget>

class GlassSurface final : public QWidget
{
public:
    explicit GlassSurface(QWidget* parent = nullptr);
    static QString styleSheet();

protected:
    void paintEvent(QPaintEvent* event) override;
};
