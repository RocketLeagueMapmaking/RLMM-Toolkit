#include "RLMMHomeTab.h"

#include <QVBoxLayout>

RLMMHomeTab::RLMMHomeTab(QWidget* parent) :
	QWidget(parent),
	mLabel("Welcome to RLMMToolkit", this)
{
	auto* layout = new QVBoxLayout(this);
	layout->addWidget(&mLabel);
	setLayout(layout);
}

QString RLMMHomeTab::name() const {
	return "Home";
}
