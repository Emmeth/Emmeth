/*********************************
 *
 * iconmanager.cpp
 *
 * Palette-tinted SVG icons.
 *
 **********************************/
#include "iconmanager.h"

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QEvent>
#include <QFile>
#include <QGuiApplication>
#include <QHash>
#include <QIconEngine>
#include <QPainter>
#include <QPalette>
#include <QStyleHints>
#include <QSvgRenderer>

namespace {

/** Renders an SVG icon with the palette color of the requested mode. */
class PaletteSvgIconEngine : public QIconEngine
{
public:
    PaletteSvgIconEngine(const QString &name, const QByteArray &svg)
        : m_name(name), m_svg(svg) {}

    QIconEngine *clone() const override
    {
        return new PaletteSvgIconEngine(m_name, m_svg);
    }

    QString key() const override
    {
        return QStringLiteral("PaletteSvgIconEngine");
    }

    QString iconName() override
    {
        return m_name;
    }

    QSize actualSize(const QSize &size, QIcon::Mode, QIcon::State) override
    {
        const int side = qMin(size.width(), size.height());
        return QSize(side, side);
    }

    void paint(QPainter *painter, const QRect &rect, QIcon::Mode mode, QIcon::State) override
    {
        QSvgRenderer renderer(IconManager::tintedSvg(m_svg, IconManager::colorFor(mode, qApp->palette())));
        const int side = qMin(rect.width(), rect.height());
        const QRect square(rect.x() + (rect.width() - side) / 2,
                           rect.y() + (rect.height() - side) / 2, side, side);
        renderer.render(painter, square);
    }

    QPixmap pixmap(const QSize &size, QIcon::Mode mode, QIcon::State state) override
    {
        return scaledPixmap(size, mode, state, 1.0);
    }

    QPixmap scaledPixmap(const QSize &size, QIcon::Mode mode, QIcon::State, qreal scale) override
    {
        const QColor color = IconManager::colorFor(mode, qApp->palette());
        const QSize deviceSize = actualSize(size, mode, QIcon::Off) * scale;
        if(deviceSize.isEmpty())
            return QPixmap();

        const QString cacheKey = QStringLiteral("%1x%2-%3")
                                     .arg(deviceSize.width()).arg(deviceSize.height())
                                     .arg(color.rgba(), 8, 16, QLatin1Char('0'));
        auto it = m_cache.constFind(cacheKey);
        if(it != m_cache.constEnd())
            return it.value();

        QPixmap pixmap(deviceSize);
        pixmap.fill(Qt::transparent);
        {
            QPainter painter(&pixmap);
            QSvgRenderer renderer(IconManager::tintedSvg(m_svg, color));
            renderer.render(&painter, QRectF(QPointF(0, 0), QSizeF(deviceSize)));
        }
        pixmap.setDevicePixelRatio(scale);
        if(m_cache.size() > 64)
            m_cache.clear();
        m_cache.insert(cacheKey, pixmap);
        return pixmap;
    }

private:
    QString m_name;
    QByteArray m_svg;
    QHash<QString, QPixmap> m_cache;
};

} // namespace

IconManager::IconManager(QObject *parent)
    : QObject(parent)
{
    if(qApp)
        qApp->installEventFilter(this);
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged,
            this, &IconManager::refresh);
}

IconManager *IconManager::instance()
{
    static IconManager *manager = nullptr;
    if(!manager)
        manager = new IconManager(QCoreApplication::instance());
    return manager;
}

int IconManager::toolbarIconSize()
{
    return 20;
}

QString IconManager::resourcePath(const QString &name)
{
    return QStringLiteral(":/icons/lucide/%1.svg").arg(name);
}

bool IconManager::hasIcon(const QString &name)
{
    return QFile::exists(resourcePath(name));
}

QIcon IconManager::icon(const QString &name) const
{
    QFile file(resourcePath(name));
    if(!file.open(QIODevice::ReadOnly))
        return QIcon();
    return QIcon(new PaletteSvgIconEngine(name, file.readAll()));
}

QColor IconManager::colorFor(QIcon::Mode mode, const QPalette &palette)
{
    switch(mode){
    case QIcon::Disabled:
        return palette.color(QPalette::Disabled, QPalette::WindowText);
    case QIcon::Selected:
        return palette.color(QPalette::Active, QPalette::HighlightedText);
    case QIcon::Normal:
    case QIcon::Active:
        break;
    }
    return palette.color(QPalette::Active, QPalette::WindowText);
}

QByteArray IconManager::tintedSvg(const QByteArray &svg, const QColor &color)
{
    QByteArray result = svg;
    result.replace("currentColor", color.name(QColor::HexRgb).toLatin1());
    if(color.alpha() < 255){
        // Apply transparency (e.g. disabled colors) to the whole icon.
        result.replace("<svg", QByteArray("<svg opacity=\"")
                                   + QByteArray::number(color.alphaF(), 'f', 3) + "\"");
    }
    return result;
}

void IconManager::bind(QAction *action, const QString &name)
{
    if(!action || !hasIcon(name))
        return;
    action->setIcon(icon(name));
    m_actions.append({QPointer<QAction>(action), name});
}

void IconManager::bind(QAbstractButton *button, const QString &name)
{
    if(!button || !hasIcon(name))
        return;
    button->setIcon(icon(name));
    m_buttons.append({QPointer<QAbstractButton>(button), name});
}

void IconManager::refresh()
{
    // Re-setting the icon notifies toolbars and buttons to repaint with
    // the colors of the new palette.
    for(int i = m_actions.size() - 1; i >= 0; --i){
        if(!m_actions.at(i).first){
            m_actions.removeAt(i);
            continue;
        }
        m_actions.at(i).first->setIcon(icon(m_actions.at(i).second));
    }
    for(int i = m_buttons.size() - 1; i >= 0; --i){
        if(!m_buttons.at(i).first){
            m_buttons.removeAt(i);
            continue;
        }
        m_buttons.at(i).first->setIcon(icon(m_buttons.at(i).second));
    }
    emit iconsChanged();
}

bool IconManager::eventFilter(QObject *watched, QEvent *event)
{
    if(watched == qApp && event->type() == QEvent::ApplicationPaletteChange)
        refresh();
    return QObject::eventFilter(watched, event);
}
