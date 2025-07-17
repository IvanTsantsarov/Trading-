#include <QTableWidget>
#include <QTextEdit>

#include "defines.h"

#include "api_rest.h"
#include "api_ws.h"

#include "mainwindow.h"
#include "ui_mainwindow.h"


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
    setStatus("Press Connect button...");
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

void MainWindow::setTableItem(QTableWidget *table, int row, int col, const QString &txt, bool isMultiline)
{
    table->setItem(row, col, new QTableWidgetItem(txt) );
/*
    if( isMultiline ) {
        QLabel *edit = new QLabel();
        edit->setText(table->item(row, col)->text());
        table->setCellWidget(row, col, edit);
        // edit->setReadOnly(true);
        ui->table1->resizeRowToContents(row);
    }
*/
}

///
/// \brief MainWindow::setTableItem1 - set item text for ui->table1
/// \param row - row of the item
/// \param col - column of the item
/// \param txt - item text content
///
void MainWindow::setTableItem1(int row, int col, const QString &txt, bool isMultiline)
{
    setTableItem(ui->table1, row, col, txt, isMultiline);
}

///
/// \brief MainWindow::setTableItem1 - set item text for ui->table2
/// \param row - row of the item
/// \param col - column of the item
/// \param txt - item text content
///
void MainWindow::setTableItem2(int row, int col, const QString &txt, bool isMultiline)
{
    setTableItem(ui->table2, row, col, txt, isMultiline);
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
void MainWindow::onPairs(Pairs pairs)
{
    mPairs = pairs;
    setStatus("Crypto pairs updated!");
    ui->btnConnect->setText("Connected");
    QStringList keys = pairs.keys();
    foreach( QString str, keys) {
        ui->comboPairs->addItem(str);
    }

    ui->comboPairs->setPlaceholderText("Click here to choose a pair");

    // Start Winsockets API for dynamical data
    mApiWS->run();
}

///
/// \brief MainWindow::onTable1
/// \param ls - received from ApiWS table 1 data
///
void MainWindow::onTable1(const QString& instrument,
                          const QString& bestBidQty,
                          const QString& bestBid,
                          const QString& price,
                          const QString& bestAsk,
                          const QString& bestAskQty)
{

    for( int row = 0; row < ui->table1->rowCount(); row ++) {
        QString inst = ui->table1->item(row, 0)->text();
        if( inst == instrument ) {
            setTableItem1(row, 1, bestBidQty );
            setTableItem1(row, 2, bestBid );
            setTableItem1(row, 3, price );
            setTableItem1(row, 4, bestAsk );
            setTableItem1(row, 5, bestAskQty );
            return;
        }
    }
}

///
/// \brief MainWindow::onTable2
/// \param ls - received from ApiWS table 2 data
///
void MainWindow::onTable2(const QString& bidQty,
                          const QString& bidPrice,
                          const QString& askPrice,
                          const QString& askQty )
{
}


MainWindow::~MainWindow()
{
    delete ui;
}

///
/// \brief MainWindow::on_btnConnect_toggled - When user press button Connect and toggle it
/// \param checked
///
void MainWindow::on_btnConnect_toggled(bool checked)
{
    if( checked ) {
        ui->btnConnect->setText("Connecting...");
        mApiRest->getPairs();
        ui->comboPairs->clear();
    }
}

///
/// \brief MainWindow::on_comboPairs_currentTextChanged - when user selects new pair from the dropbox
/// \param pairName - selected pair name
///
void MainWindow::on_comboPairs_currentTextChanged(const QString &pairName)
{
    if( !mPairs.contains(pairName) ) {
        setStatus(QString("Selected pair '%1' doesn't exist!").arg(pairName));
        return;
    }

    QStringList& instruments = mPairs[pairName];

    ui->table1->clearContents();
    ui->table1->setRowCount(instruments.count());

    for(int row = 0; row < instruments.count(); row ++ ) {
        setTableItem1(row, 0, instruments[row], true); // And yes, I know that QVector will be better choice
        ui->table1->resizeRowToContents(row);
    }
}


