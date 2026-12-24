#include "main_window.hpp"
#include "dexorgan/desktop_paths.hpp"
#include "dexorgan/file_scanner.hpp"
#include "dexorgan/icon_catalog.hpp"
#include "dexorgan/rule_engine.hpp"

#include <QApplication>
#include <algorithm>
#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QDateTime>
#include <QEnterEvent>
#include <QFormLayout>
#include <QFrame>
#include <QGraphicsOpacityEffect>
#include <QGridLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QSettings>
#include <QSlider>
#include <QSpinBox>
#include <QStackedWidget>
#include <QStandardItem>
#include <QTableView>
#include <QThread>
#include <QVBoxLayout>
#include <utility>
#include <QWidget>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <dwmapi.h>
#endif

using namespace dexorgan;

namespace {
QString qpath(const fs::path& path) { const auto text = path_to_utf8(path); return QString::fromUtf8(text.data(), static_cast<qsizetype>(text.size())); }

QLabel* make_heading(const QString& title, const QString& subtitle = {}) {
    auto* label = new QLabel(title);
    label->setObjectName("PageHeading");
    if (!subtitle.isEmpty()) label->setToolTip(subtitle);
    return label;
}

QFrame* make_stat_card(const QString& title, QLabel*& value_label) {
    auto* card = new QFrame;
    card->setObjectName("StatCard");
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 15, 18, 15);
    layout->setSpacing(6);
    auto* title_label = new QLabel(title.toUpper());
    title_label->setObjectName("MutedLabel");
    value_label = new QLabel("—");
    value_label->setObjectName("StatValue");
    layout->addWidget(title_label);
    layout->addWidget(value_label);
    return card;
}

QPushButton* make_action(const QString& text, bool primary = false, QWidget* parent = nullptr) {
    auto* button = new MotionButton(text, parent);
    button->setObjectName(primary ? "PrimaryButton" : "GhostButton");
    button->setMinimumHeight(38);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

class DragHeader final : public QWidget {
public:
    explicit DragHeader(QWidget* parent = nullptr) : QWidget(parent) { setMouseTracking(true); }
protected:
    void mousePressEvent(QMouseEvent* event) override {
        if (event->button() == Qt::LeftButton) {
            drag_offset_ = event->globalPosition().toPoint() - window()->frameGeometry().topLeft();
            dragging_ = true;
            event->accept();
            return;
        }
        QWidget::mousePressEvent(event);
    }
    void mouseMoveEvent(QMouseEvent* event) override {
        if (dragging_ && (event->buttons() & Qt::LeftButton)) {
            window()->move(event->globalPosition().toPoint() - drag_offset_);
            event->accept();
            return;
        }
        QWidget::mouseMoveEvent(event);
    }
    void mouseReleaseEvent(QMouseEvent* event) override { dragging_ = false; QWidget::mouseReleaseEvent(event); }
private:
    QPoint drag_offset_;
    bool dragging_{false};
};
}

