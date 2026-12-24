/*********************************
 *
 * wordbridge.cpp
 *
 **********************************/
#include "wordbridge.h"

#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <QUrl>

namespace {

#if defined(Q_OS_MACOS)
const char *const kWordBundleId = "com.microsoft.Word";

// argv: POSIX path of the DOCX file
const char *const kAppleScript[] = {
    "on run argv",
    "set docPath to item 1 of argv",
    "tell application id \"com.microsoft.Word\"",
    "activate",
    "if (count of documents) is 0 then",
    "open (POSIX file docPath)",
    "return \"opened\"",
    "end if",
    "insert file at (text object of selection) file name docPath",
    "return \"inserted\"",
    "end tell",
    "end run",
};
#endif

QString sanitizedFileName(const QString &title)
{
    QString name = title;
    name.replace(QRegularExpression(QStringLiteral("[\\\\/:*?\"<>|\\x00-\\x1F]")), QStringLiteral(" "));
    name = name.simplified();
    if(name.isEmpty())
        name = QStringLiteral("Emmeth");
    return name.left(80);
}

} // namespace

WordBridge::WordBridge(QObject *parent)
    : QObject(parent)
{
}

bool WordBridge::isWordInstalled()
{
#if defined(Q_OS_MACOS)
    for(const QString &base : {QStringLiteral("/Applications"), QDir::homePath() + QStringLiteral("/Applications")})
        if(QFileInfo::exists(base + QStringLiteral("/Microsoft Word.app")))
            return true;
    return false;
#elif defined(Q_OS_WIN)
    QSettings registry(QStringLiteral("HKEY_CLASSES_ROOT\\Word.Application\\CLSID"), QSettings::NativeFormat);
    return !registry.value(QStringLiteral(".")).toString().isEmpty();
#else
    return false;
#endif
}

QString WordBridge::exchangeDirectory()
{
#if defined(Q_OS_MACOS)
    // The sandboxed Word can read the Office group container without asking.
    const QString office = QDir::homePath() + QStringLiteral("/Library/Group Containers/UBF8T346G9.Office");
    if(QFileInfo(office).isDir()){
        const QString directory = office + QStringLiteral("/Emmeth");
        if(QDir().mkpath(directory))
            return directory;
    }
#endif
    const QString directory = QStandardPaths::writableLocation(QStandardPaths::TempLocation)
                              + QStringLiteral("/Emmeth");
    QDir().mkpath(directory);
    return directory;
}

QString WordBridge::program()
{
#if defined(Q_OS_MACOS)
    return QStringLiteral("/usr/bin/osascript");
#elif defined(Q_OS_WIN)
    return QStringLiteral("powershell.exe");
#else
    return QString();
#endif
}

QStringList WordBridge::arguments(const QString &fileName)
{
    QStringList args;
#if defined(Q_OS_MACOS)
    for(const char *line : kAppleScript)
        args << QStringLiteral("-e") << QString::fromLatin1(line);
    args << QDir::toNativeSeparators(fileName);
#elif defined(Q_OS_WIN)
    QString path = QDir::toNativeSeparators(fileName);
    path.replace(QLatin1Char('\''), QStringLiteral("''"));
    const QString script = QStringLiteral(
        "$ErrorActionPreference='Stop';"
        "try { $w=[Runtime.InteropServices.Marshal]::GetActiveObject('Word.Application') } catch { $w=$null };"
        "if ($w -ne $null -and $w.Documents.Count -gt 0) {"
        "  $w.Selection.InsertFile('%1'); $w.Activate(); 'inserted'"
        "} else {"
        "  if ($w -eq $null) { $w=New-Object -ComObject Word.Application };"
        "  $w.Visible=$true; [void]$w.Documents.Open('%1'); $w.Activate(); 'opened'"
        "}").arg(path);
    args << QStringLiteral("-NoProfile") << QStringLiteral("-NonInteractive")
         << QStringLiteral("-Command") << script;
#else
    Q_UNUSED(fileName)
#endif
    return args;
}

QString WordBridge::lastFile() const
{
    return m_file;
}

bool WordBridge::send(const DocumentExporter::Content &content, QString *error)
{
    if(m_process){
        if(error)
            *error = tr("A transfer to Word is still running.");
        return false;
    }

    const QString name = QStringLiteral("%1 %2.docx")
                             .arg(sanitizedFileName(content.title),
                                  QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss")));
    m_file = QDir(exchangeDirectory()).filePath(name);
    if(!DocumentExporter::exportTo(content, m_file, DocumentExporter::Format::Docx, error))
        return false;

    if(program().isEmpty() || !isWordInstalled()){
        const bool opened = QDesktopServices::openUrl(QUrl::fromLocalFile(m_file));
        emit finished(opened ? Result::OpenedWithDefaultApplication : Result::Failed,
                      opened ? tr("Microsoft Word is not available. The document was opened with the "
                                  "default application.")
                             : tr("The document could not be opened: %1").arg(m_file));
        return opened;
    }

    m_process = new QProcess(this);
    m_process->setProgram(program());
    m_process->setArguments(arguments(m_file));
    connect(m_process, &QProcess::finished, this, &WordBridge::processFinished);
    connect(m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError e){
        if(e == QProcess::FailedToStart)
            processFinished();
    });
    m_process->start();
    return true;
}

void WordBridge::processFinished()
{
    if(!m_process)
        return;
    const QString output = QString::fromUtf8(m_process->readAllStandardOutput()).trimmed();
    const QString errors = QString::fromUtf8(m_process->readAllStandardError()).trimmed();
    const bool ok = m_process->exitStatus() == QProcess::NormalExit && m_process->exitCode() == 0;
    m_process->deleteLater();
    m_process = nullptr;

    if(ok && output.contains(QLatin1String("inserted"))){
        emit finished(Result::Inserted, tr("The text was inserted at the cursor position in Word."));
        return;
    }
    if(ok && output.contains(QLatin1String("opened"))){
        emit finished(Result::Opened, tr("The text was opened as a new Word document."));
        return;
    }

    // Automation refused (macOS: -1743) or Word did not respond: open the file.
    QString reason = errors;
#if defined(Q_OS_MACOS)
    if(errors.contains(QLatin1String("-1743")))
        reason = tr("Emmeth is not allowed to control Microsoft Word. Allow it in System Settings "
                    "\u203a Privacy & Security \u203a Automation.");
#endif
    const bool opened = QDesktopServices::openUrl(QUrl::fromLocalFile(m_file));
    emit finished(opened ? Result::OpenedWithDefaultApplication : Result::Failed,
                  opened ? tr("The text could not be inserted (%1). It was opened as a new document instead.")
                               .arg(reason.isEmpty() ? tr("no response from Word") : reason)
                         : tr("Sending to Word failed: %1").arg(reason));
}
