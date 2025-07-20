#include <QTableWidget>
#include <QTextEdit>
#include <QTimer>
#include <QDesktopServices>
#include <QTemporaryFile>
#include <QDir>

#include "focusanim.h"

#include "defines.h"

#include "api_rest.h"
#include "api_ws.h"
#include "dialogabout.h"

#include "mainwindow.h"
#include "ui_mainwindow.h"



#define FOCUS_ANIM_DELAY 4000

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    // init UI
    ui->setupUi(this);

    setWindowIcon( QIcon(":/res/icon.svg") );

    mTable1Columns = initTable( ui->table1, "Instrument,Best BID Qty,Best BID,Market price,Best ASK,Best ASK Qty" );
    mTable2Columns = initTable( ui->table2, "BID Quantity, BID Price, ASK Price, ASK Quantity" );

    // init REST API
    mApiRest = new ApiRest(this);

    // init WebSocket API
    mApiWS = new ApiWS(this);

    // this status message will be overwrited by onConnected when WebSocket is initilized
    setStatus("Press Connect button...");

    // Create focus animation
    mFocusAnim = new FocusAnim(this);

    // Setup click reminder timer to show focus animation when needed
    mReminder = new QTimer(this);
    connect(mReminder, &QTimer::timeout, this, &MainWindow::onConnectReminger );
    mReminder->start( FOCUS_ANIM_DELAY );

    // Make connect button green while connected to the server
    ui->btnConnect->setStyleSheet(
        "QPushButton:checked { background-color: green; }"
        "QPushButton:checked:hover { background-color: lime; }"
    );

    ui->sliderSpeed->setValue(30);
}