MotionButton::MotionButton(const QString& text, QWidget* parent) : QPushButton(text, parent) {
    setAttribute(Qt::WA_Hover, true);
    hover_animation_ = new QPropertyAnimation(this, "hoverProgress", this);
    hover_animation_->setDuration(145);
    hover_animation_->setEasingCurve(QEasingCurve::OutCubic);
}
void MotionButton::setHoverProgress(qreal value) { hover_progress_ = qBound(0.0, value, 1.0); update(); }
void MotionButton::setMotionEnabled(bool enabled) {
    motion_enabled_ = enabled;
    if (!motion_enabled_) { hover_animation_->stop(); setHoverProgress(0.0); }
}
void MotionButton::enterEvent(QEnterEvent* event) {
    hover_animation_->stop();
    if (motion_enabled_) { hover_animation_->setStartValue(hover_progress_); hover_animation_->setEndValue(1.0); hover_animation_->start(); }
    else setHoverProgress(1.0);
    QPushButton::enterEvent(event);
}
void MotionButton::leaveEvent(QEvent* event) {
    hover_animation_->stop();
    if (motion_enabled_) { hover_animation_->setStartValue(hover_progress_); hover_animation_->setEndValue(0.0); hover_animation_->start(); }
    else setHoverProgress(0.0);
    QPushButton::leaveEvent(event);
}
void MotionButton::paintEvent(QPaintEvent* event) {
    QPushButton::paintEvent(event);
    if (hover_progress_ <= 0.001) return;
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(QColor(255, 255, 255, static_cast<int>(35.0 * hover_progress_)), 1.0));
    painter.setBrush(QColor(255, 255, 255, static_cast<int>(18.0 * hover_progress_)));
    painter.drawRoundedRect(rect().adjusted(1, 1, -1, -1), 10, 10);
}

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent), history_(default_data_directory() / "history.sqlite3") {
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground, true);
    setMinimumSize(900, 620);
    resize(1160, 780);
    setWindowTitle("DexOrgan");

    surface_ = new GlassSurface(this);
    setCentralWidget(surface_);
    auto* outer = new QVBoxLayout(surface_);
    outer->setContentsMargins(22, 16, 22, 18);
    outer->setSpacing(12);

    header_ = new DragHeader(surface_);
    header_->setObjectName("HeaderBar");
    auto* header_layout = new QHBoxLayout(header_);
    header_layout->setContentsMargins(4, 0, 2, 0);
    header_layout->setSpacing(8);
    auto* brand = new QLabel("DEXORGAN");
    brand->setObjectName("BrandLabel");
    auto* version = new QLabel(QString("DESKTOP ORGANIZER  /  %1").arg(DEXORGAN_VERSION));
    version->setObjectName("MutedLabel");
    auto* brand_column = new QVBoxLayout;
    brand_column->setSpacing(1);
    brand_column->addWidget(brand);
    brand_column->addWidget(version);
    header_layout->addLayout(brand_column);
    header_layout->addStretch(1);

    auto* minimize = make_action(QString::fromUtf8("−"), false, header_);
    auto* maximize = make_action(QString::fromUtf8("□"), false, header_);
    auto* close = make_action(QString::fromUtf8("×"), false, header_);
    for (auto* control : {minimize, maximize, close}) {
        control->setFixedSize(38, 34);
        control->setObjectName("WindowControl");
        control->setStyleSheet("QPushButton { color:#303030; background:transparent; border:0; border-radius:9px; font-size:18px; } QPushButton:hover { background:rgba(255,255,255,90); }");
    }
    header_layout->addWidget(minimize);
    header_layout->addWidget(maximize);
    header_layout->addWidget(close);
    connect(minimize, &QPushButton::clicked, this, &QWidget::showMinimized);
    connect(maximize, &QPushButton::clicked, this, [this] { isMaximized() ? showNormal() : showMaximized(); });
    connect(close, &QPushButton::clicked, this, &QWidget::close);
    outer->addWidget(header_);

    auto* nav = new QWidget(surface_);
    auto* nav_layout = new QHBoxLayout(nav);
    nav_layout->setContentsMargins(0, 0, 0, 2);
    nav_layout->setSpacing(6);
    const std::pair<QString, Page> links[] = {
        {"Dashboard", Page::Dashboard}, {"Organize", Page::Organize}, {"Categories", Page::Categories},
        {"Icon Manager", Page::Icons}, {"History", Page::History}, {"Settings", Page::Settings}
    };
    for (const auto& [label, page] : links) {
        auto* button = make_action(label, false, nav);
        button->setMinimumWidth(label == "Icon Manager" ? 112 : 92);
        button->setObjectName("NavButton");
        connect(button, &QPushButton::clicked, this, [this, page] { navigate(page); });
        nav_layout->addWidget(button);
    }
    nav_layout->addStretch(1);
    outer->addWidget(nav);

    pages_ = new QStackedWidget(surface_);
    pages_->addWidget(build_dashboard());
    pages_->addWidget(build_organize_page());
    pages_->addWidget(build_categories_page());
    pages_->addWidget(build_icons_page());
    pages_->addWidget(build_history_page());
    pages_->addWidget(build_settings_page());
    pages_effect_ = new QGraphicsOpacityEffect(pages_);
    pages_effect_->setOpacity(1.0);
    pages_->setGraphicsEffect(pages_effect_);
    outer->addWidget(pages_, 1);

    status_label_ = new QLabel(history_.ready() ? "READY  /  OFFLINE" : "DATABASE ERROR  /  HISTORY DISABLED");
    status_label_->setObjectName("StatusLabel");
    outer->addWidget(status_label_);

    setStyleSheet(R"(
        QWidget { color:#262626; font-family:'Segoe UI'; font-size:10pt; }
        QLabel#BrandLabel { color:#161616; font-size:15pt; font-weight:700; letter-spacing:2px; }
        QLabel#MutedLabel { color:rgba(35,35,35,150); font-size:8pt; letter-spacing:1px; }
        QLabel#PageHeading { color:#202020; font-size:22pt; font-weight:600; }
        QLabel#StatValue { color:#171717; font-size:25pt; font-weight:600; }
        QLabel#StatusLabel { color:rgba(30,30,30,150); font-size:8pt; letter-spacing:1px; padding-left:5px; }
        QFrame#StatCard { background:rgba(255,255,255,58); border:1px solid rgba(255,255,255,125); border-radius:17px; }
        QFrame#ContentCard { background:rgba(255,255,255,55); border:1px solid rgba(255,255,255,125); border-radius:16px; }
        QPushButton#PrimaryButton { color:#f8f8f8; background:#282828; border:1px solid #282828; border-radius:11px; padding:8px 17px; font-weight:600; }
        QPushButton#PrimaryButton:hover { background:#444444; }
        QPushButton#GhostButton, QPushButton#NavButton { color:#282828; background:rgba(255,255,255,52); border:1px solid rgba(255,255,255,115); border-radius:10px; padding:7px 12px; }
        QPushButton#GhostButton:hover, QPushButton#NavButton:hover { background:rgba(255,255,255,125); }
        QTableView { background:rgba(255,255,255,65); alternate-background-color:rgba(235,235,235,75); border:1px solid rgba(255,255,255,135); border-radius:13px; gridline-color:rgba(70,70,70,35); selection-background-color:rgba(80,80,80,45); selection-color:#171717; }
        QHeaderView::section { background:rgba(255,255,255,120); color:#363636; border:0; padding:9px; font-weight:600; }
        QComboBox, QSlider, QCheckBox { color:#262626; }
        QComboBox { background:rgba(255,255,255,90); border:1px solid rgba(255,255,255,150); border-radius:8px; padding:7px; min-width:150px; }
        QCheckBox { spacing:9px; }
        QCheckBox::indicator { width:16px; height:16px; }
    )");

    QSettings settings;
    const int saved_opacity = settings.value("appearance/glassOpacity", 218).toInt();
    surface_->setGlassOpacity(saved_opacity);
    if (opacity_slider_) opacity_slider_->setValue(saved_opacity);
    animations_enabled_ = settings.value("performance/animations", true).toBool();
    if (animations_check_) animations_check_->setChecked(animations_enabled_);
    if (profile_combo_) profile_combo_->setCurrentText(settings.value("performance/profile", "Balanced").toString());
    for (auto* button : findChildren<MotionButton*>()) button->setMotionEnabled(animations_enabled_);
    refresh_stats();
    apply_native_window_effects();
}

MainWindow::~MainWindow() {
    cancel_requested_.store(true);
    if (active_thread_ && active_thread_->isRunning()) {
        active_thread_->wait();
    }
}

QWidget* MainWindow::build_dashboard() {
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(6, 8, 6, 6);
    layout->setSpacing(17);
    layout->addWidget(make_heading("Desktop Overview", "A clear view of your desktop, kept local and offline."));

    auto* stats = new QGridLayout;
    stats->setSpacing(12);
    stats->addWidget(make_stat_card("Files scanned", files_stat_), 0, 0);
    stats->addWidget(make_stat_card("Ready to organize", organized_stat_), 0, 1);
    stats->addWidget(make_stat_card("Unknown files", unknown_stat_), 0, 2);
    stats->addWidget(make_stat_card("Shortcuts", shortcuts_stat_), 0, 3);
    layout->addLayout(stats);

    auto* actions = new QFrame;
    actions->setObjectName("ContentCard");
    auto* action_layout = new QVBoxLayout(actions);
    action_layout->setContentsMargins(22, 20, 22, 20);
    action_layout->setSpacing(12);
    auto* title = new QLabel("Organize with confidence");
    title->setStyleSheet("font-size:15pt;font-weight:600;");
    auto* description = new QLabel("DexOrgan scans the Desktop folder, suggests categories and shows every destination before moving anything.");
    description->setWordWrap(true);
    description->setStyleSheet("color:rgba(35,35,35,175);");
    auto* row = new QHBoxLayout;
    scan_button_ = make_action("Scan Desktop", true, actions);
    auto* open_organize = make_action("Review Preview", false, actions);
    connect(scan_button_, &QPushButton::clicked, this, &MainWindow::start_scan);
    connect(open_organize, &QPushButton::clicked, this, [this] { navigate(Page::Organize); });
    row->addWidget(scan_button_); row->addWidget(open_organize); row->addStretch(1);
    action_layout->addWidget(title);
    action_layout->addWidget(description);
    action_layout->addLayout(row);
    layout->addWidget(actions);

    auto* note = new QLabel("SAFE BY DEFAULT  /  UNKNOWN FILES STAY IN PLACE  /  NO OVERWRITE");
    note->setObjectName("MutedLabel");
    layout->addWidget(note);
    layout->addStretch(1);
    return page;
}

QWidget* MainWindow::build_organize_page() {
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(6, 8, 6, 6);
    layout->setSpacing(12);
    layout->addWidget(make_heading("Organization Preview", "Review proposed moves. Nothing is changed until you confirm."));
    auto* row = new QHBoxLayout;
    auto* scan_again = make_action("Rescan Desktop", false, page);
    organize_button_ = make_action("Confirm & Organize", true, page);
    connect(scan_again, &QPushButton::clicked, this, &MainWindow::start_scan);
    connect(organize_button_, &QPushButton::clicked, this, &MainWindow::execute_selected);
    row->addWidget(scan_again); row->addWidget(organize_button_); row->addStretch(1);
    layout->addLayout(row);

    preview_model_ = new QStandardItemModel(this);
    preview_model_->setHorizontalHeaderLabels({"Move", "File", "Category", "Destination", "Status"});
    preview_table_ = new QTableView(page);
    preview_table_->setModel(preview_model_);
    preview_table_->setAlternatingRowColors(true);
    preview_table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    preview_table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    preview_table_->verticalHeader()->hide();
    preview_table_->horizontalHeader()->setStretchLastSection(true);
    preview_table_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    preview_table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    preview_table_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    preview_table_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    layout->addWidget(preview_table_, 1);
    return page;
}

QWidget* MainWindow::build_categories_page() {
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(6, 8, 6, 6);
    layout->setSpacing(14);
    layout->addWidget(make_heading("Categories", "Default groups used by the local rule engine."));
    auto* card = new QFrame; card->setObjectName("ContentCard");
    auto* grid = new QGridLayout(card); grid->setContentsMargins(20, 18, 20, 18); grid->setSpacing(14);
    const QStringList names = {"Photos", "Videos", "Music", "PDF", "Office", "Programming", "University", "Applications", "Archives", "Text", "Other", "Unknown"};
    const QStringList icons = {"image", "video", "music", "file-text", "briefcase-business", "code-2", "graduation-cap", "app-window", "archive", "file-text", "folder", "folder"};
    for (int i = 0; i < names.size(); ++i) {
        auto* item = new QLabel(QString("◈   %1\n      %2").arg(names[i], icons[i]));
        item->setMinimumHeight(54);
        item->setStyleSheet("background:rgba(255,255,255,65);border:1px solid rgba(255,255,255,110);border-radius:11px;padding:8px;font-weight:600;");
        grid->addWidget(item, i / 3, i % 3);
    }
    layout->addWidget(card);
    auto* info = new QLabel("Unknown files are excluded from automatic organization. Category editing and custom rule authoring are reserved for the next implementation milestone.");
    info->setWordWrap(true); info->setStyleSheet("color:rgba(35,35,35,165);");
    layout->addWidget(info); layout->addStretch(1);
    return page;
}

QWidget* MainWindow::build_icons_page() {
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(6, 8, 6, 6); layout->setSpacing(14);
    layout->addWidget(make_heading("Icon Manager", "Choose a monochrome built-in icon for each category."));
    auto* card = new QFrame; card->setObjectName("ContentCard");
    auto* form = new QFormLayout(card); form->setContentsMargins(22, 22, 22, 22); form->setSpacing(16);
    icon_category_combo_ = new QComboBox(card);
    for (const auto category : {Category::Media, Category::Photos, Category::Videos, Category::Music, Category::Documents, Category::Pdf, Category::Text, Category::Office, Category::Programming, Category::University, Category::Applications, Category::Archives, Category::Other, Category::Unknown})
        icon_category_combo_->addItem(QString::fromStdString(to_string(category)));
    icon_name_combo_ = new QComboBox(card);
    for (const auto& icon : {"image", "video", "music", "file-text", "code-2", "briefcase-business", "graduation-cap", "app-window", "gamepad-2", "archive", "download", "wrench", "monitor", "folder"})
        icon_name_combo_->addItem(QString::fromLatin1(icon));
    icon_preview_label_ = new QLabel("image");
    icon_preview_label_->setAlignment(Qt::AlignCenter);
    icon_preview_label_->setMinimumSize(130, 100);
    icon_preview_label_->setStyleSheet("font-size:18pt;font-weight:600;background:rgba(255,255,255,70);border:1px solid rgba(255,255,255,130);border-radius:14px;");
    form->addRow("Category", icon_category_combo_);
    form->addRow("Built-in icon", icon_name_combo_);
    form->addRow("Preview", icon_preview_label_);
    auto* save = make_action("Save Icon Assignment", true, card);
    form->addRow("", save);
    connect(icon_name_combo_, &QComboBox::currentTextChanged, this, [this](const QString& name) { if (icon_preview_label_) icon_preview_label_->setText(name); });
    connect(save, &QPushButton::clicked, this, &MainWindow::persist_icon_assignment);
    connect(icon_category_combo_, &QComboBox::currentTextChanged, this, [this](const QString& category) {
        QSettings settings;
        const auto saved = settings.value("icons/" + category, category == "Media" ? "image" : "folder").toString();
        const int index = icon_name_combo_->findText(saved);
        if (index >= 0) icon_name_combo_->setCurrentIndex(index);
    });
    layout->addWidget(card); layout->addStretch(1);
    return page;
}

QWidget* MainWindow::build_history_page() {
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(6, 8, 6, 6); layout->setSpacing(12);
    layout->addWidget(make_heading("Operation History", "Local transaction records stored in SQLite."));
    auto* history_actions = new QHBoxLayout;
    auto* refresh = make_action("Refresh History", false, page);
    auto* undo = make_action("Undo Selected Move", true, page);
    connect(refresh, &QPushButton::clicked, this, &MainWindow::refresh_history);
    history_actions->addWidget(refresh);
    history_actions->addWidget(undo);
    history_actions->addStretch(1);
    layout->addLayout(history_actions);
    history_page_ = new QWidget(page);
    auto* history_layout = new QVBoxLayout(history_page_); history_layout->setContentsMargins(0, 0, 0, 0);
    auto* table = new QTableView(history_page_);
    auto* model = new QStandardItemModel(table);
    model->setHorizontalHeaderLabels({"ID", "Operation", "Source", "Destination", "Status"});
    table->setModel(model); table->setAlternatingRowColors(true); table->verticalHeader()->hide();
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->horizontalHeader()->setStretchLastSection(true);
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    history_layout->addWidget(table);
    connect(undo, &QPushButton::clicked, this, [this, table, model] {
        const int row = table->currentIndex().row();
        if (row < 0 || !model->item(row, 0)) { set_status("Select a completed move to undo."); return; }
        const auto id = model->item(row, 0)->text().toLongLong();
        const auto records = history_.recent_operations(500);
        const auto found = std::find_if(records.begin(), records.end(), [id](const OperationRecord& item) { return item.id == id; });
        if (found == records.end()) { set_status("History record was not found."); return; }
        if (active_thread_ && active_thread_->isRunning()) { set_status("A background task is already running."); return; }
        const auto record = *found;
        set_status("UNDO IN PROGRESS  /  CHECKING ORIGINAL PATH");
        auto* worker = QThread::create([this, record] {
            Organizer organizer(&history_);
            std::string error;
            const bool success = organizer.undo(record, error);
            const QString result = success ? QStringLiteral("UNDO COMPLETE") : QStringLiteral("UNDO BLOCKED  /  ") + QString::fromStdString(error);
            QMetaObject::invokeMethod(this, [this, result] { set_status(result); refresh_history(); }, Qt::QueuedConnection);
        });
        active_thread_ = worker;
        connect(worker, &QThread::finished, this, [this, worker] {
            if (active_thread_ == worker) active_thread_ = nullptr;
            worker->deleteLater();
        });
        worker->start();
    });
    layout->addWidget(history_page_, 1);
    refresh_history();
    return page;
}

QWidget* MainWindow::build_settings_page() {
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(6, 8, 6, 6); layout->setSpacing(14);
    layout->addWidget(make_heading("Settings", "Monochrome appearance and performance controls."));
    auto* card = new QFrame; card->setObjectName("ContentCard");
    auto* form = new QFormLayout(card); form->setContentsMargins(22, 22, 22, 22); form->setSpacing(18);
    opacity_slider_ = new QSlider(Qt::Horizontal, card); opacity_slider_->setRange(120, 248); opacity_slider_->setValue(218);
    profile_combo_ = new QComboBox(card); profile_combo_->addItems({"Ultra Low Memory", "Balanced", "Liquid"}); profile_combo_->setCurrentText("Balanced");
    animations_check_ = new QCheckBox("Enable event-driven animations", card); animations_check_->setChecked(true);
    form->addRow("Glass opacity", opacity_slider_);
    form->addRow("Performance profile", profile_combo_);
    form->addRow("Motion", animations_check_);
    connect(opacity_slider_, &QSlider::valueChanged, this, [this](int value) {
        surface_->setGlassOpacity(value); QSettings().setValue("appearance/glassOpacity", value);
    });
    connect(animations_check_, &QCheckBox::toggled, this, [this](bool enabled) {
        animations_enabled_ = enabled;
        QSettings().setValue("performance/animations", enabled);
        for (auto* button : findChildren<MotionButton*>()) button->setMotionEnabled(enabled);
    });
    connect(profile_combo_, &QComboBox::currentTextChanged, this, [this](const QString& profile) {
        QSettings().setValue("performance/profile", profile);
        if (profile == "Ultra Low Memory") {
            if (animations_check_) animations_check_->setChecked(false);
            if (opacity_slider_) opacity_slider_->setValue(232);
        } else if (profile == "Liquid") {
            if (animations_check_) animations_check_->setChecked(true);
            if (opacity_slider_) opacity_slider_->setValue(190);
        } else {
            if (animations_check_) animations_check_->setChecked(true);
            if (opacity_slider_) opacity_slider_->setValue(218);
        }
    });
    layout->addWidget(card);
    auto* note = new QLabel("Animations stop when there is no interaction. Background scanning and file operations run outside the UI thread.");
    note->setWordWrap(true); note->setStyleSheet("color:rgba(35,35,35,165);");
    layout->addWidget(note); layout->addStretch(1);
    return page;
}

void MainWindow::navigate(Page page) {
    const int index = static_cast<int>(page);
    if (!pages_ || index < 0 || index >= pages_->count()) return;
    if (pages_->currentIndex() == index) return;
    pages_->setCurrentIndex(index);
    if (page == Page::History) refresh_history();
    if (animations_enabled_ && pages_effect_) {
        auto* animation = new QPropertyAnimation(pages_effect_, "opacity", this);
        animation->setDuration(175); animation->setStartValue(0.72); animation->setEndValue(1.0);
        animation->setEasingCurve(QEasingCurve::OutCubic);
        connect(animation, &QPropertyAnimation::finished, animation, &QObject::deleteLater);
        animation->start();
    }
}

void MainWindow::start_scan() {
    if (active_thread_ && active_thread_->isRunning()) { set_status("A background task is already running."); return; }
    cancel_requested_.store(false);
    if (scan_button_) scan_button_->setEnabled(false);
    if (organize_button_) organize_button_->setEnabled(false);
    set_status("SCANNING DESKTOP  /  WORKER THREAD");
    const fs::path desktop = desktop_directory();
    const fs::path target = default_data_directory() / "Organized";
    auto* worker = QThread::create([this, desktop, target] {
        FileScanner scanner;
        const auto report = scanner.scan(desktop);
        RuleEngine engine;
        Organizer organizer;
        auto moves = organizer.preview(report.files, target, engine);
        QStringList warnings;
        for (const auto& warning : report.warnings) warnings.push_back(QString::fromStdString(warning));
        QMetaObject::invokeMethod(this, [this, files = report.files.size(), warnings, moves = std::move(moves)]() mutable {
            proposals_ = std::move(moves);
            populate_preview();
            refresh_stats();
            if (scan_button_) scan_button_->setEnabled(true);
            if (organize_button_) organize_button_->setEnabled(true);
            set_status(QString("SCAN COMPLETE  /  %1 ITEMS  /  %2 WARNINGS").arg(static_cast<qulonglong>(files)).arg(warnings.size()));
            if (!warnings.isEmpty()) setToolTip(warnings.join("\n"));
        }, Qt::QueuedConnection);
    });
    active_thread_ = worker;
    connect(worker, &QThread::finished, this, [this, worker] {
        if (active_thread_ == worker) active_thread_ = nullptr;
        worker->deleteLater();
    });
    worker->start();
}

void MainWindow::execute_selected() {
    if (active_thread_ && active_thread_->isRunning()) { set_status("A background task is already running."); return; }
    std::vector<MoveProposal> selected;
    for (int row = 0; row < preview_model_->rowCount(); ++row) {
        auto proposal = proposals_.at(static_cast<std::size_t>(row));
        const auto* check = preview_model_->item(row, 0);
        proposal.selected = check && check->checkState() == Qt::Checked;
        if (proposal.selected && proposal.safe) selected.push_back(std::move(proposal));
    }
    if (selected.empty()) { set_status("No safe items are selected."); return; }
    if (scan_button_) scan_button_->setEnabled(false);
    if (organize_button_) organize_button_->setEnabled(false);
    set_status("ORGANIZING  /  SAFE TRANSFER IN PROGRESS");
    auto* worker = QThread::create([this, selected = std::move(selected)]() mutable {
        Organizer organizer(&history_);
        auto result = organizer.execute(std::move(selected), &cancel_requested_);
        QMetaObject::invokeMethod(this, [this, result = std::move(result)]() mutable {
            for (const auto& completed : result) {
                for (auto& original : proposals_) if (original.id == completed.id) original = completed;
            }
            populate_preview(); refresh_stats(); refresh_history();
            if (scan_button_) scan_button_->setEnabled(true);
            if (organize_button_) organize_button_->setEnabled(true);
            set_status("ORGANIZATION TASK FINISHED  /  REVIEW EACH RESULT");
        }, Qt::QueuedConnection);
    });
    active_thread_ = worker;
    connect(worker, &QThread::finished, this, [this, worker] {
        if (active_thread_ == worker) active_thread_ = nullptr;
        worker->deleteLater();
    });
    worker->start();
}

void MainWindow::populate_preview() {
    if (!preview_model_) return;
    preview_model_->removeRows(0, preview_model_->rowCount());
    for (const auto& proposal : proposals_) {
        auto* check = new QStandardItem;
        check->setCheckable(true);
        check->setCheckState(proposal.selected && proposal.safe ? Qt::Checked : Qt::Unchecked);
        check->setEnabled(proposal.safe);
        check->setEditable(false);
        auto* file = new QStandardItem(qpath(proposal.source.filename()));
        auto* category = new QStandardItem(QString::fromStdString(to_string(proposal.category)));
        auto* destination = new QStandardItem(proposal.destination.empty() ? QStringLiteral("—") : qpath(proposal.destination));
        auto* status = new QStandardItem(QString::fromStdString(proposal.status));
        for (auto* item : {file, category, destination, status}) item->setEditable(false);
        if (!proposal.safe) {
            for (auto* item : {file, category, destination, status}) item->setForeground(QBrush(QColor(85, 85, 85)));
        }
        preview_model_->appendRow({check, file, category, destination, status});
    }
}

void MainWindow::refresh_stats() {
    if (!files_stat_) return;
    const auto total = proposals_.size();
    std::size_t ready = 0, unknown = 0, shortcuts = 0;
    for (const auto& proposal : proposals_) {
        if (proposal.safe) ++ready;
        if (proposal.category == Category::Unknown) ++unknown;
        const auto ext = proposal.source.extension().string();
        if (ext == ".lnk" || ext == ".url" || ext == ".LNK" || ext == ".URL") ++shortcuts;
    }
    files_stat_->setText(QString::number(total));
    organized_stat_->setText(QString::number(ready));
    unknown_stat_->setText(QString::number(unknown));
    shortcuts_stat_->setText(QString::number(shortcuts));
}

void MainWindow::refresh_history() {
    if (!history_page_) return;
    auto* table = history_page_->findChild<QTableView*>();
    if (!table) return;
    auto* model = qobject_cast<QStandardItemModel*>(table->model());
    if (!model) return;
    model->removeRows(0, model->rowCount());
    for (const auto& record : history_.recent_operations(150)) {
        const QList<QStandardItem*> row = {
            new QStandardItem(QString::number(record.id)),
            new QStandardItem(QString::fromStdString(record.operation)),
            new QStandardItem(qpath(record.source)),
            new QStandardItem(qpath(record.destination)),
            new QStandardItem(QString::fromStdString(record.status))
        };
        for (auto* item : row) item->setEditable(false);
        model->appendRow(row);
    }
}

void MainWindow::persist_icon_assignment() {
    if (!icon_category_combo_ || !icon_name_combo_) return;
    const auto category = icon_category_combo_->currentText();
    const auto icon = icon_name_combo_->currentText();
    QSettings settings;
    settings.setValue("icons/" + category, icon);
    if (icon_preview_label_) icon_preview_label_->setText(icon);
    set_status(QString("ICON SAVED  /  %1 → %2").arg(category, icon));
}

void MainWindow::apply_native_window_effects() {
#ifdef _WIN32
    const HWND hwnd = reinterpret_cast<HWND>(winId());
    const BOOL dark_mode = TRUE;
    (void)DwmSetWindowAttribute(hwnd, 20, &dark_mode, sizeof(dark_mode)); // DWMWA_USE_IMMERSIVE_DARK_MODE
    const int corner_preference = 2; // DWMWCP_ROUND
    (void)DwmSetWindowAttribute(hwnd, 33, &corner_preference, sizeof(corner_preference));
    const int backdrop = 3; // DWMSBT_TRANSIENTWINDOW; ignored by older Windows builds.
    (void)DwmSetWindowAttribute(hwnd, 38, &backdrop, sizeof(backdrop));
    const MARGINS margins{-1, -1, -1, -1};
    (void)DwmExtendFrameIntoClientArea(hwnd, &margins);
#endif
}

void MainWindow::animate_page_change() { navigate(Page::Dashboard); }
void MainWindow::set_status(const QString& text) { if (status_label_) status_label_->setText(text); }

void MainWindow::paintEvent(QPaintEvent* event) { QMainWindow::paintEvent(event); }
void MainWindow::mousePressEvent(QMouseEvent* event) { QMainWindow::mousePressEvent(event); }
void MainWindow::mouseMoveEvent(QMouseEvent* event) { QMainWindow::mouseMoveEvent(event); }
void MainWindow::mouseReleaseEvent(QMouseEvent* event) { QMainWindow::mouseReleaseEvent(event); }

void MainWindow::showEvent(QShowEvent* event) {
    QMainWindow::showEvent(event);
    if (!shown_once_) {
        shown_once_ = true;
        if (animations_enabled_) {
            setWindowOpacity(0.0);
            open_animation_ = new QPropertyAnimation(this, "windowOpacity", this);
            open_animation_->setDuration(210);
            open_animation_->setStartValue(0.0);
            open_animation_->setEndValue(1.0);
            open_animation_->setEasingCurve(QEasingCurve::OutCubic);
            open_animation_->start();
        }
    }
}

void MainWindow::closeEvent(QCloseEvent* event) {
    if (closing_ || !animations_enabled_) { event->accept(); return; }
    event->ignore();
    if (close_animation_ && close_animation_->state() == QAbstractAnimation::Running) return;
    close_animation_ = new QPropertyAnimation(this, "windowOpacity", this);
    close_animation_->setDuration(145);
    close_animation_->setStartValue(windowOpacity());
    close_animation_->setEndValue(0.0);
    close_animation_->setEasingCurve(QEasingCurve::InCubic);
    connect(close_animation_, &QPropertyAnimation::finished, this, [this] { closing_ = true; close(); });
    close_animation_->start();
}
