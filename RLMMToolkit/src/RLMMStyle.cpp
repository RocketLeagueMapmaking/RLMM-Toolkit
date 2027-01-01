#include "RLMMStyle.hpp"

#include <QAbstractItemView>
#include <QApplication>
#include <QComboBox>
#include <QFontDatabase>
#include <QLabel>
#include <QPainter>
#include <QPalette>
#include <QStyleFactory>
#include <QStyleOption>
#include <QTabBar>
#include <QtMath>

#include "filepaths.hpp"
#include "icons.hpp"
#include "settings.hpp"

// What differs between the light and the dark theme
struct RLMMTheme {
    // From the back to the front
    QColor window;
    QColor card;
    QColor field;
    QColor button;
    QColor buttonEdge;
    QColor header;          // Titles of cards, and of the columns of tables
    QColor headerText;

    QColor disabled;
    QColor disabledText;
    QColor text;
    QColor placeholder;
    QColor line;            // Below text fields
    QColor accent;          // Links, the line of the current text field, and the edge of selected rows
    int shadow;             // Opacity, up to 255
};

namespace {

const QColor GREEN("#106009");           // The two greens of the logo
const QColor DARK_GREEN("#062604");
const QColor YELLOW("#FBC02D");
const QColor DARK_YELLOW("#8A6100");
const QColor TAB_EDGE("#0B4406");        // In between, to stand out from black and from the current tab
const QColor BLACK("#000000");           // Tabs are black in both themes
const QColor DARK_GRAY("#3C3C3C");
const QColor MEDIUM_GRAY("#8A8A8A");
const QColor WHITE("#FFFFFF");

const RLMMTheme DARK_THEME = {
    QColor("#202020"), QColor("#2D2D2D"), QColor("#3C3C3C"), QColor("#505050"), QColor("#000000"),
    QColor("#000000"), QColor("#FFFFFF"),
    QColor("#383838"), QColor("#8A8A8A"), QColor("#FFFFFF"), QColor("#B0B0B0"), QColor("#8A8A8A"), QColor("#4CAF50"),
    160
};
const RLMMTheme LIGHT_THEME = {
    QColor("#DCDCDC"), QColor("#FFFFFF"), QColor("#EEEEEE"), QColor("#DCDCDC"), QColor("#424242"),
    QColor("#DCDCDC"), QColor("#000000"),
    QColor("#E4E4E4"), QColor("#757575"), QColor("#000000"), QColor("#616161"), QColor("#000000"), QColor("#106009"),
    100
};

const double CARD_ELEVATION = 1.5;
const double BUTTON_ELEVATION = 1;
const int BUTTON_EDGE = 6;               // Width of the darker tone on the left
const int BUTTON_PADDING = 14;
const int BUTTON_ICON_SPACING = 7;
const int TAB_ICON_SIZE = 24;            // Of tabs without text
const int SELECTION_EDGE = 4;
const int TITLE_PADDING = 7;
const double TITLE_SCALE = 1.3;          // Compared to the font of the text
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
void drawShadow(QPainter* painter, const RLMMTheme& theme, const QRectF& rect, double elevation) {
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(Qt::NoPen);

    const int layers = qCeil(6 * elevation);
    painter->setBrush(QColor(0, 0, 0, theme.shadow / layers));
    for (int i = 1; i <= layers; ++i) {
        const double size = 0.5 * i - elevation;
        const double radius = qMax(size, 0.0);
        painter->drawRoundedRect(rect.adjusted(-size, -size, size, size).translated(0, elevation), radius, radius);
    }
    painter->restore();
}

// The color with the brush on top of it, which can be transparent
QColor blend(const QColor& color, const QBrush& brush) {
    if (brush.style() == Qt::NoBrush) {
        return color;
    }
    const QColor top = brush.color();
    const double opacity = top.alphaF();
    const auto mix = [opacity](int from, int to) { return qRound(from + (to - from) * opacity); };
    return QColor(mix(color.red(), top.red()), mix(color.green(), top.green()), mix(color.blue(), top.blue()));
}

// Of a tab that is not open, from PluginManager::setTabBackground()
QBrush tabBackground(const QStyleOption* option, const QWidget* widget) {
    const auto* tab = qstyleoption_cast<const QStyleOptionTab*>(option);
    const auto* tabs = qobject_cast<const QTabBar*>(widget);
    return tab && tabs ? tabs->tabData(tab->tabIndex).value<QBrush>() : QBrush();
}

bool isWaiting(const QWidget* widget) {
    return widget && widget->property(PROPERTY_WAITING).toBool();
}

void drawButton(const QStyleOptionButton& button, const RLMMTheme& theme, QPainter* painter, const QWidget* widget) {
    const bool enabled = button.state & QStyle::State_Enabled;
    const bool pressed = button.state & (QStyle::State_Sunken | QStyle::State_On);
    const bool hovered = button.state & QStyle::State_MouseOver;
    const bool main = button.features & QStyleOptionButton::DefaultButton;

    QColor face = main ? GREEN : theme.button;
    QColor edge = main ? DARK_GREEN : theme.buttonEdge;
    if (isWaiting(widget)) {
        face = YELLOW;
        edge = DARK_YELLOW;
    }
    if (!enabled) {
        face = theme.disabled;
        edge = theme.window;
    }
    else if (pressed) {
        face = face.darker(130);
    }
    else if (hovered) {
        face = face.lighter(130);
    }

    const QRect rect = button.rect.marginsRemoved(shadowMargins(BUTTON_ELEVATION));
    if (enabled) {
        drawShadow(painter, theme, rect, pressed ? BUTTON_ELEVATION / 2 : BUTTON_ELEVATION);
    }
    painter->fillRect(rect, face);
    painter->fillRect(QRect(rect.topLeft(), QSize(BUTTON_EDGE, rect.height())), edge);

    if ((button.state & QStyle::State_HasFocus) && (button.state & QStyle::State_KeyboardFocusChange)) {
        painter->save();
        painter->setPen(QPen(isWaiting(widget) ? BLACK : main ? WHITE : theme.text, 2));
        painter->drawRect(rect.adjusted(3, 3, -3, -3));
        painter->restore();
    }
}

void drawField(const QRect& rect, bool focused, const RLMMTheme& theme, QPainter* painter) {
    const int line = focused ? 2 : 1;
    painter->fillRect(rect, theme.field);
    painter->fillRect(rect.adjusted(0, rect.height() - line, 0, 0), focused ? theme.accent : theme.line);
}

// The titles of cards are in the font of the splash screen.
QFont titleFont(const QWidget* widget) {
    static const QString family = QFontDatabase::applicationFontFamilies(QFontDatabase::addApplicationFont(PATH_FONT_CONFIG)).value(0);

    QFont font = widget ? widget->font() : QApplication::font();
    if (!family.isEmpty()) {
        font.setFamilies({ family });
    }
    if (font.pointSizeF() > 0) {
        font.setPointSizeF(TITLE_SCALE * font.pointSizeF());
    }
    return font;
}

// Cards without a title have no title bar.
int titleHeight(const QStyleOptionGroupBox& box, const QWidget* widget) {
    const bool hasTitle = !box.text.isEmpty() || (box.subControls & QStyle::SC_GroupBoxCheckBox);
    return hasTitle ? QFontMetrics(titleFont(widget)).height() + 2 * TITLE_PADDING : 0;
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

RLMMStyle::RLMMStyle(const RLMMTheme& theme) :
    QProxyStyle(QStyleFactory::create("Fusion")),
    mTheme(theme)
{
}

bool RLMMStyle::isLight() {
    return toolkitSettings().value(SETTING_LIGHT_THEME, false).toBool();
}

void RLMMStyle::setLight(bool light) {
    toolkitSettings().setValue(SETTING_LIGHT_THEME, light);
    apply();

    // Links get their color when the text is set, so set it again
    for (QWidget* widget : QApplication::allWidgets()) {
        auto* label = qobject_cast<QLabel*>(widget);
        if (label && label->text().contains("<a ")) {
            const QString text = label->text();
            label->clear();
            label->setText(text);
        }
    }
}

void RLMMStyle::apply() {
    auto* style = new RLMMStyle(isLight() ? LIGHT_THEME : DARK_THEME);
    QApplication::setStyle(style);
    QApplication::setPalette(style->standardPalette());
}

QPalette RLMMStyle::standardPalette() const {
    QPalette palette(mTheme.text, mTheme.button, mTheme.button.lighter(130), mTheme.button.darker(200), mTheme.button.darker(130),
        mTheme.text, WHITE, mTheme.card, mTheme.window);
    palette.setColor(QPalette::AlternateBase, mTheme.field);
    palette.setColor(QPalette::PlaceholderText, mTheme.placeholder);
    palette.setColor(QPalette::Highlight, GREEN);
    palette.setColor(QPalette::HighlightedText, WHITE);
    palette.setColor(QPalette::Link, mTheme.accent);
    palette.setColor(QPalette::LinkVisited, mTheme.accent);
    palette.setColor(QPalette::ToolTipBase, BLACK);
    palette.setColor(QPalette::ToolTipText, WHITE);
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
    palette.setColor(QPalette::Accent, GREEN);
#endif
    for (QPalette::ColorRole role : { QPalette::WindowText, QPalette::Text, QPalette::ButtonText }) {
        palette.setColor(QPalette::Disabled, role, mTheme.disabledText);
    }
    palette.setColor(QPalette::Disabled, QPalette::Highlight, MEDIUM_GRAY);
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
            drawField(option->rect, option->state & State_HasFocus, mTheme, painter);
            return;
        }
        break;

    case PE_FrameTabWidget:
        // The bar behind the tabs, over the whole width. Tabs in other places look like in Fusion.
        if (widget && option->rect.top() > 0) {
            const QRect bar(0, 0, widget->width(), option->rect.top());
            painter->fillRect(option->rect, option->palette.window());
            drawShadow(painter, mTheme, bar, CARD_ELEVATION);
            painter->fillRect(bar, BLACK);
            return;
        }
        break;

    case PE_FrameTabBarBase:
    case PE_FrameStatusBarItem:
        return;

    case PE_PanelStatusBar:
        painter->fillRect(option->rect, mTheme.card);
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
            drawButton(*button, mTheme, painter, widget);
            QStyleOptionButton label = *button;
            label.rect = subElementRect(SE_PushButtonContents, button, widget);
            if (isWaiting(widget) && (button->state & State_Enabled)) {
                label.palette.setColor(QPalette::ButtonText, BLACK);
            }
            else if ((button->features & QStyleOptionButton::DefaultButton) && (button->state & State_Enabled)) {
                label.palette.setColor(QPalette::ButtonText, WHITE);
            }
            proxy()->drawControl(CE_PushButtonLabel, &label, painter, widget);
            return;
        }
        break;

