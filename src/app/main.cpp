#include "storage/JsonPlannerRepository.hpp"
#include "ui/MainWindow.hpp"

#include <QApplication>
#include <QCommandLineParser>
#include <QMessageBox>

#include <exception>
#include <filesystem>

int main(int argc, char* argv[]) {
    QApplication application(argc, argv);
    application.setApplicationName(QStringLiteral("szhigay-kalorii"));
    application.setApplicationDisplayName(QStringLiteral("Планировщик питания"));

    QCommandLineParser arguments;
    arguments.addHelpOption();
    const QCommandLineOption dataDirectory(QStringLiteral("data-dir"),
        QStringLiteral("Папка с рецептами и планами."), QStringLiteral("path"),
        QString::fromUtf8(PLANNER_DATA_DIRECTORY));
    arguments.addOption(dataDirectory);
    arguments.process(application);

    try {
        const auto path = std::filesystem::u8path(arguments.value(dataDirectory).toStdString());
        const planner::storage::JsonPlannerRepository repository(path);
        planner::ui::MainWindow window(repository);
        window.show();
        return application.exec();
    } catch (const std::exception& error) {
        QMessageBox::critical(nullptr, QStringLiteral("Не удалось открыть хранилище"),
                              QString::fromUtf8(error.what()));
        return 1;
    }
}
