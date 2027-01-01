#pragma once

#include <QElapsedTimer>
#include <QJsonObject>
#include <QObject>
#include <QNetworkAccessManager>
#include <QProcess>
#include <QStringList>
#include <QTcpSocket>
#include <QTimer>

struct MiningConfig
{
    QString executable;
    QString poolUrl;
    QString wallet;
    QString worker;
    QString password;
    QString backend = QStringLiteral("auto");
    QString devices;
    bool solo = false;
    QString nodeUrl = QStringLiteral("http://127.0.0.1:8888");
    QString rpcUser = QStringLiteral("miner");
    QString rpcPassword;
    QString rewardAddress;
    QString coinbaseMessage;
};

class MinerController : public QObject
{
    Q_OBJECT

public:
    explicit MinerController(QObject* parent = nullptr);
    ~MinerController() override;

    bool start(const MiningConfig& config);
    bool testNode(const MiningConfig& config);
    void stop();
    bool isRunning() const;
    static QString validate(const MiningConfig& config);
    static QStringList arguments(const MiningConfig& config, quint16 port,
        const QString& apiPassword);

signals:
    void statistics(const QJsonObject& stats);
    void stateChanged(const QString& state);
    void logLine(const QString& line);
    void failure(const QString& message);
    void notice(const QString& message); //!< Something the user should see that is not a failure.
    void finished();
    void nodeChecked(bool ready, const QString& message);

private:
    bool launch(const MiningConfig& config);
    void beginNodeCheck(const MiningConfig& config, bool startWhenReady);
    void requestNode(int stage);
    void finishNodeCheck(const QString& error = {});
    void setState(const QString& state);
    void poll();
    void request(const QString& method, const QJsonObject& params = {});
    void readApi();
    void resetConnection(const QString& reason = {});
    void readLogs(bool flush = false);
    void complete(bool restart = false);
    bool canRestart();
    void requestStop();

    QProcess m_process;
    QNetworkAccessManager m_nodeNetwork;
    QNetworkReply* m_nodeReply = nullptr;
    MiningConfig m_nodeConfig;
    MiningConfig m_config; //!< The launched configuration, kept for automatic restarts.
    QByteArray m_nodeBuffer;
    bool m_startAfterNodeCheck = false;
    QString m_rpcPassword;
    QTcpSocket m_socket;
    QTimer m_pollTimer;
    QTimer m_timeout;
    QTimer m_killTimer;
    QTimer m_monitorTimer;
    QTimer m_restartTimer; //!< Lets the GPU driver settle before an automatic restart.
    QElapsedTimer m_launched;
    QByteArray m_apiBuffer;
    QByteArray m_logBuffer;
    QString m_apiPassword;
    QString m_state = QStringLiteral("Stopped");
    quint16 m_port = 0;
    int m_nextId = 0;
    int m_pendingId = 0;
    bool m_authenticated = false;
    bool m_stopping = false;
    bool m_hadStats = false;
    bool m_wasConnected = false; //!< The miner has reported its pool or node connected this launch.
    bool m_hasMined = false; //!< The miner has hashed since the user started it, so its setup works.
    bool m_multiGpu = false; //!< The miner last reported more than one GPU.
    int m_restarts = 0; //!< Automatic restarts since the user's start or the last long-lived launch.
    bool m_discardLogLine = false;
#ifdef Q_OS_WIN
    void* m_shutdownEvent = nullptr;
#endif
};
