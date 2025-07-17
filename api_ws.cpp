#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QDebug>

#include "defines.h"
#include "api_ws.h"
#include "mainwindow.h"



// https://www.okx.com/docs-v5/en/?shell#overview-websocket-login
// Public channels available
// tickers channel -
// K-Line channel -
// Limit price channel -
// Order book channel -
// Mark price channel -

// STEP 1:
// REST obtain instruments - they are not dynamic and are only for the dropbox:
// https://www.okx.com/docs-v5/en/#public-data-rest-api-get-instruments
// https://www.okx.com/docs-v5/trick_en/#instrument-configuration

// Obtain instruments
// https://www.okx.com/docs-v5/en/#public-data-websocket-instruments-channel


// Step 2
/*
{
    "id": "1512", - provided by me and returned in responce (eg RequestType)
    "op": "subscribe",
    "args": [
        {
            "channel": "instruments",
            "instType": "FUTURES"
        }
]
}

// Step 3
// Prices:
// https://www.okx.com/docs-v5/en/#order-book-trading-market-data-ws-tickers-channel

{
  "id": "1512", --> My ID of the request
  "op": "subscribe",
  "args": [
    {
      "channel": "tickers",
      "instId": "BTC-USDT" --> selected pair
    }
  ]
}

*/


ApiWS::ApiWS(MainWindow *mainWindow) :
    mMainWindow(mainWindow)
{
    // Connect websockets events connected and disconnected
    connect( this, &QWebSocket::connected, this, &ApiWS::socketConnected );
    connect( this, &QWebSocket::disconnected, this, &ApiWS::socketDisconnected );
}

///
/// \brief ApiWS::subscribeToInstrument
/// \param instrument - Instrument ID (InstID)
/// \param subscribe - boolean, false to stop sending info for this instrument
/// \return
///
/// https://www.okx.com/docs-v5/en/#order-book-trading-market-data-ws-tickers-channel
void ApiWS::subscribeToInstrument(const QString& instrument, bool subscribe)
{
    QString channel = "tickers";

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

void ApiWS::onMessage(QString msg)
{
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
        // Test for error
        QString event = json["event"].toString();

        if( event == "error") {
            qDebug() << "WS:Event error:" << json;
            // mMainWindow->setStatus( "WS:JSon parse failed!" );
            return;
        }

        // Otherwise it is succesful subscriptions and doesnt contain valuable info
        // so put it in debug output and fly away
        qDebug() << "WS:"
                 << (event == "subscribe" ? "Subscribed to" : "Unsubscribed from")
                 << json["arg"].toObject()["instId"].toString();
        return;
    }

    // Get two main fields from json
    QJsonObject arg = json["arg"].toObject();
    QJsonArray data = json["data"].toArray();

    // Figure out the source
    if( arg["channel"].toString() == "tickers") {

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
    }
}
