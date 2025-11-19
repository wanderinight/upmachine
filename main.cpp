#include "PharmQCS.h"
#include <QtWidgets/QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    PharmQCS window;
    window.show();
    return app.exec();
}
