#include "dialogabout.h"
#include "ui_dialogabout.h"
#include <QDesktopServices>

DialogAbout::DialogAbout(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::DialogAbout)
{
    ui->setupUi(this);
}

DialogAbout::~DialogAbout()
{
    delete ui;
}

void DialogAbout::on_pushButton_clicked()
{
    QDesktopServices::openUrl(QUrl("mailto:tsantsarov.ivan@gmail.com") );
}

