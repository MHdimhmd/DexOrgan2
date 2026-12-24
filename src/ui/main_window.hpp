#pragma once
#include "dexorgan/history_store.hpp"
#include "dexorgan/organizer.hpp"
#include "glass_surface.hpp"
#include <QMainWindow>
#include <QPushButton>
#include <QPoint>
#include <QPointer>
#include <QStandardItemModel>
#include <QPropertyAnimation>
#include <QThread>
#include <atomic>
#include <vector>

class QStackedWidget;
class QTableView;
class QLabel;
class QPushButton;
class QSlider;
class QComboBox;
class QCheckBox;
class QMouseEvent;
class QEnterEvent;
class QShowEvent;
class QGraphicsOpacityEffect;
class QCloseEvent;

class MotionButton final : public QPushButton {
    Q_OBJECT
    Q_PROPERTY(qreal hoverProgress READ hoverProgress WRITE setHoverProgress)
public:
    explicit MotionButton(const QString& text, QWidget* parent = nullptr);
    [[nodiscard]] qreal hoverProgress() const noexcept { return hover_progress_; }
    void setHoverProgress(qreal value);
    void setMotionEnabled(bool enabled);
protected:
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
private:
    qreal hover_progress_{0.0};
    QPropertyAnimation* hover_animation_{nullptr};
    bool motion_enabled_{true};
};

class MainWindow final : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void closeEvent(QCloseEvent* event) override;
    void showEvent(QShowEvent* event) override;

private:
    enum class Page { Dashboard, Organize, Categories, Icons, History, Settings };
    GlassSurface* surface_{nullptr};
    QWidget* header_{nullptr};
    QStackedWidget* pages_{nullptr};
    QStandardItemModel* preview_model_{nullptr};
    QTableView* preview_table_{nullptr};
    QLabel* status_label_{nullptr};
    QLabel* files_stat_{nullptr};
    QLabel* organized_stat_{nullptr};
    QLabel* unknown_stat_{nullptr};
    QLabel* shortcuts_stat_{nullptr};
    QPushButton* scan_button_{nullptr};
    QPushButton* organize_button_{nullptr};
    QSlider* opacity_slider_{nullptr};
    QComboBox* profile_combo_{nullptr};
    QCheckBox* animations_check_{nullptr};
    QComboBox* icon_category_combo_{nullptr};
    QComboBox* icon_name_combo_{nullptr};
    QLabel* icon_preview_label_{nullptr};
    QWidget* history_page_{nullptr};

    dexorgan::HistoryStore history_;
    std::vector<dexorgan::MoveProposal> proposals_;
    std::atomic_bool cancel_requested_{false};
    QPointer<QThread> active_thread_;
    QPoint drag_offset_;
    bool dragging_{false};
    bool animations_enabled_{true};
    bool closing_{false};
    bool shown_once_{false};
    QGraphicsOpacityEffect* pages_effect_{nullptr};
    QPropertyAnimation* close_animation_{nullptr};
    QPropertyAnimation* open_animation_{nullptr};

    QWidget* build_dashboard();
    QWidget* build_organize_page();
    QWidget* build_categories_page();
    QWidget* build_icons_page();
    QWidget* build_history_page();
    QWidget* build_settings_page();
    void navigate(Page page);
    void start_scan();
    void execute_selected();
    void populate_preview();
    void refresh_history();
    void refresh_stats();
    void persist_icon_assignment();
    void apply_native_window_effects();
    void animate_page_change();
    void set_status(const QString& text);
};
