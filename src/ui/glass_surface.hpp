#pragma once
#include <QWidget>

class GlassSurface final : public QWidget {
    Q_OBJECT
    Q_PROPERTY(int glassOpacity READ glassOpacity WRITE setGlassOpacity)
public:
    explicit GlassSurface(QWidget* parent = nullptr);
    [[nodiscard]] int glassOpacity() const noexcept { return glass_opacity_; }
    void setGlassOpacity(int opacity);
protected:
    void paintEvent(QPaintEvent* event) override;
private:
    int glass_opacity_{218};
};
