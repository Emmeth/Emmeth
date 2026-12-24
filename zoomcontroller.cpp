/*********************************
 *
 * zoomcontroller.cpp
 *
 * Independent view zoom of one text view.
 *
 **********************************/
#include "zoomcontroller.h"

#include <QAbstractTextDocumentLayout>
#include <QScrollBar>
#include <QTextDocument>
#include <QTextEdit>
#include <QWheelEvent>

#include <algorithm>

QList<int> ZoomController::zoomSteps()
{
    return {50, 67, 75, 80, 90, 100, 110, 125, 150, 175, 200, 250, 300};
}

int ZoomController::clamp(int percent)
{
    return std::clamp(percent, MinimumZoom, MaximumZoom);
}

ZoomController::ZoomController(QTextEdit *view)
    : QObject(view)
    , m_view(view)
    , m_device(1, 1, QImage::Format_ARGB32)
{
    setObjectName(QStringLiteral("zoomController"));
    if(m_view)
        m_view->viewport()->installEventFilter(this);
}

ZoomController *ZoomController::forWidget(QWidget *widget)
{
    return widget ? widget->findChild<ZoomController *>(QString(), Qt::FindChildrenRecursively)
                  : nullptr;
}

int ZoomController::zoom() const
{
    return m_zoom;
}

QTextEdit *ZoomController::view() const
{
    return m_view;
}

void ZoomController::setZoom(int percent)
{
    percent = clamp(percent);
    if(percent == m_zoom)
        return;
    m_zoom = percent;
    apply();
    emit zoomChanged(m_zoom);
}

void ZoomController::zoomIn()
{
    const QList<int> steps = zoomSteps();
    for(int step : steps){
        if(step > m_zoom){
            setZoom(step);
            return;
        }
    }
    setZoom(MaximumZoom);
}

void ZoomController::zoomOut()
{
    const QList<int> steps = zoomSteps();
    for(auto it = steps.crbegin(); it != steps.crend(); ++it){
        if(*it < m_zoom){
            setZoom(*it);
            return;
        }
    }
    setZoom(MinimumZoom);
}

void ZoomController::resetZoom()
{
    setZoom(DefaultZoom);
}

void ZoomController::reapply()
{
    apply();
}

void ZoomController::apply()
{
    if(!m_view)
        return;
    QTextDocument *document = m_view->document();
    QAbstractTextDocumentLayout *layout = document->documentLayout();

    // Keep the relative scroll position.
    QScrollBar *bar = m_view->verticalScrollBar();
    const double position = bar->maximum() > 0 ? double(bar->value()) / bar->maximum() : 0.0;

    if(m_zoom == DefaultZoom){
        layout->setPaintDevice(nullptr);
    } else {
        const double dpi = m_view->viewport()->logicalDpiY() * m_zoom / 100.0;
        const int dotsPerMeter = qRound(dpi / 0.0254);
        m_device.setDotsPerMeterX(dotsPerMeter);
        m_device.setDotsPerMeterY(dotsPerMeter);
        layout->setPaintDevice(&m_device);
    }
    // Relayout without touching the content (no undo step, no modification).
    document->markContentsDirty(0, document->characterCount());
    m_view->viewport()->update();

    bar->setValue(qRound(position * bar->maximum()));
}

bool ZoomController::eventFilter(QObject *watched, QEvent *event)
{
    if(m_view && watched == m_view->viewport() && event->type() == QEvent::Wheel){
        auto *wheel = static_cast<QWheelEvent *>(event);
        // Qt maps Cmd to ControlModifier on macOS.
        if(wheel->modifiers() & Qt::ControlModifier){
            m_wheelDelta += wheel->angleDelta().y();
            // Trackpads deliver small deltas: one step per notch (120).
            while(m_wheelDelta >= 120){
                zoomIn();
                m_wheelDelta -= 120;
            }
            while(m_wheelDelta <= -120){
                zoomOut();
                m_wheelDelta += 120;
            }
            wheel->accept();
            return true;
        }
    }
    return QObject::eventFilter(watched, event);
}
