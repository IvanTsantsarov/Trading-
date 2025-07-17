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
    connect( this, &QWebSocket::connected, this, &ApiWS::socketConnected );
    connect( this, &QWebSocket::disconnected, this, &ApiWS::socketDisconnected );
}

void ApiWS::run()
{
    open( QString(WEBSOCKET_URL) );
}


// https://www.okx.com/docs-v5/en/#order-book-trading-market-data-ws-tickers-channel
bool ApiWS::requestInstrument(const QString& instrument, bool subscribe)
{
    QString channel = "tickers";
    RequestType type = Instrument;

    QString jsonRequest = QString(
    " \"{ "
        "id\": \"%1\","
        "\"op\": \"%2\","
        "\"args\": ["
        "{"
            "\"channel\": \"%3\","
            "\"instId\": \"%4\""
    "}]}")
    .arg(type)
    .arg(subscribe ? "subscribee" : "unsubscribe")
    .arg(channel).arg(instrument);

    sendTextMessage(jsonRequest);
    return true;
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
    QJsonParseError parseError;
    QJsonDocument jsonDoc = QJsonDocument::fromJson(msg.toUtf8(), &parseError);

    if (parseError.error != QJsonParseError::NoError && jsonDoc.isObject()) {
        qDebug() << "WS:Failed to parse JSON:" << parseError.errorString();
        mMainWindow->setStatus( "WS:JSon parse failed!" );
        return;
    }

    auto json = jsonDoc.object();



}
