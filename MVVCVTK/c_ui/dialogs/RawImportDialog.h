#pragma once

#include <QDialog>
#include <QString>
#include <array>

//只保存其他控件的指针，所以用前置声明
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QStackedWidget;

class RawImportDialog final : public QDialog
{
    Q_OBJECT

public:
    explicit RawImportDialog(QWidget* parent = nullptr);
    void resetForOpen();
    void notifyFail(const QString& reason);

signals:
    void openRequested(const QString& path,
        const std::array<int, 3>& dims,
        const std::array<float, 3>& spacing,
        const std::array<float, 3>& origin);

private:
    void buildUi();
    QWidget* buildFilePage();
    QWidget* buildGeometryPage();
    void connectButtons();
    void showFilePage();
    void showGeometryPage();
    void submit();
    void setStatus(const QString& text, bool error = false);

    QStackedWidget* pages_ = nullptr;
    QLineEdit* pathEdit_ = nullptr;
    QPushButton* browse_ = nullptr;
    QPushButton* back_ = nullptr;
    QPushButton* next_ = nullptr;
    QPushButton* load_ = nullptr;
    QLabel* status_ = nullptr;
    std::array<QDoubleSpinBox*, 3> dims_{};
    std::array<QDoubleSpinBox*, 3> spacing_{};
    std::array<QDoubleSpinBox*, 3> origin_{};
};