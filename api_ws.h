#ifndef API_WS_H
#define API_WS_H

#include <QWebSocket>

class MainWindow;

class ApiWS : public QWebSocket
{
    Q_OBJECT

    MainWindow* mMainWindow = NULL;

    typedef enum{
        Invalid,
        List,
        Instrument,
        Table2
    }RequestType;

    bool requestInstrument(const QString &instrument, bool subscribe);

    RequestType mRequestType = Invalid;

public:

    ApiWS(MainWindow* mainWindow);
    void run();

private slots:
    void socketConnected();
    void socketDisconnected();
    void onMessage(QString msg);
};

#endif // API_WS_H
