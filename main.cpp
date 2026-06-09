#include "WebScrapeGUI.h"
#include <QtWidgets/QApplication>

int main(int argc, char *argv[])
{
    QApplication jinApp(argc, argv);
    WebScrapeGUI mainWindow;
    mainWindow.show();
    return jinApp.exec();
}
