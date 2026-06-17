#include <QApplication>

#include "services/device_service.h"
#include "ui/app_theme.h"
#include "ui/main_window.h"

int main(int argc, char *argv[])
{
    // 程序入口：初始化 Qt 应用、统一主题、创建设备服务并把它注入主窗口。
    QApplication app(argc, argv);
    QApplication::setApplicationName("PcTeachToolQt");
    QApplication::setOrganizationName("TeachMachine");
    AppTheme::apply(app);

    DeviceService deviceService;
    MainWindow window(&deviceService);
    window.show();

    return app.exec();
}
