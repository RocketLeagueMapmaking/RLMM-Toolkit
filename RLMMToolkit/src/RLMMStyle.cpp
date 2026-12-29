#include "RLMMStyle.hpp"

#include <QAbstractItemView>
#include <QComboBox>
#include <QPainter>
#include <QPalette>
#include <QStyleFactory>
#include <QStyleOption>
#include <QtMath>

namespace {

const QColor GREEN("#106009");           // The two greens of the logo
const QColor DARK_GREEN("#062604");
const QColor LIGHT_GREEN("#4CAF50");     // For lines and links, which are hard to see in the others
const QColor BLACK("#000000");
const QColor WHITE("#FFFFFF");

// From the back to the front
const QColor WINDOW_GRAY("#202020");
const QColor CARD_GRAY("#2D2D2D");
const QColor FIELD_GRAY("#3C3C3C");
const QColor BUTTON_GRAY("#505050");
const QColor DISABLED_GRAY("#383838");
const QColor LINE_GRAY("#8A8A8A");

const double CARD_ELEVATION = 1.5;
const double BUTTON_ELEVATION = 1;
const int BUTTON_EDGE = 6;               // Width of the darker tone on the left
const int BUTTON_PADDING = 14;
const int TITLE_PADDING = 7;
const int FIELD_PADDING = 6;

// A widget cannot paint outside of itself, so its shadow takes up some of its own space.
QMargins shadowMargins(double elevation) {
    const int side = qCeil(2 * elevation);
    return QMargins(side, qCeil(elevation), side, qCeil(3 * elevation));
}

QSize shadowSize(double elevation) {
    const QMargins margins = shadowMargins(elevation);
    return QSize(margins.left() + margins.right(), margins.top() + margins.bottom());
}

// Layers of rectangles that get larger add up to a soft edge.
void drawShadow(QPainter* painter, const QRectF& rect, double elevation) {
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(Qt::NoPen);

    const int layers = qCeil(6 * elevation);
    painter->setBrush(QColor(0, 0, 0, 160 / layers));
    for (int i = 1; i <= layers; ++i) {
        const double size = 0.5 * i - elevation;
        const double radius = qMax(size, 0.0);
        painter->drawRoundedRect(rect.adjusted(-size, -size, size, size).translated(0, elevation), radius, radius);
    }
    painter->restore();
}

void drawButton(const QStyleOptionButton& button, QPainter* painter) {
    const bool enabled = button.state & QStyle::State_Enabled;
    const bool pressed = button.state & (QStyle::State_Sunken | QStyle::State_On);
    const bool hovered = button.state & QStyle::State_MouseOver;
    const bool main = button.features & QStyleOptionButton::DefaultButton;

    QColor face = main ? GREEN : BUTTON_GRAY;
    QColor edge = main ? DARK_GREEN : BLACK;
    if (!enabled) {
        face = DISABLED_GRAY;
        edge = WINDOW_GRAY;
    }
    else if (pressed) {
        face = face.darker(130);
    }
    else if (hovered) {
        face = face.lighter(130);
    }

    const QRect rect = button.rect.marginsRemoved(shadowMargins(BUTTON_ELEVATION));
    if (enabled) {
        drawShadow(painter, rect, pressed ? BUTTON_ELEVATION / 2 : BUTTON_ELEVATION);
    }
    painter->fillRect(rect, face);
    painter->fillRect(QRect(rect.topLeft(), QSize(BUTTON_EDGE, rect.height())), edge);

    if ((button.state & QStyle::State_HasFocus) && (button.state & QStyle::State_KeyboardFocusChange)) {
        painter->save();
        painter->setPen(QPen(WHITE, 2));
        painter->drawRect(rect.adjusted(3, 3, -3, -3));
        painter->restore();
    }
}

void drawField(const QRect& rect, bool focused, QPainter* painter) {
    const int line = focused ? 2 : 1;
    painter->fillRect(rect, FIELD_GRAY);
    painter->fillRect(rect.adjusted(0, rect.height() - line, 0, 0), focused ? LIGHT_GREEN : LINE_GRAY);
}

// Cards without a title have no title bar.
int titleHeight(const QStyleOptionGroupBox& box) {
    const bool hasTitle = !box.text.isEmpty() || (box.subControls & QStyle::SC_GroupBoxCheckBox);
    return hasTitle ? box.fontMetrics.height() + 2 * TITLE_PADDING : 0;
}

bool isFlat(const QStyleOptionGroupBox& box) {
    return box.features & QStyleOptionFrame::Flat;
}

// Lists and tables get a shadow as well, unless they have no frame.
bool isFramedView(const QWidget* widget) {
    const auto* view = qobject_cast<const QAbstractItemView*>(widget);
    return view && view->frameShape() == QFrame::StyledPanel;
}

}