MainWindow::~MainWindow()
{
    delete ui;
    delete mFocusAnim;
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

void MainWindow::setTableItem(QTableWidget *table, int row, int col, const QString &txt)
{
    table->setItem(row, col, new QTableWidgetItem(txt) );
}

///
/// \brief MainWindow::setTableItem1 - set item text for ui->table1
/// \param row - row of the item
/// \param col - column of the item
/// \param txt - item text content
///
void MainWindow::setTableItem1(int row, int col, const QString &txt)
{
    setTableItem(ui->table1, row, col, txt);
}

///
/// \brief MainWindow::setTableItem1 - set item text for ui->table2
/// \param row - row of the item
/// \param col - column of the item
/// \param txt - item text content
///
void MainWindow::setTableItem2(int row, int col, const QString &txt)
{
    setTableItem(ui->table2, row, col, txt);
}

void MainWindow::restartReminder()
{
    mFocusAnim->stop();
    mReminder->start();
}

///
/// \brief MainWindow::onConnected will be called from ApiWS class when websocket is connected
///
void MainWindow::onConnectedWS()
{
    qDebug() << "Websocket connected to " << WEBSOCKET_URL;
    // setStatus( QString("Websocket connected to %1").arg(WEBSOCKET_URL) );
}

///
/// \brief MainWindow::onDissconnected will be called from ApiWS class when websocket is dissconnected
///
void MainWindow::onDisconnectedWS()
{
    ui->btnConnect->setChecked(false);
    // setStatus( QString("Websocket disconnected!") );
    qDebug() << "Websocket disconnected!";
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
    setStatus("Crypto pairs updated! Choose a pair from dropdown menu in the upper-left corner..");
    ui->btnConnect->setText("Connected");
    QStringList keys = pairs.keys();
    foreach( QString str, keys) {
        ui->comboPairs->addItem(str);
    }

    ui->comboPairs->setPlaceholderText("Click here to choose a pair");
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
/// \brief MainWindow::onTable2 - Fill table 2
/// \param data - received from ApiWS table 2 data
///
void MainWindow::onTable2( const QList<QStringList>& data )
{
    ui->table2->clearContents();
    ui->table2->setRowCount(data.count());

    int currentRow = 0;
    foreach(QStringList row, data) {
        int currentCol = 0;
        foreach(QString str, row) {
            setTableItem2(currentRow, currentCol, str);
            currentCol ++;
        }
        currentRow ++;
    }
}


///
/// \brief MainWindow::on_btnConnect_toggled - When user press button Connect and toggle it
/// \param checked
///
void MainWindow::on_btnConnect_toggled(bool checked)
{
    if( checked ) {
        // User presses toggles button Connect on
        ui->btnConnect->setText("Connecting...");
        ui->comboPairs->setPlaceholderText("Connecting...");
        setStatus("Connecting...");

        // Connect Websockets
        mApiWS->run();

        // Make REST request to update pairs
        mApiRest->getPairs();
    }else {
        // Disconnected from Websockets error event or other
        ui->comboPairs->clear();
        ui->table1->clearContents();
        ui->table1->setRowCount(0);
        ui->table2->clearContents();
        ui->table2->setRowCount(0);
        ui->btnConnect->setText("Connect!");
        ui->comboPairs->setPlaceholderText( "Press Connect button --->" );

        if( mApiWS->isValid() ) {
            mApiWS->close();
        }
    }

    restartReminder();
}

///
/// \brief MainWindow::on_comboPairs_textActivated - When user selects new pair from the dropbox
/// \param pairName - Selected pair name
///
void MainWindow::on_comboPairs_textActivated(const QString &pairName)
{
    // Check if pair exists in the map
    if( !mPairs.contains(pairName) ) {
        setStatus(QString("Selected pair '%1' doesn't exist!").arg(pairName));
        return;
    }

    // Unsubscribe from previously selected pair instruments
    for(int row = 0; row < ui->table1->rowCount(); row ++ ) {
        mApiWS->subscribeToInstrument( ui->table1->item(row, 0)->text(), false );
    }

    QStringList& instruments = mPairs[pairName];

    // Initialize table1
    ui->table1->clearContents();
    ui->table1->setRowCount(instruments.count());

    // Fill table1 instruments column (0)
    for(int row = 0; row < instruments.count(); row ++ ) {
        QString instrumentName = instruments[row];
        setTableItem1(row, 0, instrumentName); // And yes, I know that QVector will be a better choice
        ui->table1->resizeRowToContents(row); // Make it multiline if necessary
        mApiWS->subscribeToInstrument( ui->table1->item(row, 0)->text() ); // subscribe to the instrument
    }


    // Remove subscription to previous order book
    if( !mLastSelectedPair.isEmpty() ) {
        mApiWS->subscribeToOrderbook(mLastSelectedPair, false);
    }

    // Subscribe for order book of the selected instrument
    mApiWS->subscribeToOrderbook(pairName);

    setStatus( QString("Selected pair: %1").arg(pairName) );
}

///
/// \brief MainWindow::on_table1_currentItemChanged - Called when user selects an item from table 1
/// \param current
/// \param previous
///
void MainWindow::on_table1_currentItemChanged(QTableWidgetItem *current, QTableWidgetItem *previous)
{
    Q_UNUSED(current);
    Q_UNUSED(previous);
    if( !current) {
        return;
    }
}

///
/// \brief MainWindow::on_table2_currentItemChanged - Called when user selects an item from table 1
/// \param current
/// \param previous
/// It shows spread between ask and bid of the selected line
void MainWindow::on_table2_currentItemChanged(QTableWidgetItem *current, QTableWidgetItem *previous)
{
    Q_UNUSED(current);
    Q_UNUSED(previous);

    int row = ui->table2->currentRow();
    if( row < 0) {
        setStatus( "Orderbook line not selected.");
        return;
    }

    bool isOk = true;

    float bid = ui->table2->item(row, 1)->text().toFloat(&isOk);
    if( !isOk) {
        setStatus("BID missing.");
        return;
    }

    float ask = ui->table2->item(row, 2)->text().toFloat(&isOk);
    if( !isOk) {
        setStatus("ASK missing.");
        return;
    }

    setStatus( QString("Spread:%1").arg(ask - bid) );
}


void MainWindow::showEvent(QShowEvent *event)
{
    QMainWindow::showEvent(event);
}

void MainWindow::moveEvent(QMoveEvent *)
{
    mFocusAnim->stop();
}

void MainWindow::resizeEvent(QResizeEvent *)
{
    mFocusAnim->stop();
}

void MainWindow::onConnectReminger()
{
    if( !ui->btnConnect->isChecked() ) {
        mFocusAnim->start(ui->btnConnect);
    }else
    if( ui->comboPairs->currentIndex() < 0 ) {
        if( !ui->comboPairs->hasFocus() ) {
            mFocusAnim->start(ui->comboPairs);
        }
    }
/*
    else
    if( ui->table1->currentRow() < 0 ) {
        mFocusAnim->start(ui->table1);
    }
*/

}


void MainWindow::on_comboPairs_activated(int )
{
    restartReminder();
}


void MainWindow::on_checkPause_toggled(bool checked)
{
    mApiWS->pauseOrderbook(checked);
}


#include <QFile>
void MainWindow::on_btnTask_clicked()
{
    QFile pdfFile(":/res/task.pdf");
    if (!pdfFile.open(QIODevice::ReadOnly)) {
        qWarning("Failed to open PDF from resource");
        return;
    }

    QTemporaryFile tempPdf;
    tempPdf.setAutoRemove(false);
    tempPdf.setFileTemplate(QDir::tempPath() + "/diadraw_task_XXXXXX.pdf");

    if (tempPdf.open()) {
        tempPdf.write(pdfFile.readAll());
        tempPdf.close();

        QDesktopServices::openUrl(QUrl::fromLocalFile(tempPdf.fileName()));
    } else {
        qWarning("Failed to create temporary PDF file");
    }
}

void MainWindow::on_btnPerson_clicked()
{
    DialogAbout d(this);
    d.exec();
}


void MainWindow::on_sliderSpeed_valueChanged(int value)
{
    mApiWS->setOrderbookSpeed(value);
}

