#include "threads_manager.h"
#include <QFile>
#include <QTextStream>
#include <QDate>
#include <QDateTime>

XmlLoaderThread::XmlLoaderThread(const QString& filename, QObject* parent)
        : QThread(parent), filename(filename) {
    LOG_INFO("XmlLoaderThread created for file: {}", filename.toStdString());
}

XmlLoaderThread::~XmlLoaderThread() {
    if (isRunning()) {
        quit();
        wait();
    }
    LOG_DEBUG("XmlLoaderThread destroyed");
}

void XmlLoaderThread::run() {
    LOG_INFO("XmlLoaderThread:  Started (Thread ID: {})",
             reinterpret_cast<quintptr>(QThread::currentThreadId()));

    emit progressUpdated(0, "Starting XML loading...");

    try {
        QThread::msleep(500);
        emit progressUpdated(25, "Opening file...");

        QFile file(filename);
        if (!file.exists()) {
            throw FileNotFoundException(filename.toStdString());
        }

        emit progressUpdated(50, "Parsing XML...");
        QThread::msleep(300);

        loadedData = xmlManager.importFromXml(filename);

        emit progressUpdated(75, "Processing data...");
        QThread::msleep(200);

        success = true;
        emit progressUpdated(100, "Loading completed");

        LOG_INFO("XmlLoaderThread: Successfully loaded {} total records",
                 loadedData.totalRecords());

        emit loadingCompleted();

    } catch (const FileNotFoundException&) {
        errorMessage = QString("File not found:  %1").arg(filename);
        LOG_ERROR("XmlLoaderThread: {}", errorMessage.toStdString());
        emit loadingFailed(errorMessage);
    } catch (const XmlParseException& e) {
        errorMessage = QString("XML parse error: %1").arg(e.what());
        LOG_ERROR("XmlLoaderThread:  {}", errorMessage.toStdString());
        emit loadingFailed(errorMessage);
    } catch (const std::exception& e) {
        errorMessage = QString("Loading error: %1").arg(e.what());
        LOG_ERROR("XmlLoaderThread: {}", errorMessage.toStdString());
        emit loadingFailed(errorMessage);
    }

    LOG_INFO("XmlLoaderThread: Finished");
}

XmlEditorThread::XmlEditorThread(const QString& outputFilename, QObject* parent)
        : QThread(parent), outputFilename(outputFilename) {
    LOG_INFO("XmlEditorThread created, output:  {}", outputFilename.toStdString());
}

XmlEditorThread::~XmlEditorThread() {
    if (isRunning()) {
        quit();
        wait();
    }
    LOG_DEBUG("XmlEditorThread destroyed");
}

void XmlEditorThread::setInputData(const XmlData& data) {
    QMutexLocker locker(&mutex);
    inputData = data;
    dataReady = true;
    dataReadyCondition.wakeAll();
    LOG_DEBUG("XmlEditorThread: Input data set ({} records)", data.totalRecords());
}

//void XmlEditorThread::onLoadingCompleted() {
//    LOG_DEBUG("XmlEditorThread:  Received loading completed signal");
//}

