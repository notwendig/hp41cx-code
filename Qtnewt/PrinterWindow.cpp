/**
 * @file
 * @brief Druckerfenster, Papieransicht und PNG-Export.
 * @ingroup gui
 */
#include "PrinterWindow.h"
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QPaintEvent>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QVBoxLayout>
#include <algorithm>

/**
 * @brief Papieransicht mit zweifacher Rastervergrößerung und zwölf Rasterzeilen Vorschub.
 * @ingroup gui
 * Zeichnet nur die vom Paint-Ereignis betroffenen Druckzeilen. Der umgebende
 * PrinterWindow-Dialog begrenzt den Spool; alle Zugriffe erfolgen im GUI-Thread.
 */
class PrinterPaper : public QWidget
{
  public:
	explicit PrinterPaper(QWidget *parent) : QWidget(parent)
	{
		resizePaper();
	}
	QList<QByteArray> lines_;
	void resizePaper()
	{
		setFixedSize(384, std::max(480, int(lines_.size()) * 24 + 48));
		update();
	}
	void paintEvent(QPaintEvent *event) override
	{
		QPainter painter(this);
		painter.fillRect(event->rect(), QColor("#fffdf4"));
		painter.setPen(Qt::NoPen);
		painter.setBrush(QColor("#202020"));
		int first = std::max(0, (event->rect().top() - 24) / 24),
			last = std::min(int(lines_.size()), event->rect().bottom() / 24 + 1);
		for(int line = first; line < last; ++line)
			for(int x = 0; x < 168; ++x)
				for(int y = 0; y < 7; ++y)
					if(uint8_t(lines_[line][x]) & (1 << y))
						painter.drawRect(24 + x * 2, 24 + line * 24 + y * 2, 2, 2);
	}
};

PrinterWindow::PrinterWindow(QWidget *parent) : QDialog(parent)
{
	setWindowTitle("HP-41CX – HP 82143A Printer");
	setObjectName("printerWindow");
	resize(440, 600);
	auto *layout = new QVBoxLayout(this);
	auto *controls = new QHBoxLayout;
	controls->addWidget(new QLabel("Modus:", this));
	auto *mode = new QComboBox(this);
	mode->setObjectName("printerMode");
	mode->addItems({"MAN", "NORM", "TRACE"});
	controls->addWidget(mode);
	connect(mode, &QComboBox::currentIndexChanged, this, [this](int index) { emit sig_mode(index); });
	for(bool advance : {false, true})
	{
		auto *button = new QPushButton(advance ? "Papiervorschub" : "PRINT", this);
		button->setObjectName(advance ? "printerAdvance" : "printerPrint");
		controls->addWidget(button);
		connect(button, &QPushButton::pressed, this, [this, advance] { emit sig_key(advance, true); });
		connect(button, &QPushButton::released, this, [this, advance] { emit sig_key(advance, false); });
	}
	layout->addLayout(controls);
	scroll_ = new QScrollArea(this);
	scroll_->setAlignment(Qt::AlignHCenter);
	paper_ = new PrinterPaper(scroll_);
	scroll_->setWidget(paper_);
	layout->addWidget(scroll_);
	auto *hint = new QLabel("Ausgabe mit PRX, PRA oder PRP am HP-41CX.", this);
	hint->setWordWrap(true);
	layout->addWidget(hint);
	auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
	auto *save = buttons->addButton("Als PNG speichern…", QDialogButtonBox::ActionRole);
	save->setObjectName("printerSave");
	auto *clear = buttons->addButton("Papier leeren", QDialogButtonBox::ActionRole);
	clear->setObjectName("printerClear");
	connect(clear, &QPushButton::clicked, this,
			[this]
			{
				paper_->lines_.clear();
				paper_->resizePaper();
			});
	connect(save, &QPushButton::clicked, this,
			[this]
			{
				QString file = QFileDialog::getSaveFileName(this, "Druckausgabe speichern", {}, "PNG-Bild (*.png)");
				if(file.isEmpty())
					return;
				if(!file.endsWith(".png", Qt::CaseInsensitive))
					file += ".png";
				if(!paperImage().save(file, "PNG"))
					QMessageBox::warning(this, "Druckausgabe", "Die Datei konnte nicht gespeichert werden.");
			});
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::hide);
	layout->addWidget(buttons);
}

void PrinterWindow::appendLine(const QByteArray &columns)
{
	if(columns.size() != 168)
		return;
	if(paper_->lines_.size() >= 10000)
		paper_->lines_.remove(0, 1000);
	paper_->lines_.append(columns);
	paper_->resizePaper();
	scroll_->verticalScrollBar()->setValue(scroll_->verticalScrollBar()->maximum());
}

QImage PrinterWindow::paperImage() const
{
	QImage image(168, std::max(12, int(paper_->lines_.size()) * 12), QImage::Format_Mono);
	image.setColor(0, qRgb(255, 255, 255));
	image.setColor(1, qRgb(0, 0, 0));
	image.fill(0);
	for(qsizetype line = 0; line < paper_->lines_.size(); ++line)
		for(int x = 0; x < 168; ++x)
			for(int y = 0; y < 7; ++y)
				if(uint8_t(paper_->lines_[line][x]) & (1 << y))
					image.setPixel(x, int(line) * 12 + y, 1);
	return image;
}
