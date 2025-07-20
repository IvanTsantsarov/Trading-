#ifndef API_WS_H
#define API_WS_H

#include <QWebSocket>
#include <QTimer>
#include <QDateTime>

class MainWindow;


class ApiWS : public QWebSocket
{
    Q_OBJECT

    MainWindow* mMainWindow = NULL;

    typedef enum{
        Invalid = 0,
        List,
        Instrument,
        Table2
    }RequestType;

    RequestType mRequestType = Invalid;

    void subscribeToChannel(const QString& channel, const QString& instrument, bool subscribe);

    QTimer mPingTimer;
    QDateTime mLastPing, mLastPong;
    QDateTime mOrderbookLast;
    bool mIsOrderbookPaused = false;
    int mOrderbookTimeout;

public:

    ApiWS(MainWindow* mainWindow);

    // Subscribe for tickers channel to fill table1
    void subscribeToInstrument(const QString&instrument, bool subscribe = true ) {
        subscribeToChannel("tickers", instrument, subscribe);
    }

    // Subscribe for order book channel to fill table2
    void subscribeToOrderbook(const QString& pair, bool subscribe = true ) {
        subscribeToChannel("books", pair, subscribe);
    }

    void run();

    void pauseOrderbook( bool is){ mIsOrderbookPaused = is; }

    void setOrderbookSpeed(int percent);

private slots:
    void socketConnected();
    void socketDisconnected();
    void onMessage(const QString msg);
    void onPing();
};

#endif // API_WS_H