void XmlEditorThread:: run() {
    LOG_INFO("XmlEditorThread: Started (Thread ID: {})",
             reinterpret_cast<quintptr>(QThread::currentThreadId()));

    emit progressUpdated(0, "Waiting for data...");

    {
        QMutexLocker locker(&mutex);
        while (!dataReady) {
            LOG_DEBUG("XmlEditorThread: Waiting for input data...");
            dataReadyCondition.wait(&mutex, 100);
        }
    }

    emit progressUpdated(10, "Data received, processing...");

    try {
        QThread::msleep(300);
        emit progressUpdated(30, "Editing data...");

        processData();

        emit progressUpdated(60, "Saving to XML...");
        QThread::msleep(300);

        xmlManager.exportToXml(outputFilename,
                               inputData.dogs,
                               inputData.owners,
                               inputData.judges,
                               inputData.awards);

        emit progressUpdated(90, "Finalizing...");
        QThread::msleep(200);

        success = true;
        emit progressUpdated(100, "Editing completed");

        LOG_INFO("XmlEditorThread: Successfully saved to {}", outputFilename.toStdString());
        emit editingCompleted();

    } catch (const FileWriteException& e) {
        errorMessage = QString("Cannot write file: %1").arg(e.what());
        LOG_ERROR("XmlEditorThread: {}", errorMessage.toStdString());
        emit editingFailed(errorMessage);
    } catch (const std::exception& e) {
        errorMessage = QString("Editing error: %1").arg(e.what());
        LOG_ERROR("XmlEditorThread: {}", errorMessage.toStdString());
        emit editingFailed(errorMessage);
    }

    LOG_INFO("XmlEditorThread: Finished");
}

void XmlEditorThread::processData() {

    LOG_DEBUG("XmlEditorThread: Processing {} dogs, {} owners, {} judges, {} awards",
              inputData.dogs.size(), inputData.owners.size(),
              inputData.judges.size(), inputData.awards.size());

    inputData.exportDate = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm: ss");
}

HtmlReportThread::HtmlReportThread(const QString& xmlFilename,
                                   const QString& htmlFilename,
                                   QObject* parent)
        : QThread(parent), xmlFilename(xmlFilename), htmlFilename(htmlFilename) {
    LOG_INFO("HtmlReportThread created, input: {}, output: {}",
             xmlFilename.toStdString(), htmlFilename.toStdString());
}

HtmlReportThread::~HtmlReportThread() {
    if (isRunning()) {
        quit();
        wait();
    }
    LOG_DEBUG("HtmlReportThread destroyed");
}

void HtmlReportThread::onEditingCompleted() {
    QMutexLocker locker(&mutex);
    xmlReady = true;
    xmlReadyCondition.wakeAll();
    LOG_DEBUG("HtmlReportThread: Received editing completed signal");
}

void HtmlReportThread::run() {
    LOG_INFO("HtmlReportThread: Started (Thread ID: {})",
             reinterpret_cast<quintptr>(QThread::currentThreadId()));

    emit progressUpdated(0, "Waiting for XML file...");

    {
        QMutexLocker locker(&mutex);
        while (!xmlReady) {
            LOG_DEBUG("HtmlReportThread: Waiting for XML file...");
            xmlReadyCondition.wait(&mutex, 100);
        }
    }

    emit progressUpdated(10, "XML ready, generating report...");

    try {
        generateReport();

        success = true;
        emit progressUpdated(100, "Report completed");

        LOG_INFO("HtmlReportThread: Successfully generated {}", htmlFilename.toStdString());
        emit reportCompleted();

    } catch (const std::exception& e) {
        errorMessage = QString("Report generation error: %1").arg(e.what());
        LOG_ERROR("HtmlReportThread: {}", errorMessage.toStdString());
        emit reportFailed(errorMessage);
    }

    LOG_INFO("HtmlReportThread: Finished");
}

void HtmlReportThread::generateReport() {
    emit progressUpdated(20, "Loading XML data...");
    QThread::msleep(200);

    XmlData data = xmlManager.importFromXml(xmlFilename);

    emit progressUpdated(40, "Building HTML structure...");
    QThread::msleep(300);

    QString html = generateHtmlContent(data);

    emit progressUpdated(70, "Writing HTML file...");
    QThread::msleep(200);

    QFile file(htmlFilename);
    if (! file.open(QIODevice:: WriteOnly | QIODevice::Text)) {
        throw FileWriteException(htmlFilename.toStdString());
    }

    QTextStream stream(&file);
    stream. setEncoding(QStringConverter:: Utf8);
    stream << html;
    file.close();

    emit progressUpdated(90, "Finalizing report...");
}

