#include "defines.h"

#include "api_rest.h"
#include "api_ws.h"

#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QTableWidget>


MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    // init UI
    ui->setupUi(this);
    mTable1Columns = initTable( ui->table1, "Instrument,Best,BID Qty,Best BID,Market price,Best ASK,Best ASK Qty" );
    mTable2Columns = initTable( ui->table2, "BID Quantity, BID Price, ASK Price, ASK Quantity" );

    // init REST API
    mApiRest = new ApiRest(this);

    // init WebSocket API
    mApiWS = new ApiWS(this);

    // this status message will be overwrited by onConnected when WebSocket is initilized
    setStatus("Initialized! Please select PAIR from upper left drop box...");
}

// Give headers separated by comma
///
/// \brief MainWindow::initTable
/// \param table - pointer to UI table widget
/// \param header - QStrings of all headers, separated by comma
/// \return count of created colums
///
int MainWindow::initTable(QTableWidget *table, const QString &header)
{
    // init UI
    QStringList ls = header.split(',');
    auto colsCount = ls.size();
    table->setColumnCount(colsCount);
    table->setHorizontalHeaderLabels(ls);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    return colsCount;
}

///
/// \brief Changing staus bar message
/// \param message
///
void MainWindow::setStatus(const QString &txt)
{
    statusBar()->showMessage(txt);
}

///
/// \brief MainWindow::onConnected will be called from ApiWS class when websocket is connected
///
void MainWindow::onConnectedWS()
{
    setStatus( QString("Websocket connected to %1").arg(WEBSOCKET_URL) );
}

///
/// \brief MainWindow::onDissconnected will be called from ApiWS class when websocket is dissconnected
///
void MainWindow::onDisconnectedWS()
{
    setStatus( QString("Websocket disconnected!") );
}

void MainWindow::onError(const QString &err)
{
    setStatus(err);
}

///
/// \brief MainWindow::onPairs
/// \param ls - received from ApiRest pairs info
///
void MainWindow::onPairs(const QStringList &ls)
{
    setStatus("Crypto pairs updated!");
    ui->btnConnect->setText("Connected");
    foreach( QString str, ls) {
        ui->comboPairs->addItem(str);
    }
}

///
/// \brief MainWindow::onTable1
/// \param ls - received from ApiWS table 1 data
///
void MainWindow::onTable1(const QStringList &ls)
{

}

///
/// \brief MainWindow::onTable2
/// \param ls - received from ApiWS table 2 data
///
void MainWindow::onTable2(const QStringList &ls)
{
}


MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_btnConnect_toggled(bool checked)
{
    if( checked ) {
        ui->btnConnect->setText("Connecting...");
        mApiRest->getPairs();
        ui->comboPairs->clear();
    }
}

