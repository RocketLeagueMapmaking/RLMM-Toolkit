#include "RLMMHomeTab.hpp"

#include <QVBoxLayout>

namespace {

struct HomeLink {
    const char* title;
    const char* url;          // Shown as plain text while this is empty
    const char* description;
};

// TODO: replace the placeholders
const HomeLink HOME_LINKS[] = {
    { "Placeholder link 1", "", "Placeholder description" },
    { "Placeholder link 2", "", "Placeholder description" },
    { "Placeholder link 3", "", "Placeholder description" },
    { "Placeholder link 4", "", "Placeholder description" },
};

QString linkHtml(const HomeLink& link) {
    const QString title = QString(link.title).toHtmlEscaped();
    const QString url = QString(link.url).toHtmlEscaped();
    const QString heading = url.isEmpty() ? title : QString("<a href=\"%1\">%2</a>").arg(url, title);
    return QString("<b>%1</b><br>%2").arg(heading, QString(link.description).toHtmlEscaped());
}

}

RLMMHomeTab::RLMMHomeTab(QWidget* parent) :
    QWidget(parent),
    mLabel("Welcome to RLMMToolkit", this)
{
    QFont font = mLabel.font();
    font.setPointSize(font.pointSize() * 2);
    mLabel.setFont(font);

    auto* layout = new QVBoxLayout(this);
    layout->setSpacing(12);
    layout->addWidget(&mLabel);

    for (const HomeLink& link : HOME_LINKS) {
        auto* label = new QLabel(linkHtml(link), this);
        label->setTextFormat(Qt::RichText);
        label->setOpenExternalLinks(true);
        label->setWordWrap(true);
        layout->addWidget(label);
    }

    layout->addStretch();
}

QString RLMMHomeTab::name() const {
    return "Home";
}