QString HtmlReportThread::generateHtmlContent(const XmlData& data) {
    QString html;
    QTextStream stream(&html);

    stream << R"(<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Dog Exhibition Report (Multithreaded)</title>
    <style>
        * { margin: 0; padding: 0; box-sizing: border-box; }
        body {
            font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
            background:  linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            min-height: 100vh;
            padding: 20px;
        }
        .container {
            max-width: 1200px;
            margin: 0 auto;
            background: white;
            border-radius: 16px;
            box-shadow:  0 20px 60px rgba(0,0,0,0.3);
            overflow: hidden;
        }
        .header {
            background: linear-gradient(135deg, #1a1a2e 0%, #16213e 100%);
            color: white;
            padding:  40px;
            text-align: center;
        }
        .header h1 {
            font-size: 2.5em;
            margin-bottom: 10px;
            text-shadow: 2px 2px 4px rgba(0,0,0,0.3);
        }
        .header . subtitle {
            font-size:  1.1em;
            color: #a0aec0;
        }
        .thread-info {
            background: linear-gradient(135deg, #f093fb 0%, #f5576c 100%);
            color: white;
            padding: 20px 40px;
            margin: 20px;
            border-radius: 12px;
        }
        .thread-info h3 { margin-bottom: 15px; }
        .thread-info ul { list-style: none; }
        .thread-info li {
            padding: 8px 0;
            border-bottom: 1px solid rgba(255,255,255,0.2);
        }
        .thread-info li:last-child { border-bottom: none; }
        .stats {
            display: grid;
            grid-template-columns: repeat(4, 1fr);
            gap: 20px;
            padding: 30px 40px;
            background: #f8f9fa;
        }
        .stat-card {
            background: white;
            padding: 25px;
            border-radius:  12px;
            text-align: center;
            box-shadow: 0 4px 15px rgba(0,0,0,0.1);
            transition: transform 0.3s;
        }
        .stat-card:hover { transform: translateY(-5px); }
        .stat-number {
            font-size: 3em;
            font-weight:  bold;
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            -webkit-background-clip: text;
            -webkit-text-fill-color: transparent;
        }
        .stat-label {
            color: #6b7280;
            font-size: 0.9em;
            text-transform: uppercase;
            letter-spacing: 1px;
            margin-top: 5px;
        }
        .content { padding: 40px; }
        .section {
            margin-bottom: 40px;
        }
        .section-header {
            font-size: 1.5em;
            color: #1a1a2e;
            padding-bottom: 15px;
            margin-bottom: 20px;
            border-bottom:  3px solid #667eea;
            display: flex;
            align-items: center;
            gap: 10px;
        }
        . section-header . icon {
            font-size: 1.2em;
        }
        table {
            width: 100%;
            border-collapse: collapse;
            background: white;
            border-radius: 12px;
            overflow: hidden;
            box-shadow: 0 4px 15px rgba(0,0,0,0.1);
        }
        th {
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            color: white;
            padding: 15px;
            text-align: left;
            font-weight: 600;
            text-transform: uppercase;
            font-size: 0.85em;
            letter-spacing: 0.5px;
        }
        td {
            padding: 15px;
            border-bottom: 1px solid #e5e7eb;
        }
        tr:hover { background-color: #f8f9fa; }
        tr:last-child td { border-bottom: none; }
        .footer {
            background: #1a1a2e;
            color: #a0aec0;
            text-align:  center;
            padding: 30px;
        }
        .footer p { margin: 5px 0; }
        @media (max-width: 768px) {
            .stats { grid-template-columns: repeat(2, 1fr); }
            .header h1 { font-size:  1.8em; }
        }
    </style>
</head>
<body>
    <div class="container">
        <div class="header">
            <h1>🐕 Dog Exhibition Report</h1>
            <p class="subtitle">Generated using Multithreaded Processing</p>
        </div>

        <div class="thread-info">
            <h3>ℹ️ Multithreading Information</h3>
            <ul>
                <li><strong>Thread 1 (XmlLoaderThread):</strong> Loaded data from XML file</li>
                <li><strong>Thread 2 (XmlEditorThread):</strong> Processed and saved data to report XML</li>
                <li><strong>Thread 3 (HtmlReportThread):</strong> Generated this HTML report</li>
            </ul>
            <p style="margin-top: 15px;"><strong>Generated: </strong> )"
           << QDateTime::currentDateTime().toString("yyyy-MM-dd hh: mm:ss") << R"(</p>
        </div>

        <div class="stats">
            <div class="stat-card">
                <div class="stat-number">)" << data.dogs.size() << R"(</div>
                <div class="stat-label">Dogs</div>
            </div>
            <div class="stat-card">
                <div class="stat-number">)" << data.owners.size() << R"(</div>
                <div class="stat-label">Owners</div>
            </div>
            <div class="stat-card">
                <div class="stat-number">)" << data.judges.size() << R"(</div>
                <div class="stat-label">Judges</div>
            </div>
            <div class="stat-card">
                <div class="stat-number">)" << data.awards.size() << R"(</div>
                <div class="stat-label">Awards</div>
            </div>
        </div>

        <div class="content">
)";

    stream << R"(
            <div class="section">
                <h2 class="section-header"><span class="icon">🐶</span> Registered Dogs</h2>
                <table>
                    <thead>
                        <tr>
                            <th>ID</th>
                            <th>Name</th>
                            <th>Breed</th>
                            <th>Owner</th>
                        </tr>
                    </thead>
                    <tbody>
)";

    for (const auto& dog : data.dogs) {
        stream << "                        <tr>"
               << "<td>" << dog.id << "</td>"
               << "<td>" << QString::fromStdString(dog. name).toHtmlEscaped() << "</td>"
               << "<td>" << QString:: fromStdString(dog.breed).toHtmlEscaped() << "</td>"
               << "<td>" << QString::fromStdString(dog.ownerName).toHtmlEscaped() << "</td>"
               << "</tr>\n";
    }

    stream << R"(                    </tbody>
                </table>
            </div>
)";

    stream << R"(
            <div class="section">
                <h2 class="section-header"><span class="icon">👥</span> Dog Owners</h2>
                <table>
                    <thead>
                        <tr>
                            <th>ID</th>
                            <th>Name</th>
                            <th>Phone</th>
                            <th>Address</th>
                        </tr>
                    </thead>
                    <tbody>
)";

    for (const auto& owner : data.owners) {
        stream << "                        <tr>"
               << "<td>" << owner.id << "</td>"
               << "<td>" << QString::fromStdString(owner.firstName + " " + owner.lastName).toHtmlEscaped() << "</td>"
               << "<td>" << QString::fromStdString(owner.phone).toHtmlEscaped() << "</td>"
               << "<td>" << QString::fromStdString(owner.address).toHtmlEscaped() << "</td>"
               << "</tr>\n";
    }

    stream << R"(                    </tbody>
                </table>
            </div>
)";
    stream << R"(
            <div class="section">
                <h2 class="section-header"><span class="icon">⚖️</span> Judges</h2>
                <table>
                    <thead>
                        <tr>
                            <th>ID</th>
                            <th>Name</th>
                            <th>Phone</th>
                            <th>Specializations</th>
                        </tr>
                    </thead>
                    <tbody>
)";

    for (const auto& judge : data.judges) {
        QString specs;
        for (size_t i = 0; i < judge.specializations.size(); ++i) {
            specs += QString::fromStdString(judge.specializations[i]);
            if (i < judge. specializations.size() - 1) specs += ", ";
        }

        stream << "                        <tr>"
               << "<td>" << judge.id << "</td>"
               << "<td>" << QString:: fromStdString(judge.firstName + " " + judge.lastName).toHtmlEscaped() << "</td>"
               << "<td>" << QString::fromStdString(judge.phone).toHtmlEscaped() << "</td>"
               << "<td>" << specs. toHtmlEscaped() << "</td>"
               << "</tr>\n";
    }

    stream << R"(                    </tbody>
                </table>
            </div>
)";

    stream << R"(
            <div class="section">
                <h2 class="section-header"><span class="icon">🏆</span> Awards</h2>
                <table>
                    <thead>
                        <tr>
                            <th>ID</th>
                            <th>Award Name</th>
                            <th>Date</th>
                            <th>Dog</th>
                            <th>Judge</th>
                        </tr>
                    </thead>
                    <tbody>
)";

    for (const auto& award : data.awards) {
        stream << "                        <tr>"
               << "<td>" << award.id << "</td>"
               << "<td>" << QString::fromStdString(award.name).toHtmlEscaped() << "</td>"
               << "<td>" << QString::fromStdString(award. date).toHtmlEscaped() << "</td>"
               << "<td>" << QString::fromStdString(award.dogName).toHtmlEscaped() << "</td>"
               << "<td>" << QString::fromStdString(award.judgeName).toHtmlEscaped() << "</td>"
               << "</tr>\n";
    }

    stream << R"(                    </tbody>
                </table>
            </div>
        </div>

        <div class="footer">
            <p><strong>Dog Exhibition Management System</strong></p>
            <p>Multithreaded Report Generator</p>
            <p>Total Records: )" << data.totalRecords() << R"(</p>
        </div>
    </div>
</body>
</html>
)";

    return html;
}

