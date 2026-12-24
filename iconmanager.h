/*********************************
 *
 * iconmanager.h
 *
 * Central provider for the application's SVG icons (Lucide). Icons are
 * rendered from SVG at the requested size and tinted with colors of the
 * active Qt palette, so they follow Light, Dark and System themes.
 *
 **********************************/
#ifndef ICONMANAGER_H
#define ICONMANAGER_H

#include <QColor>
#include <QIcon>
#include <QList>
#include <QObject>
#include <QPair>
#include <QPointer>

class QAbstractButton;
class QAction;
class QPalette;

class IconManager : public QObject
{
    Q_OBJECT

public:
    explicit IconManager(QObject *parent = nullptr);

    /** Application wide manager, created on first use. */
    static IconManager *instance();

    /** Uniform icon size of toolbars (Lucide icons use a 24 px grid, stroke 2). */
    static int toolbarIconSize();

    static QString resourcePath(const QString &name);
    static bool hasIcon(const QString &name);

    /** Palette-tinted icon; an empty icon if the name is unknown. */
    QIcon icon(const QString &name) const;

    /** Color used for an icon mode in the given palette. */
    static QColor colorFor(QIcon::Mode mode, const QPalette &palette);

    /** Replaces currentColor in an SVG document with the given color. */
    static QByteArray tintedSvg(const QByteArray &svg, const QColor &color);

    /** Sets the icon and keeps it updated on theme changes. */
    void bind(QAction *action, const QString &name);
    void bind(QAbstractButton *button, const QString &name);

    /** Re-applies all bound icons (called on palette changes). */
    void refresh();

signals:
    void iconsChanged();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QList<QPair<QPointer<QAction>, QString>> m_actions;
    QList<QPair<QPointer<QAbstractButton>, QString>> m_buttons;
};

#endif // ICONMANAGER_H
