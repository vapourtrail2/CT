#include "RawImportDialog.h"

#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>

RawImportDialog::RawImportDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("打开"));
    setModal(true);
    buildUi();
    connectButtons();
    resetForOpen();
    resize(400, 350);
}

void RawImportDialog::buildUi()
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(14, 14, 14, 14);
    layout->setSpacing(12);

    pages_ = new QStackedWidget(this);
    pages_->addWidget(buildFilePage());
    pages_->addWidget(buildGeometryPage());
    layout->addWidget(pages_, 1);

    status_ = new QLabel(this);
    status_->setTextFormat(Qt::PlainText);
    status_->setWordWrap(true);
    layout->addWidget(status_);

    auto* buttons = new QHBoxLayout;
    buttons->setSpacing(8);
    buttons->addStretch();
    back_ = new QPushButton(QStringLiteral("上一步"), this);
    next_ = new QPushButton(QStringLiteral("下一步"), this);
    load_ = new QPushButton(QStringLiteral("加载"), this);
    buttons->addWidget(back_);
    buttons->addWidget(next_);
    buttons->addWidget(load_);
    layout->addLayout(buttons);
}

QWidget* RawImportDialog::buildFilePage()
{
    auto* page = new QWidget(pages_);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);
    auto* intro = new QLabel(QStringLiteral("请选择 RAW 文件，然后点击“下一步”。"), page);
    intro->setWordWrap(true);
    layout->addWidget(intro);

    auto* row = new QHBoxLayout;
    row->setSpacing(8);
    row->addWidget(new QLabel(QStringLiteral("文件:"), page));
    pathEdit_ = new QLineEdit(page);
    pathEdit_->setPlaceholderText(QStringLiteral("选择或输入 RAW 文件"));
    pathEdit_->setText(QStringLiteral("C:/data/600x1800x600.raw"));
    row->addWidget(pathEdit_, 1);
    browse_ = new QPushButton(QStringLiteral("浏览..."), page);
    row->addWidget(browse_);
    layout->addLayout(row);
    layout->addStretch();
    return page;
}

QWidget* RawImportDialog::buildGeometryPage()
{
    auto* page = new QWidget(pages_);
    auto* form = new QFormLayout(page);
    form->setContentsMargins(0, 0, 0, 0);
    form->setSpacing(8);

    const QString axes = QStringLiteral("XYZ");
    const std::array<int, 3> defaults{ 600, 1800, 600 };
    for (int i = 0; i < 3; ++i) {
        auto* box = new QDoubleSpinBox(page);
        box->setDecimals(0);
        box->setRange(1, 10000);
        box->setSingleStep(1);
        box->setValue(defaults[i]);
        dims_[i] = box;
        form->addRow(QStringLiteral("尺寸%1:").arg(axes.at(i)), box);
    }
    for (int i = 0; i < 3; ++i) {
        auto* box = new QDoubleSpinBox(page);
        box->setDecimals(4);
        box->setRange(0.01, 100.0);
        box->setSingleStep(0.1);
        box->setSuffix(QStringLiteral("mm"));
        box->setValue(1.0);
        spacing_[i] = box;
        form->addRow(QStringLiteral("体素间距%1:").arg(axes.at(i)), box);
    }
    for (int i = 0; i < 3; ++i) {
        auto* box = new QDoubleSpinBox(page);
        box->setDecimals(2);
        box->setRange(-10000.0, 10000.0);
        box->setSingleStep(0.1);
        box->setValue(0.0);
        origin_[i] = box;
        form->addRow(QStringLiteral("原点%1:").arg(axes.at(i)), box);
    }
    return page;
}

void RawImportDialog::connectButtons()
{
    connect(browse_, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getOpenFileName(
            this, QStringLiteral("选择数据文件"), QString(),
            QStringLiteral("Raw Data (*.raw);;All Files (*.*)"));
        if (!path.isEmpty()) pathEdit_->setText(path);
        });
    connect(next_, &QPushButton::clicked, this, &RawImportDialog::showGeometryPage);
    connect(back_, &QPushButton::clicked, this, &RawImportDialog::showFilePage);
    connect(load_, &QPushButton::clicked, this, &RawImportDialog::submit);
}

void RawImportDialog::resetForOpen()
{
    back_->setEnabled(true);
    load_->setEnabled(true);
    showFilePage();
    setStatus(QStringLiteral("尚未加载数据"));
}

void RawImportDialog::showFilePage()
{
    pages_->setCurrentIndex(0);
    back_->hide();
    load_->hide();
    next_->show();
    next_->setDefault(true);
    pathEdit_->setFocus();
    setStatus(QStringLiteral("请选择 RAW 文件"));
}

void RawImportDialog::showGeometryPage()
{
    if (pathEdit_->text().trimmed().isEmpty()) {
        setStatus(QStringLiteral("路径为空，请选择文件。"), true);
        return;
    }
    pages_->setCurrentIndex(1);
    next_->hide();
    back_->show();
    load_->show();
    load_->setDefault(true);
    dims_[0]->setFocus();
    setStatus(QStringLiteral("请填写尺寸、体素间距和原点"));
}

void RawImportDialog::submit()
{
    if (pages_->currentIndex() != 1 || !load_->isEnabled()) return;

    const QString path = pathEdit_->text().trimmed();
    std::array<int, 3> dims{};
    std::array<float, 3> spacing{};
    std::array<float, 3> origin{};
    for (int i = 0; i < 3; ++i) {
        dims[i] = static_cast<int>(dims_[i]->value());
        spacing[i] = static_cast<float>(spacing_[i]->value());
        origin[i] = static_cast<float>(origin_[i]->value());
    }

    back_->setEnabled(false);
    load_->setEnabled(false);
    setStatus(QStringLiteral("正在加载..."));
    emit openRequested(path, dims, spacing, origin);
}

void RawImportDialog::notifyFail(const QString& reason)
{
    back_->setEnabled(true);
    load_->setEnabled(true);
    setStatus(reason.isEmpty() ? QStringLiteral("加载失败") : reason, true);
}

void RawImportDialog::setStatus(const QString& text, bool error)
{
    status_->setText(text);
    status_->setToolTip(text);
    status_->setStyleSheet(error ? QStringLiteral("color:#ff6464;"): QStringLiteral("color:#d0d0d0;"));
}