RLMMStyle::RLMMStyle() :
    QProxyStyle(QStyleFactory::create("Fusion"))
{
}

QPalette RLMMStyle::standardPalette() const {
    QPalette palette(WHITE, BUTTON_GRAY, LINE_GRAY, BLACK, FIELD_GRAY, WHITE, WHITE, CARD_GRAY, WINDOW_GRAY);
    palette.setColor(QPalette::AlternateBase, FIELD_GRAY);
    palette.setColor(QPalette::PlaceholderText, QColor("#B0B0B0"));
    palette.setColor(QPalette::Highlight, GREEN);
    palette.setColor(QPalette::HighlightedText, WHITE);
    palette.setColor(QPalette::Link, LIGHT_GREEN);
    palette.setColor(QPalette::LinkVisited, LIGHT_GREEN);
    palette.setColor(QPalette::ToolTipBase, BLACK);
    palette.setColor(QPalette::ToolTipText, WHITE);
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
    palette.setColor(QPalette::Accent, GREEN);
#endif
    for (QPalette::ColorRole role : { QPalette::WindowText, QPalette::Text, QPalette::ButtonText }) {
        palette.setColor(QPalette::Disabled, role, LINE_GRAY);
    }
    palette.setColor(QPalette::Disabled, QPalette::Highlight, BUTTON_GRAY);
    return palette;
}

// ---------- painting ----------

