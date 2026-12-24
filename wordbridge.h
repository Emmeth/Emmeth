/*********************************
 *
 * wordbridge.h
 *
 * "Send to Word": writes the content as DOCX and inserts it at the
 * cursor of the active Microsoft Word document, or opens it as a new
 * document. No plugin is needed:
 *   macOS   - AppleScript ("insert file" / "open"), requires the
 *             Automation permission (NSAppleEventsUsageDescription)
 *   Windows - Word COM automation through PowerShell
 *   other   - opens the file with the default word processor
 *
 **********************************/
#ifndef WORDBRIDGE_H
#define WORDBRIDGE_H

#include "documentexporter.h"

#include <QObject>
#include <QStringList>

class QProcess;

class WordBridge : public QObject
{
    Q_OBJECT

public:
    enum class Result { Inserted, Opened, OpenedWithDefaultApplication, Failed };
    Q_ENUM(Result)

    explicit WordBridge(QObject *parent = nullptr);

    /** true if Microsoft Word is installed (macOS/Windows). */
    static bool isWordInstalled();

    /** Directory Word can read (Office group container on macOS). */
    static QString exchangeDirectory();

    /** Program and arguments used to insert/open fileName in Word. */
    static QString program();
    static QStringList arguments(const QString &fileName);

    /** Starts the transfer; emits finished() when done. */
    bool send(const DocumentExporter::Content &content, QString *error = nullptr);

    QString lastFile() const;

signals:
    void finished(WordBridge::Result result, const QString &message);

private:
    void processFinished();

    QProcess *m_process = nullptr;
    QString m_file;
};

#endif // WORDBRIDGE_H
