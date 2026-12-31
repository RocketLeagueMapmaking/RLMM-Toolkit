#pragma once

#include <QProxyStyle>

struct RLMMTheme;

inline const char* const PROPERTY_WAITING = "waiting";

// The look of the toolkit and of all plugins: rectangles in two tones with drop shadows, in the
// style of Material Design 2. Set on the QApplication, so plugins get it for the standard widgets
// without doing anything:
//
//   QGroupBox                  a card with a title bar
//   QPushButton                a gray button
//   QPushButton, setDefault()  a green button, for the main action
//   QPushButton, setProperty("waiting", true)
//                              a yellow button, while waiting for the user to do something
//   QIcon, setIsMask(true)     an icon in the color of the text next to it, see icons.hpp
//
// Widgets that are not mentioned in here look like in Qt's Fusion style, with these colors.
class RLMMStyle : public QProxyStyle {
public:
    explicit RLMMStyle(const RLMMTheme& theme);

    // The preference for the light theme. Setting it saves it, and changes the whole application.
    static bool isLight();
    static void setLight(bool light);

    // Gives the application the preferred theme
    static void apply();

    QPalette standardPalette() const override;

    void drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const override;
    void drawControl(ControlElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const override;
    void drawComplexControl(ComplexControl control, const QStyleOptionComplex* option, QPainter* painter, const QWidget* widget) const override;

    QRect subElementRect(SubElement element, const QStyleOption* option, const QWidget* widget) const override;
    QRect subControlRect(ComplexControl control, const QStyleOptionComplex* option, SubControl subControl, const QWidget* widget) const override;
    QSize sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size, const QWidget* widget) const override;
    int pixelMetric(PixelMetric metric, const QStyleOption* option, const QWidget* widget) const override;

private:
    const RLMMTheme& mTheme;
};
