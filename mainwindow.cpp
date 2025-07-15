#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QTableWidget>

// Give headers separated by comma
int MainWindow::initTable(QTableWidget *table, const QString &header)
{
    QStringList ls = header.split(',');
    auto colsCount = ls.size();
    table->setColumnCount(colsCount);
    table->setHorizontalHeaderLabels(ls);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    return colsCount;
}

void MainWindow::setStatus(const QString &txt)
{
    statusBar()->showMessage(txt);
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    mTable1Columns = initTable( ui->table1, "Instrument,Best,BID Qty,Best BID,Market price,Best ASK,Best ASK Qty" );
    mTable2Columns = initTable( ui->table2, "BID Quantity, BID Price, ASK Price, ASK Quantity" );

    setStatus("Initialized! Please select PAIR from upper left drop box...");
}

MainWindow::~MainWindow()
{
    delete ui;
}