    case CE_PushButtonLabel:
        if (const auto* button = qstyleoption_cast<const QStyleOptionButton*>(option); button && !button->icon.isNull()) {
            QStyleOptionButton label = *button;
            const bool enabled = button->state & State_Enabled;
            label.icon = tintedIcon(button->icon, button->palette.color(enabled ? QPalette::Active : QPalette::Disabled, QPalette::ButtonText));
            if (button->text.isEmpty() || (button->features & QStyleOptionButton::HasMenu)) {
                QProxyStyle::drawControl(element, &label, painter, widget);
                return;
            }

            // Fusion puts the text too close to the icon
            const bool underline = proxy()->styleHint(SH_UnderlineShortcut, button, widget);
            const int flags = Qt::AlignVCenter | Qt::AlignLeft | (underline ? Qt::TextShowMnemonic : Qt::TextHideMnemonic);
            const int textWidth = button->fontMetrics.size(Qt::TextShowMnemonic, button->text).width();
            const int iconWidth = button->iconSize.width() + BUTTON_ICON_SPACING;
            const int left = button->rect.left() + qMax(0, (button->rect.width() - iconWidth - textWidth) / 2);

            QRect iconRect(QPoint(left, 0), button->iconSize);
            iconRect.moveCenter(QPoint(iconRect.center().x(), button->rect.center().y()));
            label.icon.paint(painter, visualRect(button->direction, button->rect, iconRect), Qt::AlignCenter,
                enabled ? QIcon::Normal : QIcon::Disabled, button->state & State_On ? QIcon::On : QIcon::Off);

            const QRect textRect(left + iconWidth, button->rect.top(), textWidth, button->rect.height());
            proxy()->drawItemText(painter, visualRect(button->direction, button->rect, textRect), flags,
                button->palette, enabled, button->text, QPalette::ButtonText);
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
            painter->fillRect(option->rect, blend(option->state & State_MouseOver ? DARK_GRAY : BLACK, tabBackground(option, widget)));
        }
        // Like the edge of buttons
        painter->fillRect(QRect(option->rect.topLeft(), QSize(BUTTON_EDGE, option->rect.height())),
            option->state & State_Selected ? WHITE : TAB_EDGE);
        return;

