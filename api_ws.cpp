#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QDebug>


#include "defines.h"
#include "api_ws.h"
#include "mainwindow.h"

#define PING_TIMEOUT 25000

ApiWS::ApiWS(MainWindow *mainWindow) :
    mMainWindow(mainWindow)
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

    qDebug() << "WS: Data from " << channel;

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
        // Fill lower table (ui->table2)
        QJsonObject obj = data[0].toObject();
        QJsonArray asks = obj["asks"].toArray();
        QJsonArray bids = obj["bids"].toArray();

        QList<QStringList> orderbook;

        const int rows = asks.count();

        if( rows != bids.count() ) {
            qDebug() << "WS: Asks count differs from Bids count!" << asks.count() << "≠" << bids.count();
            return;
        }

        // Pack order book data
        for( int row = 0; row < rows; row ++ ) {
            QStringList ls;
            QJsonArray asksRow = asks[row].toArray();
            QJsonArray bidsRow = bids[row].toArray();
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
