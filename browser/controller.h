// Browser controller: reads the controller through SDL (each process reads its
// own) and turns it into an on-screen cursor. The left stick or the D-pad move
// the cursor, A clicks, the right stick scrolls. Clicks and scrolling become
// real mouse events in the window, so the page cannot tell the difference.
#pragma once

#include <QHash>
#include <QObject>
#include <QPointF>
#include <QTimer>
#include <QVariantMap>

class QQuickWindow;
struct _SDL_GameController;

class Controller : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QPointF cursor READ cursor NOTIFY cursorChanged)
    // The cursor hides when the real mouse is used and comes back when the
    // controller moves.
    Q_PROPERTY(bool showCursor READ showCursor NOTIFY cursorChanged)
    Q_PROPERTY(bool connected READ connected NOTIFY connectedChanged)
    // Button labels of the last controller used: { confirm, back, up, left, plus, l, r }.
    Q_PROPERTY(QVariantMap labels READ labels NOTIFY connectedChanged)
    // With the shell keyboard open, the controller does not touch the browser.
    Q_PROPERTY(bool isPaused READ isPaused WRITE setIsPaused NOTIFY isPausedChanged)
    // Menu open: the cursor stops; D-pad/stick become "above"/"below" and
    // confirm does not click the page.
    Q_PROPERTY(bool menuMode READ menuMode WRITE setMenuMode NOTIFY menuModeChanged)
    // Page list open (<select>): D-pad/stick become the arrow keys, confirm
    // becomes Enter and back becomes Esc (both close the list).
    Q_PROPERTY(bool listMode READ listMode WRITE setListMode NOTIFY listModeChanged)

public:
    explicit Controller(QObject *parent = nullptr);
    ~Controller() override;

    void setWindow(QQuickWindow *win);
    QPointF cursor() const { return m_cursor; }
    bool showCursor() const { return m_showCursor; }
    bool connected() const { return !m_controllers.isEmpty(); }
    QVariantMap labels() const;
    bool isPaused() const { return m_isPaused; }
    void setIsPaused(bool p);
    bool menuMode() const { return m_menu; }
    void setMenuMode(bool m);
    bool listMode() const { return m_list; }
    void setListMode(bool l);

    Q_INVOKABLE void click();
    Q_INVOKABLE void scroll(qreal dx, qreal dy);
    // Desenvolvimento: LBLAUNCH_NAV_SCRIPT (ver controle.cpp).
    void script(const QString &caption);

signals:
    // "confirm", "back", "l", "r", "plus", "up" (top button), "left" (left button); in menu mode
    // also "above" and "below" (D-pad or stick).
    void btn(const QString &name);
    void cursorChanged();
    void connectedChanged();
    void isPausedChanged();
    void menuModeChanged();
    void listModeChanged();
    // Clicked with the controller (to check whether it landed on a text field).
    void tapped();

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

private:
    void read();
    // Button by position ("confirm", "back", ...), from the controller or the
    // script.
    void press(const QString &name);
    // Confirm on the right (Nintendo convention or layout forced in
    // Controllers)?
    bool confirmRight(int instance) const;
    void resetAxes();
    void key(int code);
    void step();
    void moveTo(QPointF p);

    QQuickWindow *m_win = nullptr;
    QHash<int, _SDL_GameController *> m_controllers;
    enum Family { Generic, Xbox, PlayStation, Nintendo };
    QHash<int, Family> m_families;
    int m_last = -1; // controller that sent the last command
    int m_forcedLayout = 0; // 0 automatic, 1 confirm on the bottom, 2 confirm on the right (controllers/layout)
    QTimer m_reading;
    QPointF m_cursor;
    bool m_showCursor = false;
    bool m_isPaused = false;
    bool m_menu = false;
    bool m_list = false;
    int m_menuDirection = 0;
    qint64 m_nextRepeat = 0;
    // Eixos (-1..1) e direcional.
    qreal m_ex = 0, m_ey = 0, m_rx = 0, m_ry = 0;
    int m_dx = 0, m_dy = 0;
    bool m_synthetic = false;
};

// Asks the shell for text (Lobby's virtual keyboard) over the session D-Bus.
class ShellKeyboard : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool isOpen READ isOpen NOTIFY isOpenChanged)
public:
    using QObject::QObject;
    bool isOpen() const { return m_isOpen; }
    // false if the shell is not running (browser opened outside Lobby).
    Q_INVOKABLE bool request(const QString &question, const QString &caption, bool password);
signals:
    void answered(const QString &caption);
    void cancelled();
    void isOpenChanged();
private:
    bool m_isOpen = false;
};
