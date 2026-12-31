#pragma once

#include <QMainWindow>
#include <QPointer>
#include <QString>

#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <vector>

#include "c_ui/context/AppContext.h"
#include "c_ui/menu/MainWindowActions.h"
#include "MVVCVTK/SPI/Host/TrustedDataPort.h"

class QCloseEvent;
class QDockWidget;
class QProgressDialog;
class QThread;
class GapAnalysisDialog;
class RawImportDialog;
class UIReconstruct3D;
class WorkspacePage;
namespace measure { class MeasurementToolPanel; }

class CTViewer : public QMainWindow
{
    Q_OBJECT

public:
    explicit CTViewer(QWidget* parent = nullptr);
    ~CTViewer();

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    void buildTheTop();
    void buildWorkspacePage();

    void wireConnect();
    void connectActions();
    void connectAppSignals();
    void connectSceneTreeSignals();
    void connectRenderPanelSignals();
    void refreshUiState();

    void showRawImportDialog();
    void hasBeenOpen(const QString& path,
        const std::array<int, 3>& dims,
        const std::array<float, 3>& spacing,
        const std::array<float, 3>& origin);
    void handleSessionChanged(SessionManager::State state);
    void handleLoadFinished(bool issucc, QString message);
    void setOpenProgressDialog(const QString& text, const QString& title);
    void setCloseProgressDialog();

    void openCtReconUi();
    void openCtReconUi2();
    void showSaveSliceStackDialog();
    void showSaveTransformedDataDialog();
    void showMeasureToolsDialog();
    void showGapAnalysisDialog();

    void set3DMode(HostRenderMode mode, HostVisibilityParams visibility);
    void setvolumeQuality(HostVolumeQuality quality);
    void setVisibility(HostVisibilityParams visibility);
    void setIsoValue(double isoValue);
    void setOpacityValue(double opValue);

    void startBoxCrop();
    void startPlaneCrop();
    void updateCropTree();
    void handleCropBuildFinished(bool isSuccess, QString message);
    class VolumeActivation;
    void activateVolume(int volumeId);
    void updateSceneTree();
    void saveActiveVolumeViewState();
    void restoreActiveVolumeViewState();
    void bindMeasurements();
    void closeMeasurementTools();

private:
    AppContext context_;
    MainWindowActions actions_;
    QPointer<WorkspacePage> workspacePage_;
    QPointer<RawImportDialog> rawImportDialog_;
    QPointer<QProgressDialog> ProgressDialog_;
    QPointer<GapAnalysisDialog> gapAnalysisDialog_;
    UIReconstruct3D* uiRecon3d_ = nullptr;

    //需修改
    int originVolumeId_ = 0;
    int latestCroppedVolumeId_ = 0;
    int cropSourceVolumeId_ = 0;
    bool hostInitialized_ = false;
    bool volumeActivationBusy_ = false;
    bool rawImportPending_ = false;
    bool isClosing_ = false;
    bool renderModePending_ = false;
    std::uint64_t renderModeRequestId_ = 0;
    std::vector<QPointer<QThread>> copyThreads_;

    QDockWidget* measurementDock_ = nullptr;
    measure::MeasurementToolPanel* measurementPanel_ = nullptr;
    std::map<int, std::uint64_t> measurementSubscriptions_;
    std::array<std::optional<HostWindowLevelParams>, 3> cropWindowLevels_{};
};