ThreadsManager::ThreadsManager(QObject* parent)
        : QObject(parent),
          loaderThread(nullptr),
          editorThread(nullptr),
          reportThread(nullptr) {
    LOG_INFO("ThreadsManager created");
}

ThreadsManager:: ~ThreadsManager() {
    cancel();
    cleanup();
    LOG_DEBUG("ThreadsManager destroyed");
}

void ThreadsManager::startThreadedOperation(const QString& inputXml,
                                            const QString& outputXml,
                                            const QString& outputHtml) {
    if (running) {
        LOG_WARN("ThreadsManager:  Operation already in progress");
        return;
    }

    LOG_INFO("ThreadsManager: Starting threaded operation");
    LOG_DEBUG("  Input XML: {}", inputXml. toStdString());
    LOG_DEBUG("  Output XML: {}", outputXml.toStdString());
    LOG_DEBUG("  Output HTML: {}", outputHtml.toStdString());

    inputXmlPath = inputXml;
    outputXmlPath = outputXml;
    outputHtmlPath = outputHtml;

    cleanup();
    running = true;
    cancelled = false;

    startLoaderThread();
}

bool ThreadsManager::isRunning() const {
    return running;
}

void ThreadsManager::cancel() {
    if (! running) return;

    LOG_WARN("ThreadsManager: Cancelling operation");
    cancelled = true;

    if (loaderThread && loaderThread->isRunning()) {
        loaderThread->quit();
        loaderThread->wait(1000);
    }
    if (editorThread && editorThread->isRunning()) {
        editorThread->quit();
        editorThread->wait(1000);
    }
    if (reportThread && reportThread->isRunning()) {
        reportThread->quit();
        reportThread->wait(1000);
    }

    running = false;
}