void RLMMStyle::drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const {
    switch (element) {
    case PE_PanelLineEdit:
        if (widget && qobject_cast<const QComboBox*>(widget->parentWidget())) {
            return;    // The combo box has painted the field already
        }
        // Those inside of other widgets, such as spin boxes, have no frame
        if (const auto* frame = qstyleoption_cast<const QStyleOptionFrame*>(option); frame && frame->lineWidth > 0) {
            drawField(option->rect, option->state & State_HasFocus, painter);
            return;
        }
        break;

    case PE_FrameTabWidget:
        // The bar behind the tabs, over the whole width. Tabs in other places look like in Fusion.
        if (widget && option->rect.top() > 0) {
            const QRect bar(0, 0, widget->width(), option->rect.top());
            painter->fillRect(option->rect, option->palette.window());
            drawShadow(painter, bar, CARD_ELEVATION);
            painter->fillRect(bar, BLACK);
            return;
        }
        break;

    case PE_FrameTabBarBase:
        return;

    default:
        break;
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

void RLMMStyle::drawControl(ControlElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const {
    switch (element) {
    case CE_PushButton:
        if (const auto* button = qstyleoption_cast<const QStyleOptionButton*>(option);
            button && !(button->features & QStyleOptionButton::Flat)) {
            drawButton(*button, painter);
            QStyleOptionButton label = *button;
            label.rect = subElementRect(SE_PushButtonContents, button, widget);
            proxy()->drawControl(CE_PushButtonLabel, &label, painter, widget);
            return;
        }
        break;

    case CE_ProgressBarGroove:
        painter->fillRect(option->rect, DARK_GREEN);
        return;

    case CE_ProgressBarContents:
        if (const auto* bar = qstyleoption_cast<const QStyleOptionProgressBar*>(option);
            bar && bar->maximum > bar->minimum && (bar->state & State_Horizontal)) {
            const double part = double(qMax(bar->progress, bar->minimum) - bar->minimum) / (double(bar->maximum) - bar->minimum);
            QRect filled = bar->rect;
            filled.setWidth(int(bar->rect.width() * part));
            const bool leftToRight = (bar->direction == Qt::LeftToRight) != bar->invertedAppearance;
            if (!leftToRight) {
                filled.moveRight(bar->rect.right());
            }
            painter->fillRect(filled, GREEN);
            return;
        }
        break;

    case CE_ProgressBarLabel:
        if (const auto* bar = qstyleoption_cast<const QStyleOptionProgressBar*>(option); bar && (bar->state & State_Horizontal)) {
            painter->save();
            painter->setPen(WHITE);
            painter->drawText(bar->rect, Qt::AlignCenter, bar->text);
            painter->restore();
            return;
        }
        break;

    case CE_TabBarTabShape:
        if (option->state & State_Selected) {
            painter->fillRect(option->rect, GREEN);
        }
        else {
            painter->fillRect(option->rect, option->state & State_MouseOver ? FIELD_GRAY : BLACK);
        }
        return;

    case CE_TabBarTabLabel:
        if (const auto* tab = qstyleoption_cast<const QStyleOptionTab*>(option)) {
            QStyleOptionTab label = *tab;
            const QColor color = tab->state & State_Enabled ? WHITE : LINE_GRAY;
            label.palette.setColor(QPalette::WindowText, color);
            label.palette.setColor(QPalette::ButtonText, color);
            QProxyStyle::drawControl(element, &label, painter, widget);
            return;
        }
        break;

    case CE_HeaderSection:
    case CE_HeaderEmptyArea:
        painter->fillRect(option->rect, BLACK);
        return;

    case CE_HeaderLabel:
        if (const auto* header = qstyleoption_cast<const QStyleOptionHeader*>(option)) {
            QStyleOptionHeaderV2 label;
            if (const auto* v2 = qstyleoption_cast<const QStyleOptionHeaderV2*>(option)) {
                label = *v2;
            }
            else {
                static_cast<QStyleOptionHeader&>(label) = *header;
            }
            label.palette.setColor(QPalette::ButtonText, WHITE);
            QProxyStyle::drawControl(element, &label, painter, widget);
            return;
        }
        break;

    case CE_ShapedFrame:
        if (isFramedView(widget)) {
            const QRect rect = option->rect.marginsRemoved(shadowMargins(CARD_ELEVATION));
            drawShadow(painter, rect, CARD_ELEVATION);
            painter->fillRect(rect, option->palette.base());
            return;
        }
        break;

    default:
        break;
    }
    QProxyStyle::drawControl(element, option, painter, widget);
}

void RLMMStyle::drawComplexControl(ComplexControl control, const QStyleOptionComplex* option, QPainter* painter, const QWidget* widget) const {
    if (control == CC_ComboBox) {
        const bool enabled = option->state & State_Enabled;
        const QRect arrow = subControlRect(control, option, SC_ComboBoxArrow, widget);
        drawField(option->rect, enabled && (option->state & State_HasFocus), painter);
        painter->fillRect(arrow, enabled ? BLACK : DISABLED_GRAY);

        QStyleOption indicator = *option;
        indicator.rect = arrow.adjusted(6, 6, -6, -6);
        indicator.palette.setColor(QPalette::ButtonText, WHITE);
        indicator.palette.setColor(QPalette::WindowText, WHITE);
        proxy()->drawPrimitive(PE_IndicatorArrowDown, &indicator, painter, widget);
        return;
    }

    const auto* box = qstyleoption_cast<const QStyleOptionGroupBox*>(option);
    if (control != CC_GroupBox || !box || isFlat(*box)) {
        QProxyStyle::drawComplexControl(control, option, painter, widget);
        return;
    }

    const QRect card = box->rect.marginsRemoved(shadowMargins(CARD_ELEVATION));
    drawShadow(painter, card, CARD_ELEVATION);
    painter->fillRect(card, CARD_GRAY);
    painter->fillRect(QRect(card.topLeft(), QSize(card.width(), titleHeight(*box))), BLACK);

    painter->save();
    painter->setPen(box->state & State_Enabled ? WHITE : LINE_GRAY);
    painter->drawText(subControlRect(CC_GroupBox, box, SC_GroupBoxLabel, widget),
        Qt::AlignVCenter | Qt::AlignLeft | Qt::TextShowMnemonic, box->text);
    painter->restore();

    if (box->subControls & SC_GroupBoxCheckBox) {
        QStyleOptionButton check;
        check.QStyleOption::operator=(*box);
        check.rect = subControlRect(CC_GroupBox, box, SC_GroupBoxCheckBox, widget);
        proxy()->drawPrimitive(PE_IndicatorCheckBox, &check, painter, widget);
    }
}

// ---------- layout ----------

QRect RLMMStyle::subElementRect(SubElement element, const QStyleOption* option, const QWidget* widget) const {
    switch (element) {
    case SE_PushButtonContents:
        return option->rect.marginsRemoved(shadowMargins(BUTTON_ELEVATION)).adjusted(BUTTON_EDGE, 0, 0, 0);
    case SE_LineEditContents:
        return QProxyStyle::subElementRect(element, option, widget).adjusted(FIELD_PADDING, 0, -FIELD_PADDING, 0);
    case SE_ShapedFrameContents:
        if (isFramedView(widget)) {
            return option->rect.marginsRemoved(shadowMargins(CARD_ELEVATION));
        }
        break;
    default:
        break;
    }
    return QProxyStyle::subElementRect(element, option, widget);
}

QRect RLMMStyle::subControlRect(ComplexControl control, const QStyleOptionComplex* option, SubControl subControl, const QWidget* widget) const {
    if (control == CC_ComboBox && (subControl == SC_ComboBoxArrow || subControl == SC_ComboBoxEditField)) {
        const QRect& rect = option->rect;
        const QRect arrow(rect.right() - rect.height() + 1, rect.top(), rect.height(), rect.height());
        const QRect field(rect.left() + FIELD_PADDING, rect.top(), rect.width() - arrow.width() - FIELD_PADDING, rect.height());
        return visualRect(option->direction, rect, subControl == SC_ComboBoxArrow ? arrow : field);
    }

    const auto* box = qstyleoption_cast<const QStyleOptionGroupBox*>(option);
    if (control != CC_GroupBox || !box || isFlat(*box)) {
        return QProxyStyle::subControlRect(control, option, subControl, widget);
    }

    const QRect card = box->rect.marginsRemoved(shadowMargins(CARD_ELEVATION));
    const QRect title(card.left() + 2 * TITLE_PADDING, card.top(), card.width() - 4 * TITLE_PADDING, titleHeight(*box));
    const int checkSize = box->subControls & SC_GroupBoxCheckBox ? proxy()->pixelMetric(PM_IndicatorWidth, box, widget) : 0;

    switch (subControl) {
    case SC_GroupBoxFrame:
        return card;
    case SC_GroupBoxContents:
        return card.adjusted(0, title.height(), 0, 0);
    case SC_GroupBoxCheckBox:
        return QRect(title.left(), title.center().y() - checkSize / 2, checkSize, checkSize);
    case SC_GroupBoxLabel:
        return title.adjusted(checkSize > 0 ? checkSize + TITLE_PADDING : 0, 0, 0, 0);
    default:
        return QProxyStyle::subControlRect(control, option, subControl, widget);
    }
}

QSize RLMMStyle::sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size, const QWidget* widget) const {
    switch (type) {
    case CT_PushButton:
        return size + QSize(BUTTON_EDGE + 2 * BUTTON_PADDING, BUTTON_PADDING) + shadowSize(BUTTON_ELEVATION);
    case CT_LineEdit:
        return QProxyStyle::sizeFromContents(type, option, size, widget) + QSize(2 * FIELD_PADDING, FIELD_PADDING);
    case CT_ComboBox:
        return QProxyStyle::sizeFromContents(type, option, size, widget) + QSize(3 * FIELD_PADDING, FIELD_PADDING);
    case CT_GroupBox:
        return size + QSize(4 * TITLE_PADDING, 0) + shadowSize(CARD_ELEVATION);
    default:
        return QProxyStyle::sizeFromContents(type, option, size, widget);
    }
}

int RLMMStyle::pixelMetric(PixelMetric metric, const QStyleOption* option, const QWidget* widget) const {
    switch (metric) {
    case PM_TabBarTabHSpace:
        return 32;
    case PM_TabBarTabVSpace:
        return 18;
    case PM_TabBarTabOverlap:
    case PM_TabBarBaseOverlap:
    case PM_TabBarTabShiftHorizontal:
    case PM_TabBarTabShiftVertical:
    case PM_ButtonShiftHorizontal:
    case PM_ButtonShiftVertical:
        return 0;
    case PM_HeaderMargin:
        return 6;
    case PM_DefaultFrameWidth:
        if (isFramedView(widget)) {
            return shadowMargins(CARD_ELEVATION).bottom();
        }
        break;
    default:
        break;
    }
    return QProxyStyle::pixelMetric(metric, option, widget);
}
