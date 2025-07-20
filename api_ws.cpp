#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QDebug>


#include "defines.h"
#include "api_ws.h"
#include "mainwindow.h"

#define PING_TIMEOUT 25000
#define ORDERBOOK_TIMEOUT_MIN 200
#define ORDERBOOK_TIMEOUT_MAX 4000
#define MAX_ORDERBOOK_LEVELS 50

ApiWS::ApiWS(MainWindow *mainWindow) :
    mMainWindow(mainWindow),
    mOrderbookTimeout(2000)
{
    // Connect websockets events connected and disconnected
    connect( this, &QWebSocket::connected, this, &ApiWS::socketConnected );
    connect( this, &QWebSocket::disconnected, this, &ApiWS::socketDisconnected );

    // Create ping timer to keep connection alive in timeout < 30 seconds
    // if the response is not comming after this timeout - close the connection
    connect( &mPingTimer, &QTimer::timeout, this, &ApiWS::onPing );
    mPingTimer.start(PING_TIMEOUT);
}

///
/// \brief ApiWS::subscribeToChannel
/// \param channel - Channel name
/// \param instrument - Instrument ID (InstID)
/// \param subscribe - Boolean, false to stop sending info for this instrument
///
void ApiWS::subscribeToChannel(const QString &channel, const QString &instrument, bool subscribe)
{
    QJsonObject json;
    json["op"] = subscribe ? "subscribe" : "unsubscribe";
    QJsonArray args;

    /// TODO: Check if it is possible to subscribe multiple instruments
    // foreach( QString instId, instruments)
    {
        QJsonObject arg;
        arg["channel"] = channel;
        arg["instId"] = instrument;// instId;
        args.append(arg);
    }

    json["args"] = args;

    QString msg = QJsonDocument(json).toJson(QJsonDocument::Compact);
    sendTextMessage( msg );
}

void ApiWS::run()
{
    // Open Websocket connection
    open( QString(WEBSOCKET_URL) );
}

void ApiWS::setOrderbookSpeed(int percent)
{
    mOrderbookTimeout = ORDERBOOK_TIMEOUT_MAX - percent*(ORDERBOOK_TIMEOUT_MAX - ORDERBOOK_TIMEOUT_MIN) / 100;
}


//////////////////////////////////////////////////////////////////////////////////////////////////
/// Slots
//////////////////////////////////////////////////////////////////////////////////////////////////

void ApiWS::socketConnected()
{
    mMainWindow->onConnectedWS();
    connect(this, &QWebSocket::textMessageReceived, this, &ApiWS::onMessage );
}

void ApiWS::socketDisconnected()
{
    mMainWindow->onDisconnectedWS();
}

