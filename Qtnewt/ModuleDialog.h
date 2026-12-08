#pragma once
#include "ModuleConfiguration.h"
#include <QDialog>

class QLineEdit;
class QLabel;
class QPushButton;
class ModuleDialog : public QDialog
{
	Q_OBJECT
public:
	explicit ModuleDialog(QWidget *parent=nullptr);
private:
	std::array<QLineEdit*,4> files_;
	std::array<QLabel*,4> summaries_;
	QLabel *status_;
	QPushButton *save_;
	NEWT::ModuleFiles files() const;
	void refresh();
	void save();
};
