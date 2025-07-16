#ifndef API_WS_H
#define API_WS_H

#include <QWebSocket>

class MainWindow;

class ApiWS : public QWebSocket
{
    Q_OBJECT

    MainWindow* mMainWindow = NULL;

    void request(const QString& jsonRequest);

    typedef enum{
        Invalid,
        Pairs,
        Table1,
        Table2
    }RequestType;

    RequestType mRequestType = Invalid;

public:

    ApiWS(MainWindow* mainWindow);
    void run();

private slots:
    void socketConnected();
    void socketDisconnected();
    void onMessage(QString message);
};

#endif // API_WS_H
