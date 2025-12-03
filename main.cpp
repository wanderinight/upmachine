#include <QApplication>

#include "Controllers/ApplicationController.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    ApplicationController controller;
    return controller.run(app);
}
