#pragma once
#include <QDialog>
#include <QImage>

class PrinterPaper;
class QScrollArea;
class PrinterWindow : public QDialog
{
	Q_OBJECT
  public:
	explicit PrinterWindow(QWidget *parent = nullptr);
	void appendLine(const QByteArray &columns);
	QImage paperImage() const;
  signals:
	void sig_mode(unsigned mode);
	void sig_key(bool advance, bool pressed);

  private:
	PrinterPaper *paper_;
	QScrollArea *scroll_;
};
