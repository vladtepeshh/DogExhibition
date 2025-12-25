#ifndef THREADS_MANAGER_H
#define THREADS_MANAGER_H

#include <QThread>
#include <QMutex>
#include <QWaitCondition>
#include <QString>
#include <QVector>
#include <QStringList>
#include <atomic>
#include "logger.h"
#include "xml_manager.h"
#include "core/exceptions.h"

class XmlLoaderThread : public QThread {
Q_OBJECT

public:
    explicit XmlLoaderThread(const QString& filename, QObject* parent = nullptr);
    ~XmlLoaderThread() override;

    XmlData getData() const { return loadedData; }
//    bool isSuccessful() const { return success; }
//    QString getErrorMessage() const { return errorMessage; }

signals:
    void loadingCompleted();
    void loadingFailed(const QString& error);
    void progressUpdated(int percent, const QString& message);

protected:
    void run() override;

private:
    QString filename;
    XmlData loadedData;
    std::atomic<bool> success{false};
    QString errorMessage;
    XmlManager xmlManager;
};

class XmlEditorThread : public QThread {
Q_OBJECT

public:
    explicit XmlEditorThread(const QString& outputFilename, QObject* parent = nullptr);
    ~XmlEditorThread() override;

    void setInputData(const XmlData& data);
//    bool isSuccessful() const { return success; }
//    QString getErrorMessage() const { return errorMessage; }
//    QString getOutputFilename() const { return outputFilename; }

signals:
    void editingCompleted();
    void editingFailed(const QString& error);
    void progressUpdated(int percent, const QString& message);

public slots:
//    void onLoadingCompleted();

protected:
    void run() override;

private:
    XmlData inputData;
    QString outputFilename;
    std::atomic<bool> success{false};
    std::atomic<bool> dataReady{false};
    QString errorMessage;
    QMutex mutex;
    QWaitCondition dataReadyCondition;
    XmlManager xmlManager;

    void processData();
};

class HtmlReportThread : public QThread {
Q_OBJECT

public:
    explicit HtmlReportThread(const QString& xmlFilename,
                              const QString& htmlFilename,
                              QObject* parent = nullptr);
    ~HtmlReportThread() override;

//    bool isSuccessful() const { return success; }
//    QString getErrorMessage() const { return errorMessage; }
//    QString getHtmlFilename() const { return htmlFilename; }

signals:
    void reportCompleted();
    void reportFailed(const QString& error);
    void progressUpdated(int percent, const QString& message);

public slots:
    void onEditingCompleted();

protected:
    void run() override;

private:
    QString xmlFilename;
    QString htmlFilename;
    std::atomic<bool> success{false};
    std::atomic<bool> xmlReady{false};
    QString errorMessage;
    QMutex mutex;
    QWaitCondition xmlReadyCondition;
    XmlManager xmlManager;

    QString generateHtmlContent(const XmlData& data);
    void generateReport();
};

class ThreadsManager : public QObject {
Q_OBJECT

public:
    explicit ThreadsManager(QObject* parent = nullptr);
    ~ThreadsManager() override;

    void startThreadedOperation(const QString& inputXml,
                                const QString& outputXml,
                                const QString& outputHtml);

    bool isRunning() const;

    void cancel();

signals:
    void allThreadsCompleted();
    void threadsFailed(const QString& error);
    void progressUpdated(int percent, const QString& stage);
    void stageCompleted(const QString& stageName);

private slots:
    void onLoadingCompleted();
    void onLoadingFailed(const QString& error);
    void onEditingCompleted();
    void onEditingFailed(const QString& error);
    void onReportCompleted();
    void onReportFailed(const QString& error);

private:
    XmlLoaderThread* loaderThread;
    XmlEditorThread* editorThread;
    HtmlReportThread* reportThread;

    QString inputXmlPath;
    QString outputXmlPath;
    QString outputHtmlPath;

    std::atomic<bool> running{false};
    std::atomic<bool> cancelled{false};

    void cleanup();
    void startLoaderThread();
    void startEditorThread();
    void startReportThread();
};

#endif // THREADS_MANAGER_H