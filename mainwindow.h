#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE


class QTableWidget;
class MainWindow : public QMainWindow
{
    Q_OBJECT

    int mTable1Columns, mTable2Columns;

    int initTable(QTableWidget* table, const QString& header);
    void setStatus(const QString& txt);


public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    Ui::MainWindow *ui;
};
#endif // MAINWINDOW_H