void ApiWS::onMessage(const QString msg)
{
    // store time of response
    mLastPong = QDateTime::currentDateTime();

    // ignore pong message
    if( msg == "pong" ) {
        // Great! We are still connected..
        qDebug() << "* pOng!";
        return;
    }

    // Parse Json
    QJsonParseError parseError;
    QJsonDocument jsonDoc = QJsonDocument::fromJson(msg.toUtf8(), &parseError);

    if (parseError.error != QJsonParseError::NoError && jsonDoc.isObject()) {
        qDebug() << "WS:Failed to parse JSON:" << parseError.errorString();
        // mMainWindow->setStatus( "WS:JSon parse failed!" );
        return;
    }

    auto json = jsonDoc.object();

    // Handle response
    if( json.contains("event") ) {

        QString event = json["event"].toString();
        QJsonObject arg = json["arg"].toObject();

        // Test for error
        if( event == "error") {
            qDebug() << "WS:Event error:" << json;
            // mMainWindow->setStatus( "WS:JSon parse failed!" );
            return;
        }

        // Output event
        qDebug() << QString( "WS:Event %1 %2 %3" )
                .arg(event)
                .arg(arg["channel"].toString())
                .arg(arg["instId"].toString());
        return;
    }

    // Get two main fields from json
    QJsonObject arg = json["arg"].toObject();
    QJsonArray data = json["data"].toArray();

    const QString channel = arg["channel"].toString();

    // qDebug() << "WS: Data from " << channel;

    // Figure out the source
    if( channel == "tickers") {

        // Fill upper table (ui->table1)
            foreach(QJsonValue val, data) {
            QJsonObject item = val.toObject();

            // Filter FUTURE records
            if( item["instType"].toString() != "FUTURES"){
                continue;
            }

            // Fill table1 row
            mMainWindow->onTable1( item["instId"].toString(),
                                item["bidSz"].toString(),
                                item["bidPx"].toString(),
                                item["last"].toString(),
                                item["askPx"].toString(),
                                item["askSz"].toString() );

        }
    }else
    if( channel == "books" ) {

        // skip update if orderbook data is paused
        if( mIsOrderbookPaused ) {
            return;
        }

        // Limit refresh of the orderbook
        QDateTime now = QDateTime::currentDateTime();
        QDateTime expired = mOrderbookLast.addMSecs(mOrderbookTimeout);
        if( mOrderbookLast.isValid() && expired > now ) {
            return;
        }
        mOrderbookLast = now;

        // Fill lower table (ui->table2)
        QJsonObject obj = data[0].toObject();
        QJsonArray asks = obj["asks"].toArray();
        QJsonArray bids = obj["bids"].toArray();

        QList<QStringList> orderbook;

        // Cut both arrays to specified
        auto cutJsonArray = [](QJsonArray& a, int count) {
            if( a.count() < count ) {
                return;
            }

            QJsonArray newArray;
            for( int i = 0; i <= count; i++) {
                newArray.append( a[i] );
            }

            a = newArray;
        };

        cutJsonArray(asks, MAX_ORDERBOOK_LEVELS);
        cutJsonArray(bids, MAX_ORDERBOOK_LEVELS);


        const int rows = asks.count() > bids.count() ? asks.count() : bids.count();

        // create an array with empty strings
        QJsonArray empty;
        for( int i = 0; i < rows; i ++) {
            empty.append(QJsonValue(""));
        }

        /* Data in asks and bids arrays:
         ["411.8", "10", "0", "4"]
            "411.8" is the depth price
            "10" is the quantity at the price (number of contracts for derivatives, quantity in base currency for Spot and Spot Margin)
            "0" is part of a deprecated feature and it is always "0"
            "4" is the number of orders at the price.
         */

        // Pack order book data
        for( int row = 0; row < rows; row ++ ) {
            QStringList ls;
            // To make consistable data if array is not long enought, use an emty strings array
            QJsonArray asksRow = row < asks.count()? asks[row].toArray() : empty;
            QJsonArray bidsRow = row < bids.count() ? bids[row].toArray() : empty;

            ls.append(bidsRow[1].toString()); // Bid qty
            ls.append(bidsRow[0].toString()); // Bid price
            ls.append(asksRow[0].toString()); // Asks price
            ls.append(asksRow[1].toString()); // Ask qty
            orderbook.append(ls);
        }

        // Send the order book to fill table 2
        mMainWindow->onTable2(orderbook);
    }
}

// Keep connection alive
void ApiWS::onPing()
{
    if( !isValid() ) {
        return;
    }

    // If ping is sent and there is not pong available or pong is delayed for more then
    // specified interval - close the connection
    if( mLastPing.isValid() ) {
        if( !mLastPong.isValid() || mLastPing.addSecs(PING_TIMEOUT) < mLastPong ) {
            qDebug() << "WS:Pong delayet! Disconnecting...";
            mMainWindow->setStatus("No response from the server! Closing connection...");
            close();
            return;
        }
    }

    sendTextMessage("ping");
    qDebug() << "* pIng!";
    mLastPing = QDateTime::currentDateTime();
}
