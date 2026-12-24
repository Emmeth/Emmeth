/*********************************
 *
 * zoomcontroller.h
 *
 * Independent view zoom of one text view (bible or document window).
 *
 * The zoom is a pure view transformation: the document is laid out
 * against a paint device whose logical DPI is scaled by the zoom
 * factor. All point based font sizes (including explicit sizes in HTML)
 * scale, while the document, its formatting and the stored font sizes
 * stay unchanged.
 *
 **********************************/
#ifndef ZOOMCONTROLLER_H
#define ZOOMCONTROLLER_H

#include <QImage>
#include <QList>
#include <QObject>
#include <QPointer>

class QTextEdit;
class QWidget;

class ZoomController : public QObject
{
    Q_OBJECT

public:
    static constexpr int MinimumZoom = 50;
    static constexpr int MaximumZoom = 300;
    static constexpr int DefaultZoom = 100;

    /** Discrete steps used by zoom in / zoom out (percent). */
    static QList<int> zoomSteps();

    /** Clamps a value to the supported range. */
    static int clamp(int percent);

    explicit ZoomController(QTextEdit *view);

    /** Controller of a window widget (searched among its children). */
    static ZoomController *forWidget(QWidget *widget);

    int zoom() const;
    QTextEdit *view() const;

public slots:
    void setZoom(int percent);
    void zoomIn();
    void zoomOut();
    void resetZoom();

    /** Re-applies the zoom, e.g. after the content was replaced. */
    void reapply();

signals:
    void zoomChanged(int percent);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void apply();

    QPointer<QTextEdit> m_view;
    int m_zoom = DefaultZoom;
    int m_wheelDelta = 0;
    QImage m_device;    ///< paint device with the scaled logical DPI
};

#endif // ZOOMCONTROLLER_H
