#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE


class QTableWidget;
class QTableWidgetItem;
class ApiWS;
class ApiRest;
class FocusAnim;

typedef QMap<QString, QStringList> Pairs;

class MainWindow : public QMainWindow
{
    Q_OBJECT

    friend class ApiRest;
    friend class ApiWS;

    ApiRest* mApiRest = NULL;
    ApiWS* mApiWS = NULL;

    Pairs mPairs;

    int mTable1Columns, mTable2Columns;

    int initTable(QTableWidget* table, const QString& header);
    void setStatus(const QString& txt);

    void setTableItem(QTableWidget* table, int row, int col, const QString& txt);
    void setTableItem1(int row, int col, const QString& txt);
    void setTableItem2(int row, int col, const QString& txt);

    FocusAnim* mFocusAnim;

    QTimer* mReminder;

protected:
    void onConnectedWS();
    void onDisconnectedWS();
    void onError(const QString& err);
    void onPairs(Pairs pairs);

    void onTable1(const QString &instrument,
                  const QString &bestBidQty,
                  const QString &bestBid,
                  const QString &price,
                  const QString &bestAsk,
                  const QString &bestAskQty);

    void onTable2(const QString& bidQty,
                  const QString& bidPrice,
                  const QString& askPrice,
                  const QString& askQty
                  );

    void showEvent(QShowEvent *event) override;


public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_btnConnect_toggled(bool checked);
    void on_comboPairs_textActivated(const QString &pairName);

    void on_table1_currentItemChanged(QTableWidgetItem *current, QTableWidgetItem *previous);

    void onConnectReminger();

private:
    Ui::MainWindow *ui;
};
#endif // MAINWINDOW_H
