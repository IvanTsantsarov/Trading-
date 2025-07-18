#include "mainwindow.h"

#include <QApplication>


/*
Public channels available
tickers channel -
K-Line channel -
Limit price channel -
Order book channel -
Mark price channel -
STEP 1:
REST obtain pairs and instruments - they are not dynamic and are only for the dropdown menu:
https://www.okx.com/docs-v5/en/#public-data-rest-api-get-instruments
https://www.okx.com/docs-v5/trick_en/#instrument-configuration
Obtain instruments
https://www.okx.com/docs-v5/en/#public-data-websocket-instruments-channel
Step 2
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

Step 3
Prices:
https://www.okx.com/docs-v5/en/#order-book-trading-market-data-ws-tickers-channel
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

Step 4
Order book:
{
  "id": "1512",
  "op": "subscribe",
  "args": [
    {
      "channel": "books",
      "instId": "BTC-USDT"
    }
  ]
}

https://www.okx.com/docs-v5/en/?shell#spread-trading-websocket-private-channel-trades-channel
https://www.okx.com/docs-v5/en/?shell#order-book-trading-market-data-ws-order-book-channel
*/


int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    MainWindow w;
    w.show();
    return a.exec();
}
