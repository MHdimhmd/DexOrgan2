#include "main_window.hpp"
#include <QApplication>
#include <QFont>
#include <QIcon>
#include <QCoreApplication>
#include <QDir>
#include <QStyleFactory>
#include <QIcon>
#include <QCoreApplication>
#include <QDir>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("DexOrgan");
    QApplication::setOrganizationName("DexOrgan");
    QApplication::setApplicationVersion(DEXORGAN_VERSION);
    app.setStyle(QStyleFactory::create("Fusion"));
    app.setFont(QFont("Segoe UI", 10));
    app.setWindowIcon(QIcon(QDir(QCoreApplication::applicationDirPath()).filePath("assets/logo/dexorgan.ico")));
    MainWindow window;
    window.show();
    return app.exec();
}
