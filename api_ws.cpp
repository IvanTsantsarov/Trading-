
#include "defines.h"
#include "api_ws.h"
#include "mainwindow.h"
#include <QDebug>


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
// Request:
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
*/


ApiWS::ApiWS(MainWindow *mainWindow) :
    mMainWindow(mainWindow)
{
    connect( this, SIGNAL(connected()), this, SLOT(socketConnected()) );
    connect( this, SIGNAL(disconnected()), this, SLOT(socketDisconnected()) );
}

void ApiWS::run()
{
    open( QString(WEBSOCKET_URL) );
}


void ApiWS::request(const QString &jsonRequest)
{
    sendTextMessage(jsonRequest);
}

void ApiWS::socketConnected()
{
    mMainWindow->onConnectedWS();

    connect(this, SIGNAL(textMessageReceived(QString)),
            this, SLOT(onMessage(QString)));
}

void ApiWS::socketDisconnected()
{
    mMainWindow->onDisconnectedWS();
}

void ApiWS::onMessage(QString message)
{

}