void ThreadsManager::cleanup() {
    if (loaderThread) {
        if (loaderThread->isRunning()) {
            loaderThread->quit();
            loaderThread->wait();
        }
        delete loaderThread;
        loaderThread = nullptr;
    }

    if (editorThread) {
        if (editorThread->isRunning()) {
            editorThread->quit();
            editorThread->wait();
        }
        delete editorThread;
        editorThread = nullptr;
    }

    if (reportThread) {
        if (reportThread->isRunning()) {
            reportThread->quit();
            reportThread->wait();
        }
        delete reportThread;
        reportThread = nullptr;
    }

    LOG_DEBUG("ThreadsManager: Cleanup completed");
}

void ThreadsManager::startLoaderThread() {
    LOG_INFO("ThreadsManager: Starting loader thread");

    loaderThread = new XmlLoaderThread(inputXmlPath, this);

    connect(loaderThread, &XmlLoaderThread::loadingCompleted,
            this, &ThreadsManager::onLoadingCompleted);
    connect(loaderThread, &XmlLoaderThread::loadingFailed,
            this, &ThreadsManager::onLoadingFailed);
    connect(loaderThread, &XmlLoaderThread::progressUpdated,
            this, [this](int percent, const QString& msg) {
                emit progressUpdated(percent / 3, "Loading:  " + msg);
            });

    emit stageCompleted("Starting XML loading...");
    loaderThread->start();
}

