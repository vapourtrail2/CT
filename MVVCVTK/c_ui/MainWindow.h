#pragma once
#include <QMainWindow>
#include <QPointer>
#include <QPoint>
#include <QToolButton>
#include <QLabel>
#include <QStackedWidget>
#include <QTabBar>
#include <QSplitter>
#include <array>
#include <memory>
#include <QDoubleSpinBox>
#include <optional>

#include "c_ui/command/commands.h"
#include "c_ui/context/AppContext.h"
#include "MVVCVTK/SPI/Host/TrustedDataPort.h"

class QVBoxLayout;
class DocumentPage; 
class StartPagePage;
class EditPage;
class VolumePage;
class SelectPage;
class AlignmentPage;
class GeometryPage;
class MeasurePage;
class CADAndThen;
class AnalysisPage;
class WindowPage;
class ReportPage;
class AnimationPage;

class RenderPanel;
class SceneTreePanel;
class TabMap;
class WorkspaceFlow;
class WorkspacePage;
class RibbonPageRegister;
class RibbonPage;
class UIReconstruct3D;
class QProgressDialog;
class GapAnalysisDialog;
class QThread;
class QDockWidget;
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
    void buildTheMiddle();
    void wireConnect();
    void buildTitleBar(QWidget* topBarContainer, QVBoxLayout* topBarLayout);
    void buildRibbonTitleBar(QWidget* topBarContainer, QVBoxLayout* topBarLayout);
    void buildRibbonTabs();
    void buildRibbonStack(QWidget* totalContainer, QVBoxLayout* rootLayout);
    void buildContentStack(QWidget* totalContainer, QVBoxLayout* rootLayout);
    void buildWorkspacePage();
    void buildEmptyPage();
    void applyInitialUiState();
    void connectTabSignals();
    void connectDocumentSignals();
    void connectAppSignals();
    void connectRenderPanel();
    void handleSessionChanged(
        SessionManager::State state);
    void handleLoadFinished(
        bool issucc,
        QString message);
    void setCommands();
    void onTabChanged(int index);
    void onOpenRequested(const QString& path,
        const std::array<int,3>& dims,
        const std::array<float,3> & spacing,
        const std::array<float,3>& origin);
    void showSaveSliceStackDialog();
    void showSaveTransformedDataDialog();
    void showMeasureToolsDialog();
    void showGapAnalysisDialog();
    void setOpenProgressDialog(const QString& text, const QString& title);
    void setCloseProgressDialog();
    void setRibbonPage(RibbonPage* page);
    void openCtReconUi();
    void openCtReconUi2();
    void set3DMode(HostRenderMode mode,HostVisibilityParams visibility);
	void setvolumeQuality(HostVolumeQuality quality);
    void setVisibility(HostVisibilityParams visibility);
    //void setrulerVisibility(HostVisibilityParams vis);
    void setIsoValue(double isoValue);
    void startBoxCrop();
    void startPlaneCrop();
    void updateCropTree();
    void handleCropBuildFinished(bool isSuccess, QString message);
   /* void setWindowLevel(HostWindowLevelParams windowLevel);*/
    void activateVolume(int volumeId);
    void updateSceneTree();
    void saveActiveVolumeViewState();
    void restoreActiveVolumeViewState();
    void bindMeasurements();
    void closeMeasurementTools();

private:
    UiState buildUiState(int index) const;
    void applyUiState(const UiState& state);

private:
    QPointer<QWidget> whatEmpty_;
    QPointer<QWidget> emptyPage_;
    QPointer<QTabBar> tabBar_;
    QPointer<DocumentPage> pageDocument_;
    QPointer<QStackedWidget> stack_;
    QPointer<QStackedWidget> secondstack_;
    UIReconstruct3D* uiRecon3d_ = nullptr;
    QPointer<QProgressDialog> ProgressDialog_;
    QPointer<WorkspacePage> workspacePage_;
    QPointer<GapAnalysisDialog> gapAnalysisDialog_;
    std::unique_ptr<RibbonPageRegister> ribbonPageRegister_;
    AppContext context_;
    int originVolumeId_ = 0;
    int latestCroppedVolumeId_ = 0;
    int cropSourceVolumeId_ = 0;
    bool volumeActivationBusy_ = false;
    bool isClosing_ = false;
    std::vector<QPointer<QThread>> copyThreads_;


private:
    QDockWidget* measurementDock_ = nullptr;
    measure::MeasurementToolPanel* measurementPanel_ = nullptr;
    std::map<int, std::uint64_t> measurementSubscriptions_;
    int iconHeight_ = 100;
    bool fileHasData_ = false;
    std::array<std::optional<HostWindowLevelParams>,3> cropWindowLevels_{}; 
};