    case CE_TabBarTabLabel:
        if (const auto* tab = qstyleoption_cast<const QStyleOptionTab*>(option)) {
            QStyleOptionTab label = *tab;
            const QColor color = tab->state & State_Enabled ? WHITE : MEDIUM_GRAY;
            label.icon = tintedIcon(tab->icon, color);
            label.rect.adjust(BUTTON_EDGE, 0, 0, 0);
            if (tab->text.isEmpty()) {
                if (tab->state & State_Selected) {
                    label.icon.setIsMask(true);    // Also for icons that have a color of their own
                    label.icon = tintedIcon(label.icon, WHITE);
                }
                label.icon.paint(painter, alignedRect(tab->direction, Qt::AlignCenter, QSize(TAB_ICON_SIZE, TAB_ICON_SIZE), label.rect));
                return;
            }
            label.palette.setColor(QPalette::WindowText, color);
            label.palette.setColor(QPalette::ButtonText, color);
            QProxyStyle::drawControl(element, &label, painter, widget);
            return;
        }
        break;

    case CE_HeaderSection:
    case CE_HeaderEmptyArea:
        painter->fillRect(option->rect, mTheme.header);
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
            label.palette.setColor(QPalette::ButtonText, mTheme.headerText);
            QProxyStyle::drawControl(element, &label, painter, widget);
            return;
        }
        break;

    case CE_ItemViewItem:
        if (const auto* item = qstyleoption_cast<const QStyleOptionViewItem*>(option)) {
            // Links and buttons are still visible on this gray. The edge is what is green about it
            QStyleOptionViewItem copy = *item;
            copy.icon = tintedIcon(item->icon, item->state & State_Enabled ? mTheme.text : mTheme.disabledText);
            copy.palette.setColor(QPalette::Highlight, blend(mTheme.field, item->backgroundBrush));
            copy.palette.setColor(QPalette::HighlightedText, mTheme.text);
            QProxyStyle::drawControl(element, &copy, painter, widget);
            if ((item->state & State_Selected) && item->index.column() == 0) {
                painter->fillRect(QRect(item->rect.topLeft(), QSize(SELECTION_EDGE, item->rect.height())), mTheme.accent);
            }
            return;
        }
        break;

    case CE_MenuItem:
        if (const auto* item = qstyleoption_cast<const QStyleOptionMenuItem*>(option)) {
            QStyleOptionMenuItem copy = *item;
            if (!(item->state & State_Enabled)) {
                copy.icon = tintedIcon(item->icon, mTheme.disabledText);
            }
            else {
                copy.icon = tintedIcon(item->icon, item->state & State_Selected ? WHITE : mTheme.text);
            }
            QProxyStyle::drawControl(element, &copy, painter, widget);
            return;
        }
        break;

    case CE_ToolButtonLabel:
        if (const auto* button = qstyleoption_cast<const QStyleOptionToolButton*>(option)) {
            QStyleOptionToolButton copy = *button;
            copy.icon = tintedIcon(button->icon, button->state & State_Enabled ? mTheme.text : mTheme.disabledText);
            QProxyStyle::drawControl(element, &copy, painter, widget);
            return;
        }
        break;

    case CE_ShapedFrame:
        if (isFramedView(widget)) {
            const QRect rect = option->rect.marginsRemoved(shadowMargins(CARD_ELEVATION));
            drawShadow(painter, mTheme, rect, CARD_ELEVATION);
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
        drawField(option->rect, enabled && (option->state & State_HasFocus), mTheme, painter);
        painter->fillRect(arrow, enabled ? BLACK : MEDIUM_GRAY);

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
    drawShadow(painter, mTheme, card, CARD_ELEVATION);
    painter->fillRect(card, mTheme.card);
    painter->fillRect(QRect(card.topLeft(), QSize(card.width(), titleHeight(*box, widget))), mTheme.header);

    painter->save();
    painter->setFont(titleFont(widget));
    painter->setPen(box->state & State_Enabled ? mTheme.headerText : mTheme.disabledText);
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
    const QRect title(card.left() + 2 * TITLE_PADDING, card.top(), card.width() - 4 * TITLE_PADDING, titleHeight(*box, widget));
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
    case CT_TabBarTab:
        if (const auto* tab = qstyleoption_cast<const QStyleOptionTab*>(option); tab && tab->text.isEmpty()) {
            return { BUTTON_EDGE + TAB_ICON_SIZE + pixelMetric(PM_TabBarTabHSpace, option, widget), size.height() };
        }
        return size + QSize(BUTTON_EDGE, 0);

    case CT_PushButton: {
        const auto* button = qstyleoption_cast<const QStyleOptionButton*>(option);
        const bool hasIcon = button && !button->icon.isNull() && !button->text.isEmpty();
        const int iconSpacing = hasIcon ? BUTTON_ICON_SPACING - 4 : 0;     // The size already has 4 from QPushButton
        return size + QSize(BUTTON_EDGE + 2 * BUTTON_PADDING + iconSpacing, BUTTON_PADDING) + shadowSize(BUTTON_ELEVATION);
    }
    case CT_LineEdit:
        return QProxyStyle::sizeFromContents(type, option, size, widget) + QSize(2 * FIELD_PADDING, FIELD_PADDING);
    case CT_ComboBox:
        return QProxyStyle::sizeFromContents(type, option, size, widget) + QSize(3 * FIELD_PADDING, FIELD_PADDING);
    case CT_GroupBox:
        if (const auto* box = qstyleoption_cast<const QStyleOptionGroupBox*>(option)) {
            const int titleWidth = QFontMetrics(titleFont(widget)).horizontalAdvance(box->text);
            return QSize(qMax(size.width(), titleWidth), size.height()) + QSize(4 * TITLE_PADDING, 0) + shadowSize(CARD_ELEVATION);
        }
        return QProxyStyle::sizeFromContents(type, option, size, widget);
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
    case PM_FocusFrameHMargin:
        return 5;    // Items add 1, so that they line up with the titles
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