void ThreadsManager::startEditorThread() {
    LOG_INFO("ThreadsManager: Starting editor thread");

    editorThread = new XmlEditorThread(outputXmlPath, this);

    editorThread->setInputData(loaderThread->getData());

    connect(editorThread, &XmlEditorThread::editingCompleted,
            this, &ThreadsManager::onEditingCompleted);
    connect(editorThread, &XmlEditorThread::editingFailed,
            this, &ThreadsManager:: onEditingFailed);
    connect(editorThread, &XmlEditorThread::progressUpdated,
            this, [this](int percent, const QString& msg) {
                emit progressUpdated(33 + percent / 3, "Editing: " + msg);
            });

    emit stageCompleted("Starting data editing...");
    editorThread->start();
}

void ThreadsManager::startReportThread() {
    LOG_INFO("ThreadsManager: Starting report thread");

    reportThread = new HtmlReportThread(outputXmlPath, outputHtmlPath, this);

    reportThread->onEditingCompleted();

    connect(reportThread, &HtmlReportThread:: reportCompleted,
            this, &ThreadsManager::onReportCompleted);
    connect(reportThread, &HtmlReportThread::reportFailed,
            this, &ThreadsManager::onReportFailed);
    connect(reportThread, &HtmlReportThread:: progressUpdated,
            this, [this](int percent, const QString& msg) {
                emit progressUpdated(66 + percent / 3, "Report: " + msg);
            });

    emit stageCompleted("Starting HTML report generation...");
    reportThread->start();
}

void ThreadsManager::onLoadingCompleted() {
    LOG_INFO("ThreadsManager: Loading completed");

    if (cancelled) {
        running = false;
        return;
    }

    emit stageCompleted("XML loading completed");
    startEditorThread();
}

void ThreadsManager::onLoadingFailed(const QString& error) {
    LOG_ERROR("ThreadsManager: Loading failed - {}", error. toStdString());
    running = false;
    emit threadsFailed("Loading failed: " + error);
}

void ThreadsManager::onEditingCompleted() {
    LOG_INFO("ThreadsManager:  Editing completed");

    if (cancelled) {
        running = false;
        return;
    }

    emit stageCompleted("Data editing completed");
    startReportThread();
}

void ThreadsManager::onEditingFailed(const QString& error) {
    LOG_ERROR("ThreadsManager:  Editing failed - {}", error. toStdString());
    running = false;
    emit threadsFailed("Editing failed: " + error);
}

void ThreadsManager::onReportCompleted() {
    LOG_INFO("ThreadsManager: Report completed");
    LOG_INFO("ThreadsManager: ✅ ALL THREADS COMPLETED SUCCESSFULLY");

    running = false;
    emit stageCompleted("HTML report generated");
    emit progressUpdated(100, "All tasks completed");
    emit allThreadsCompleted();
}

void ThreadsManager::onReportFailed(const QString& error) {
    LOG_ERROR("ThreadsManager: Report failed - {}", error.toStdString());
    running = false;
    emit threadsFailed("Report generation failed:  " + error);
}