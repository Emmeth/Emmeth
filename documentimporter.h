/*********************************
 *
 * documentimporter.h
 *
 * Imports DOCX (Word) and ODT (OpenDocument) files into a
 * QTextDocument by extracting them as ZIP archives and converting
 * the XML content to HTML.
 *
 **********************************/
#ifndef DOCUMENTIMPORTER_H
#define DOCUMENTIMPORTER_H

#include <QByteArray>
#include <QList>
#include <QPair>
#include <QString>

class QTextDocument;

namespace DocumentImporter {

bool isImportable(const QString &path);

bool importDocx(const QString &path, QTextDocument *document, QString *error = nullptr);
bool importOdt(const QString &path, QTextDocument *document, QString *error = nullptr);
bool import(const QString &path, QTextDocument *document, QString *error = nullptr);

QList<QPair<QString, QByteArray>> unzip(const QByteArray &data);

QString docxToHtml(const QByteArray &documentXml, const QByteArray &stylesXml = {});
QString odtToHtml(const QByteArray &contentXml, const QByteArray &stylesXml = {});

} // namespace DocumentImporter

#endif // DOCUMENTIMPORTER_H
