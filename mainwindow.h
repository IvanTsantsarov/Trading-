#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE


class QTableWidget;
class ApiWS;
class ApiRest;

class MainWindow : public QMainWindow
{
    Q_OBJECT

    friend class ApiRest;
    friend class ApiWS;

    ApiRest* mApiRest = NULL;
    ApiWS* mApiWS = NULL;


    int mTable1Columns, mTable2Columns;

    int initTable(QTableWidget* table, const QString& header);
    void setStatus(const QString& txt);

protected:
    void onConnectedWS();
    void onDisconnectedWS();
    void onError(const QString& err);
    void onPairs(const QStringList& ls);
    void onTable1(const QStringList& ls);
    void onTable2(const QStringList& ls);

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_btnConnect_toggled(bool checked);

private:
    Ui::MainWindow *ui;
};
#endif // MAINWINDOW_H
