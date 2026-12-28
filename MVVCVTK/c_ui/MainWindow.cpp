#include "c_ui/context/SessionManager.h"
#include "c_ui/GapAnalysisDialog.h"
#include "c_ui/contextarea/WorkspacePage.h"
#include "c_ui/MainWindow.h"
#include "c_ui/panels/RenderPanel.h"
#include "c_ui/panels/SceneTreePanel.h"
#include "c_ui/viewport/ViewportGather.h"
#include "c_ui/ribbon/RibbonPage.h"
#include "c_ui/windows/Titlebar.h"
#include "c_ui/workbenches/DocumentPage.h"
#include "measure/MeasureToolDialog.h"
#include "measure/MeasurementSession.h"
#include "measure/MainMeasurementFeature.h"
#include "measure/MeasurementToolPanel.h"
#include "MVVCVTK/API/Host/Types/HostRequestTypes.h"
#include "c_ui/external/online_reconstruction_dialog.h"
#include "uireconstruct3d.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <cmath>
#include <memory>
#include <map>
#include <limits>
#include <iostream>

#include <QShortcut>
#include <QKeySequence>
#include <QTimer>
#include <QApplication>
#include <QComboBox>
#include <QDebug>
#include <QDialog>
#include <QDockWidget>
#include "measure/MeasurementToolDefinition.h"
#include <QDialogButtonBox>
#include <QEvent>
#include <QElapsedTimer>
#include <QCloseEvent>
#include <QFileDialog>
#include <QFormLayout>
#include <QGuiApplication>
#include <QHBoxLayout>  
#include <QInputDialog>
#include <QLabel>
#include <QMessageBox>
#include <QMetaObject>
#include <QMouseEvent>
#include <QPointer>
#include <QProgressDialog>
#include <QRect>        
#include <QScreen>
#include <QSize>
#include <QSizePolicy>  
#include <QStackedWidget>
#include <QStatusBar>
#include <QStringList>
#include <QStyle>
#include <QThread>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>      
#include <qwindow.h>
#include <utility>
#include <vector>

#include <QVTKOpenGLNativeWidget.h>
#include <vtkActor.h>
#include <vtkAutoInit.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkImageData.h>
#include <vtkOpenGLGPUVolumeRayCastMapper.h>
#include <vtkPolyDataMapper.h>
#include <vtkRenderer.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkSmartPointer.h>
#include <vtkSphereSource.h>

VTK_MODULE_INIT(vtkRenderingVolumeOpenGL2);

std::array<HostRenderViewRole, 3> SliceRoles{
            HostRenderViewRole::TopDownSlice,
            HostRenderViewRole::FrontBackSlice,
            HostRenderViewRole::LeftRightSlice
};

CTViewer::CTViewer(QWidget* parent)
    : QMainWindow(parent)
{
    //setWindowFlag(Qt::FramelessWindowHint);
    setWindowTitle(QStringLiteral("GviewCT"));
    setStyleSheet(QStringLiteral(
        "QMainWindow{background-color:#121212;}"
        "QMenuBar, QStatusBar{background-color:#1a1a1a; color:#e0e0e0;}"));

    buildTheTop();
    buildTheMiddle(); 
    setCommands();
    wireConnect(); 
    auto* showA = new QShortcut(QKeySequence(QStringLiteral("Ctrl+1")), this);
    showA->setAutoRepeat(false);
    connect(showA, &QShortcut::activated, this, [this]() {
        activateVolume(originVolumeId_);
        });

    auto* showB = new QShortcut(QKeySequence(QStringLiteral("Ctrl+2")), this);
    showB->setAutoRepeat(false);
    connect(showB, &QShortcut::activated, this, [this]() {
        activateVolume(latestCroppedVolumeId_);
        });
}

CTViewer::~CTViewer() {
    closeMeasurementTools();
    for (const auto& entry : measurementSubscriptions_) context_.getVolumeManager().getVolume(entry.first).measurements->Unsubscribe(entry.second);
}

void CTViewer::closeEvent(QCloseEvent* event)
{
    isClosing_ = true;
    setEnabled(false);

    // 1. 检查是否存在当前窗口的模态子窗口
    QWidget* modalWidget = QApplication::activeModalWidget();

    if (modalWidget != nullptr &&
        modalWidget != this &&
        isAncestorOf(modalWidget))
    {
        QDialog* dialog = qobject_cast<QDialog*>(modalWidget);

        if (dialog != nullptr)
        {
            dialog->reject();
        }

        event->ignore();
        QTimer::singleShot(0, this, &QWidget::close);
        return;
    }

    // 2. 停止在线重建任务
    bool workersStopped = true;

    auto dialogs = findChildren<fdkui::OnlineReconstructionDialog*>();

    for (auto* dialog : dialogs)
    {
        bool stopped = dialog->Stop();

        if (!stopped)
        {
            workersStopped = false;
        }
    }

    // 3. 检查数据复制线程是否全部结束
    for (const auto& thread : copyThreads_)
    {
        if (thread != nullptr && thread->isRunning())
        {
            workersStopped = false;
        }
    }

    // 4. 如果仍有任务运行，稍后重新尝试关闭
    if (!workersStopped)
    {
        event->ignore();

        QTimer::singleShot(50, this, &QWidget::close);
        return;
    }

    // 5. 停止 SDK
    QString error;

    bool sdkStopped = context_.getSessionManager().Stop(&error);

    if (sdkStopped)
    {
        event->accept();
        return;
    }

    // 6. SDK 尚未成功停止，稍后重试
    event->ignore();

    statusBar()->showMessage(
        QStringLiteral("正在停止 SDK：%1").arg(error)
    );

    QTimer::singleShot(50, this, &QWidget::close);
}

void CTViewer::buildTheTop()
{
	//第一行  包含 撤回 前进 标题 最小化 最大化 关闭
    auto* topBarContainer = new QWidget(this);
    auto* topBarLayout = new QVBoxLayout(topBarContainer);
    topBarLayout->setContentsMargins(0, 0, 0, 0);//这句话的作用是去掉边框
    topBarLayout->setSpacing(0);

    topBarContainer->setAttribute(Qt::WA_StyledBackground, true);
    topBarContainer->setStyleSheet(QStringLiteral("QWidget{background-color:#202020;}"));

    //buildTitleBar(topBarContainer, topBarLayout);
    buildRibbonTitleBar(topBarContainer, topBarLayout);

	setMenuWidget(topBarContainer);
}

void CTViewer::buildTheMiddle()
{
    auto totalContainer = new QWidget(this);//totalContainer是总体容器
    auto v = new QVBoxLayout(totalContainer);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(0);

    buildRibbonStack(totalContainer, v);
    buildRibbonTabs();
    buildContentStack(totalContainer, v);

    setCentralWidget(totalContainer);
    applyInitialUiState();
}   

void CTViewer::wireConnect() {
    connectTabSignals();
    connectDocumentSignals();
    connectAppSignals();
	connectRenderPanel();
}

void CTViewer::buildTitleBar(QWidget* topBarContainer, QVBoxLayout* topBarLayout) 
{
    auto* titleBar = new TitleBar(topBarContainer);
    topBarLayout->addWidget(titleBar);
}

void CTViewer::buildRibbonTitleBar(QWidget* topBarContainer, QVBoxLayout* topBarLayout) {
    //第二行  选项卡栏
    tabBar_ = new QTabBar(topBarContainer);
    tabBar_->setObjectName(QStringLiteral("mainRibbonTabBar"));
    tabBar_->setDrawBase(false);
    tabBar_->setExpanding(false);
    tabBar_->setMovable(false);
    tabBar_->setAttribute(Qt::WA_StyledBackground, true); 
    tabBar_->setStyleSheet(QStringLiteral(
        "QTabBar#mainRibbonTabBar{background-color:#202020; color:#f5f5f5;}"
        "QTabBar#mainRibbonTabBar::tab{padding:8px 16px; margin:0px; border:none; background-color:#202020;}"
        "QTabBar#mainRibbonTabBar::tab:selected{background-color:#333333;}"
        "QTabBar#mainRibbonTabBar::tab:hover{background-color:#2a2a2a;}"));

    topBarLayout->addWidget(tabBar_);
}

void CTViewer::buildRibbonTabs()
{
    if (!tabBar_ || !ribbonPageRegister_) {
        return;
    }
    
    while (tabBar_->count() > 0)
    {
        tabBar_->removeTab(0);
    }

    tabBar_->addTab(QStringLiteral("文件"));
    
    for (auto page : ribbonPageRegister_->pages()) {
        tabBar_->addTab(page->tabName());
    }

    tabBar_->setCurrentIndex(TabIndex::File);
}

void CTViewer::setRibbonPage(RibbonPage* page)
{
    if (!page || !stack_ || !ribbonPageRegister_) {
        return;
    }

    stack_->addWidget(page);
    ribbonPageRegister_->add(page);

    connect(page, &RibbonPage::commandRequested, this, [this](const QString& name) {
        context_.getCommands().run(name);
        });
    
}

void CTViewer::buildRibbonStack(QWidget* totalContainer, QVBoxLayout* rootLayout) {

    ribbonPageRegister_ = std::make_unique<RibbonPageRegister>();

    stack_ = new QStackedWidget(totalContainer);
    stack_->setSizePolicy(
        QSizePolicy::Expanding,
        QSizePolicy::Fixed);
    rootLayout->addWidget(stack_, 0);
    

    whatEmpty_ = new QWidget(stack_);
    stack_->addWidget(whatEmpty_);

    for (RibbonPage* page : createAllRibbonPages(stack_)) {
        setRibbonPage(page);
    }
}

void CTViewer::buildContentStack(QWidget* totalContainer, QVBoxLayout* rootLayout) {
    secondstack_ = new QStackedWidget(totalContainer);
    rootLayout->addWidget(secondstack_, 1);

    pageDocument_ = new DocumentPage(secondstack_);
    secondstack_->addWidget(pageDocument_);

	buildWorkspacePage();
	buildEmptyPage();
}

void CTViewer::buildWorkspacePage()
{
    workspacePage_ = new WorkspacePage(secondstack_);
    secondstack_->addWidget(workspacePage_);
    QString err;

    auto& session = context_.getSessionManager();
    const QPointer<ViewportGather> viewport(workspacePage_->getViewportGather());
    session.SetViewVisibility([viewport](const std::string& id) { return viewport && viewport->GetViewVisible(id); });
    connect(viewport, &ViewportGather::refreshRequested, &session, &SessionManager::RequestRender);
    connect(&session, &SessionManager::hostError, this, [this](const QString& message) { statusBar()->showMessage(message, 5000); });
    if (!session.initHost(workspacePage_->getHostConfig(),&err)) statusBar()->showMessage(err);
}

void CTViewer::buildEmptyPage() {
    //  Empty 页：无数据提示
    emptyPage_ = new QWidget(secondstack_);
    emptyPage_->setStyleSheet(QStringLiteral("background-color:#000000;"));

    auto ev = new QVBoxLayout(emptyPage_);
    ev->setContentsMargins(0, 0, 0, 0);
    ev->setSpacing(0);

    auto tip = new QLabel(QStringLiteral("请先在“文件”中加载数据"), emptyPage_);
    tip->setAlignment(Qt::AlignCenter);
    tip->setStyleSheet(QStringLiteral("color:#808080;"));
    ev->addWidget(tip, 1);
    secondstack_->addWidget(emptyPage_);
}

void CTViewer::applyInitialUiState() {
    if (stack_) {
        stack_->setCurrentWidget(whatEmpty_);
        stack_->setVisible(false);
    }
    if (secondstack_ && pageDocument_) {
        secondstack_->setCurrentWidget(pageDocument_);
    }
}

void CTViewer::connectTabSignals() {
    connect(tabBar_, &QTabBar::currentChanged, this, &CTViewer::onTabChanged);
}

void CTViewer::connectDocumentSignals() {
    connect(pageDocument_, &DocumentPage::moduleClicked, this, [this](const QString& msg) {
        statusBar()->showMessage(msg, 1500);
        });

    connect(pageDocument_, &DocumentPage::recentOpenRequested, this, [this](const QString& name) {
        statusBar()->showMessage(QStringLiteral("正在打开 %1 ...").arg(name), 1500);
        });

    connect(pageDocument_, &DocumentPage::openRequested, this, &CTViewer::onOpenRequested);
}


void CTViewer::setCommands()
{
    //为什么不直接写函数
    context_.getCommands().add(QStringLiteral("recon.open"), [this]() {
        openCtReconUi();
        });
    context_.getCommands().add(QStringLiteral("reconn.open"), [this]() {
        openCtReconUi2();
        });
    context_.getCommands().add(QStringLiteral("image.save"), [this]() {
        showSaveTransformedDataDialog();
        });
    context_.getCommands().add(QStringLiteral("slicestack.save"), [this]() {
        showSaveSliceStackDialog();
        });
    context_.getCommands().add(QStringLiteral("measure.tools.open"), [this]() {
        showMeasureToolsDialog();
        });
    context_.getCommands().add(QStringLiteral("gap.analysis.open"), [this]() {
        showGapAnalysisDialog();
        });
    context_.getCommands().add(QStringLiteral("crop.box"), [this]() {
        startBoxCrop();
        });
    context_.getCommands().add(QStringLiteral("crop.plane"), [this]() {
        startPlaneCrop();
        });
}

void CTViewer::showGapAnalysisDialog()
{
    if (!context_.hasData()) {
        QMessageBox::warning(
            this,
            QStringLiteral("孔隙分析"),
            QStringLiteral("请先加载 RAW 数据或重建结果。"));
        return;
    }

    closeMeasurementTools();
    if (gapAnalysisDialog_) {
        gapAnalysisDialog_->show();
        gapAnalysisDialog_->raise();
        gapAnalysisDialog_->activateWindow();
        return;
    }

    gapAnalysisDialog_ = new GapAnalysisDialog(
        context_.getSessionManager(),
        this);
    gapAnalysisDialog_->show();
}

void CTViewer::showMeasureToolsDialog()//这里要改一下
{
    auto& volumes = context_.getVolumeManager();
    const int volumeId = volumes.getActiveVolumeid();
    if (!context_.hasData() || volumeId == 0 || volumeActivationBusy_) {
        statusBar()->showMessage(QStringLiteral("请先加载并激活一个体积。"), 4000);
        return;
    }
    auto& session = context_.getSessionManager();
    if (session.getCropTreeState().isBuilding) return;
    if (session.getCropTreeState().isCropping && !session.exitCrop()) return;
    if (!session.getMeasurements() && !session.bindMeasurements(volumes.getVolume(volumeId).measurements)) {
        std::cout << "无法绑定测量数据。" << std::endl;
        return;
    }
    if (!measurementDock_) {
        measurementDock_ = new QDockWidget(QStringLiteral("二维测量"), this);
        measurementDock_->setAllowedAreas(Qt::BottomDockWidgetArea | Qt::RightDockWidgetArea);
        measurementPanel_ = new measure::MeasurementToolPanel(measurementDock_);
        measurementDock_->setWidget(measurementPanel_);
        addDockWidget(Qt::BottomDockWidgetArea, measurementDock_);
        measurementPanel_->beginTool = [this](measure::MeasureTool tool) {
            // 找到当前体积对应的测量功能，启动工具。
            auto feature = context_.getSessionManager().getMeasurements();
            if (feature && !feature->BeginTool(tool))
            {
                std::cout << "测量工具接管失败。" << std::endl;
            }
            context_.getSessionManager().RequestRender();
        };
        measurementPanel_->beginCapture = [this](measure::EdgeCaptureShape shape) {
            // 找到当前体积对应的测量功能，启动抓边输入。
            auto feature = context_.getSessionManager().getMeasurements();
            if (feature && !feature->BeginCapture(shape)) {
                std::cout << "抓边输入接管失败。" << std::endl;
            }
            context_.getSessionManager().RequestRender();
        };
        measurementPanel_->confirmCapture = [this] {
            const auto feature = context_.getSessionManager().getMeasurements();
            std::string error;
            if (feature && !feature->ConfirmCapture(error)){
				std::cout << "抓边确认失败：" << error << std::endl;
            }
            context_.getSessionManager().RequestRender();
        };
        measurementPanel_->cancel = [this] {
            if (auto feature = context_.getSessionManager().getMeasurements())
            {
                feature->Cancel();
            }
            context_.getSessionManager().RequestRender();
        };
        measurementPanel_->requestRender = [this] { context_.getSessionManager().RequestRender(); };
        connect(measurementDock_, &QDockWidget::visibilityChanged, this, [this](bool visible) {
            if (!visible && context_.getSessionManager().getMeasurements()) {
                context_.getSessionManager().getMeasurements()->Cancel();
                context_.getSessionManager().RequestRender();
            }
        });
        auto* escape = new QShortcut(QKeySequence(Qt::Key_Escape), this);
        connect(escape, &QShortcut::activated, this, [this] {
            if (measurementDock_->isVisible()) measurementPanel_->cancel();
        });
    }
    measurementPanel_->Bind(volumes.getVolume(volumeId).measurements);
    measurementPanel_->SetVolumeName(volumes.getVolume(volumeId).name);
    measurementDock_->show();
    measurementDock_->raise();
}

void CTViewer::connectAppSignals()
{
    auto& sessionManager =
        context_.getSessionManager();

    connect(&sessionManager, &SessionManager::volumeActivationToolsReady, this, [this] {
        if (isClosing_ || !context_.hasData() || context_.getVolumeManager().getActiveVolumeid() == 0) return;
        restoreActiveVolumeViewState();
        bindMeasurements();
        workspacePage_->getViewportGather()->requestRefresh();
    });

    connect(
        &sessionManager,
        &SessionManager::sessionChanged,
        this,
        &CTViewer::handleSessionChanged);

    connect(
        &sessionManager,
        &SessionManager::loadFinished,
        this,
        &CTViewer::handleLoadFinished);

    connect(
        &sessionManager,
        &SessionManager::cropHistoryChanged,
        this,
        &CTViewer::updateCropTree);

    connect(
        &sessionManager,
        &SessionManager::cropBuildFinished,
        this,
        &CTViewer::handleCropBuildFinished);

    auto* sceneTree = workspacePage_->getSceneTreePanel();
    connect(sceneTree, &SceneTreePanel::volumeActivated, this, &CTViewer::activateVolume);
    connect(sceneTree, &SceneTreePanel::objectSelected, this, [this](int kind, int volumeId, qulonglong objectId) {
        if (kind != int(SceneNodeKind::Measurement)) return;
        auto& volumes = context_.getVolumeManager();
        auto session = volumes.getVolume(volumeId).measurements;
        if (volumeId == volumes.getActiveVolumeid()) session->Select(objectId);
        const auto& entities = session->Entities();
        const auto found = std::find_if(entities.begin(), entities.end(), [objectId](const auto& entity) { return entity.id == objectId; });
        if (found != entities.end()) statusBar()->showMessage(QString::fromUtf8(measure::FormatCompletedMeasurement(found->result).c_str()), 8000);
        context_.getSessionManager().RequestRender();
    });
    connect(sceneTree, &SceneTreePanel::objectVisibilityChanged, this, [this](int volumeId, qulonglong objectId, bool visible) {
        context_.getVolumeManager().getVolume(volumeId).measurements->SetVisible(objectId, visible);
        context_.getSessionManager().RequestRender();
    });
    connect(sceneTree, &SceneTreePanel::objectRenamed, this, [this](int volumeId, qulonglong objectId, const QString& name) {
        context_.getVolumeManager().getVolume(volumeId).measurements->Rename(objectId, name.trimmed().toUtf8().toStdString());
    });
    connect(sceneTree, &SceneTreePanel::objectRemoveRequested, this, [this](int volumeId, qulonglong objectId) {
        context_.getVolumeManager().getVolume(volumeId).measurements->Remove(objectId);
        context_.getSessionManager().RequestRender();
    });
    connect(
        sceneTree,
        &SceneTreePanel::cropNodeActivated,
        this,
        [this](qulonglong nodeId) {
            if (context_.getSessionManager().setCropNode(
                    static_cast<CropNodeId>(nodeId))) {
                workspacePage_->getViewportGather()->requestRefresh();
            }
        });
    connect(
        sceneTree,
        &SceneTreePanel::cropKeepInsideRequested,
        this,
        [this]() {
            if (context_.getSessionManager().keepCropInside()) {
                workspacePage_->getViewportGather()->requestRefresh();
            }
        });
    connect(
        sceneTree,
        &SceneTreePanel::cropRemoveInsideRequested,
        this,
        [this]() {
            if (context_.getSessionManager().removeCropInside()) {
                workspacePage_->getViewportGather()->requestRefresh();
            }
        });
    connect(
        sceneTree,
        &SceneTreePanel::cropApplyRequested,
        this,
        [this]() {
			auto& sessionManager = context_.getSessionManager();
            cropSourceVolumeId_ =  context_.getVolumeManager().getActiveVolumeid();
            if (cropSourceVolumeId_ == 0) {
                qDebug() << "没有已经登录的激活体积";
                return;
            }
            cropWindowLevels_ = {};
            for (int i = 0;i < 3; ++i) {
                HostViewTarget target;
                target.isViewRoleUsed = true;
                target.viewRole = SliceRoles[i];
                const auto state = sessionManager.getRenderViewState(target);
                if (state) cropWindowLevels_[i] = state->windowLevel;

            }
            if (!context_.getSessionManager().applyCrop()) {
                cropWindowLevels_ = {};
                cropSourceVolumeId_ = 0;
                qDebug() << "裁切应用未启动。";
            }
        });
    connect(
        sceneTree,
        &SceneTreePanel::cropRestoreOriginalRequested,
        this,
        [this]() {
            auto& volumes = context_.getVolumeManager();
            int rootId = volumes.getActiveVolumeid();
            if (rootId == 0) return;
            while (volumes.getVolume(rootId).VolumeSourceid != 0) rootId = volumes.getVolume(rootId).VolumeSourceid;
            activateVolume(rootId);
        });
    connect(
        sceneTree,
        &SceneTreePanel::cropExitRequested,
        this,
        [this]() {
            if (context_.getSessionManager().exitCrop()) {
                QTimer::singleShot(0, this, &CTViewer::bindMeasurements);
                workspacePage_->getViewportGather()->requestRefresh();
            }
        });
}

void CTViewer::connectRenderPanel()
{
    auto* renderPanel =
        workspacePage_->getRenderPanel();

    connect(
        renderPanel,
        &RenderPanel::primary3DModeRequested,
        this,
        &CTViewer::set3DMode);

    connect(
        renderPanel,
        &RenderPanel::volumeQualityRequested,//应该判断当前的渲染模式？
        this,
        &CTViewer::setvolumeQuality);

    connect(
        renderPanel,
        &RenderPanel::visibilityRequested,
        this,
        &CTViewer::setVisibility);

    //connect(
    //    renderPanel,
    //    &RenderPanel::rulerVisibilityRequested,
    //    this,
    //    &CTViewer::setrulerVisibility
    //);

    connect(
        renderPanel,
        &RenderPanel::isoValueRequested,
        this,
		&CTViewer::setIsoValue);

    auto& sessionManager = context_.getSessionManager();

    connect(
        &sessionManager,
        &SessionManager::opacityValueRequested,
        renderPanel,
        &RenderPanel::setOpacityValue);

    connect(
        renderPanel,
        &RenderPanel::opacityValueRequested,
        this,
        &CTViewer::setOpacityValue);

    connect(//core -> ui
        &sessionManager,
        &SessionManager::isoStateChanged,
        renderPanel,
        &RenderPanel::setIsoValue);

    connect(
        &sessionManager,
        &SessionManager::isoStateCleared,
        renderPanel,
        &RenderPanel::clearIsoValue);
}

//优化 buildxxx 和 applyxxx分离，build只负责算，apply只负责改界面 
UiState CTViewer::buildUiState(int index) const{
    UiState state;
    state.tabIndex = index;
    const bool hasData = context_.hasData();

    if (index == TabIndex::File) {
		state.showRibbon = false;
        state.ribbonHeight = 0;
		state.contentTarget = ContentTarget::Document;
        state.ribbonPage = whatEmpty_;
        return state;
    }

	//其他页   
    state.showRibbon = true;
	state.ribbonHeight = iconHeight_;
    state.contentTarget = hasData ? ContentTarget::Workspace : ContentTarget::Empty;
    state.ribbonPage = ribbonPageRegister_ ? ribbonPageRegister_->pageByTab(index) : nullptr;
	return state;
}

void CTViewer::applyUiState(const UiState& state) {
    if (!stack_ || !secondstack_) {
        return;
    }
    stack_->setVisible(state.showRibbon);

    if (!state.showRibbon) {
        if (whatEmpty_) {
            stack_->setCurrentWidget(whatEmpty_);
        }
    }
    else if (state.ribbonPage) {
		stack_->setCurrentWidget(state.ribbonPage);
    }

    switch (state.contentTarget) {
      case ContentTarget::Document:
        if (pageDocument_) {
            secondstack_->setCurrentWidget(pageDocument_);
        }
        break;
      case ContentTarget::Workspace:
        if (workspacePage_) {
            secondstack_->setCurrentWidget(workspacePage_);
        }
        break;
      case ContentTarget::Empty:
        if (emptyPage_) {
            secondstack_->setCurrentWidget(emptyPage_);
        }
        break;
    }
}

void CTViewer::onTabChanged(int index) {
    const UiState state = buildUiState(index);
    applyUiState(state);
}

void CTViewer::onOpenRequested(const QString& path, const std::array<int, 3>& dims, const std::array<float,3>& spacing, const std::array<float, 3>& origin)
{
    setCloseProgressDialog();
    setOpenProgressDialog(QStringLiteral("loading"), QStringLiteral("loading"));

    fileHasData_ = true;

    QString err;
    const bool ok =context_.getSessionManager().openData(path,dims,spacing,origin, &err);

    if (!ok) {
       
       setCloseProgressDialog();
       fileHasData_ = false;
       const QString msg = err.isEmpty()
           ? QStringLiteral("无法开始加载，请检查文件路径和参数。")
           : err;
       pageDocument_->notifyFail(msg);
       return;
    }

}

//保存切片
void CTViewer::showSaveSliceStackDialog()
{
    if (!workspacePage_ || !context_.hasData()) {
        QMessageBox::warning(this, QStringLiteral("保存图像堆栈"), QStringLiteral("请先加载数据。"));
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("保存影片/图像堆栈"));
    dialog.resize(400, 270);

    auto* root = new QVBoxLayout(&dialog);
    auto* body = new QHBoxLayout();

    auto* form = new QFormLayout();
    auto* direction = new QComboBox(&dialog);
    direction->addItem(QStringLiteral("从上到下(轴向)"), static_cast<int>(HostRenderViewRole::TopDownSlice));
    direction->addItem(QStringLiteral("从前到后(径向)"), static_cast<int>(HostRenderViewRole::FrontBackSlice));
    direction->addItem(QStringLiteral("从左到右(切向)"), static_cast<int>(HostRenderViewRole::LeftRightSlice));

    form->addRow(QStringLiteral("方向:"), direction);
  
    auto* angle = new QDoubleSpinBox(this);
    angle->setRange(0.0, 180.0);
    angle->setDecimals(1);
    angle->setSingleStep(1.0);
    angle->setSuffix("  deg");
    angle->setValue(0.0);

    form->addRow(QStringLiteral("角度:"), angle);

    auto* statusLabel = new QLabel(QStringLiteral("选择方向和输入角度后点击保存。"), &dialog);
    statusLabel->setStyleSheet(QStringLiteral("color:#cfcfcf;"));
    form->addRow(statusLabel);

    body->addLayout(form);

    auto* buttons = new QDialogButtonBox(&dialog);
    auto* saveButton = buttons->addButton(QStringLiteral("保存..."), QDialogButtonBox::AcceptRole);
    buttons->addButton(QStringLiteral("取消"), QDialogButtonBox::RejectRole);

    root->addLayout(body);
    root->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    connect(saveButton, &QPushButton::clicked, &dialog, [this, &dialog, direction, angle,statusLabel, saveButton]() {
        const QString dir = QFileDialog::getExistingDirectory(//弹出一个“选择文件夹”系统对话框
            &dialog,//父窗口
            QStringLiteral("选择保存目录"));

        if (dir.isEmpty()) {
            return;
        }

        const auto viewRole = static_cast<HostRenderViewRole>(direction->currentData().toInt());
        const auto angleValue = static_cast<double>(angle->value());

        saveButton->setEnabled(false);
		setOpenProgressDialog(QStringLiteral("saving..."), QStringLiteral("saving"));

        QPointer<QDialog> dialogPtr(&dialog);
        QPointer<QLabel> statusPtr(statusLabel);
        QPointer<QPushButton> saveButtonPtr(saveButton);
        QPointer<CTViewer> self(this);

        HostSliceExportRequest request;

        request.outputDir = dir.toUtf8().toStdString();
        request.sourceView.isViewRoleUsed = true;
        request.sourceView.viewRole = viewRole;
        request.angleDeg = angleValue;

        const bool started =
            context_.getSessionManager().sendRequest(
                std::move(request),
                [self, dialogPtr, statusPtr, saveButtonPtr](HostResult result) {
                    if (!self) return;
                    const bool ok = result.isSucceeded;
                    QMetaObject::invokeMethod(
                        self.data(),
                        [self, dialogPtr, statusPtr, saveButtonPtr, ok]() {
                            if (!self) return;
                            self->setCloseProgressDialog();

                            if (statusPtr) {
                                statusPtr->setText(
                                    ok
                                    ? QStringLiteral("保存完成。")
                                    : QStringLiteral("保存失败。"));
                            }

                            if (saveButtonPtr) {
                                saveButtonPtr->setEnabled(true);
                            }

                            if (ok && dialogPtr) {
                                dialogPtr->accept();
                            }
                        },
                        Qt::QueuedConnection);
                });

        if (!started) {
            setCloseProgressDialog();
            statusLabel->setText(QStringLiteral("保存任务启动失败。"));
            saveButton->setEnabled(true);
        }
        });

    dialog.exec();
}

//保存图像
void CTViewer::showSaveTransformedDataDialog()
{
    if (!context_.hasData()) {
        QMessageBox::warning(
            this,
            QStringLiteral("保存图像"),
            QStringLiteral("请先加载数据。"));
        return;
    }

    const QStringList formatNames{
        QStringLiteral("RAW 体数据 (*.raw)"),
        QStringLiteral("PLY 表面模型 (*.ply)"),
        QStringLiteral("STL 表面模型 (*.stl)"),
        QStringLiteral("OBJ 表面模型 (*.obj)")
    };
    constexpr std::array<HostDataExportFormat, 4> exportFormats{
        HostDataExportFormat::Raw,
        HostDataExportFormat::Ply,
        HostDataExportFormat::Stl,
        HostDataExportFormat::Obj
    };

    bool formatAccepted = false;
    const QString selectedFormat = QInputDialog::getItem(
        this,
        QStringLiteral("选择导出格式"),
        QStringLiteral("文件格式："),
        formatNames,
        0,
        false,
        &formatAccepted);
   
    const int i = formatNames.indexOf(selectedFormat);

    const QString dir =
        QFileDialog::getExistingDirectory(
            this,
            QStringLiteral("选择保存目录"));

    if (dir.isEmpty()) {
        return;
    }

    setOpenProgressDialog(
        QStringLiteral("saving..."),
        QStringLiteral("saving"));

    HostDataExportRequest request;

    request.outputPath = dir.toUtf8().toStdString();
    request.format = exportFormats[i];
    request.sourceView.isViewRoleUsed = true;
    request.sourceView.viewRole = HostRenderViewRole::Primary3D;
    QPointer<CTViewer> self(this);

    const bool started =
        context_.getSessionManager().sendRequest(
            std::move(request),
            [self](HostResult result) {
                const bool ok = result.isSucceeded;
                QMetaObject::invokeMethod(
                    self.data(),
                    [self, ok]() {
                        if (!self) {
                            return;
                        }

                        self->setCloseProgressDialog();

                        if (auto* bar = self->statusBar()) {
                            bar->showMessage(
                                ok
                                ? QStringLiteral("保存完成。")
                                : QStringLiteral("保存失败。"),
                                3000);
                        }
                    },
                    Qt::QueuedConnection);
            });

    if (!started) {
        setCloseProgressDialog();

        if (auto* bar = statusBar()) {
            bar->showMessage(
                QStringLiteral("保存任务启动失败。"),
                3000);
        }
    }
}

//重建1
void CTViewer::openCtReconUi()
{
    if (!uiRecon3d_) {
        uiRecon3d_ = new UIReconstruct3D(this);
        uiRecon3d_->setAttribute(Qt::WA_DeleteOnClose,false);
        QObject::connect(uiRecon3d_, &UIReconstruct3D::reconFinished, this, [this]() {
            float* data = nullptr;
            std::array<float, 3> spacing{}, origin{};
            std::array<int, 3> outSize{};

            uiRecon3d_->getReconData(data, spacing, origin, outSize);

            if (!data) {
                if (auto* bar = statusBar()) {
                    bar->showMessage(QStringLiteral("Empty reconstruction result."), 3000);
                }
                return;
            }

            setCloseProgressDialog();
            setOpenProgressDialog(QStringLiteral("loading"), QStringLiteral("loading"));

            if (outSize[0] <= 0
             || outSize[1] <= 0
             || outSize[2] <= 0) 
            {
                return;
            }

            std::size_t voxelCount=1;
            for(const auto dimension:outSize) {
                if(voxelCount>std::numeric_limits<std::size_t>::max()/static_cast<std::size_t>(dimension)) {
                    setCloseProgressDialog();statusBar()->showMessage(QStringLiteral("重建尺寸溢出。"),5000);return;
                }
                voxelCount*=static_cast<std::size_t>(dimension);
            }
            if(voxelCount>static_cast<std::size_t>(std::numeric_limits<std::ptrdiff_t>::max())/sizeof(float)) {
                setCloseProgressDialog();statusBar()->showMessage(QStringLiteral("重建体积超过可寻址范围。"),5000);return;
            }
            // 复制期间保留并冻结供应商窗口；裸缓冲仅借用到拥有型 vector 构建完成。
            uiRecon3d_->setEnabled(false);

            auto voxels = std::make_shared<std::vector<float>>();
            QPointer<CTViewer> self(this);

            QThread* copyThread = QThread::create(
                [self, voxels, data, voxelCount, outSize, spacing, origin]() mutable {

                    // 后台线程执行这次大数据复制，避免卡住界面
                    try {
                        voxels->assign(data, data + voxelCount);
                    }
                    catch (const std::exception& e) {
                        if (!self) {
                            return;
                        }

                        const QString message =
                            QStringLiteral("Failed to copy reconstruction data: %1")
                            .arg(QString::fromUtf8(e.what()));

                        QMetaObject::invokeMethod(
                            self.data(),
                            [self, message]() {
                                if (!self) {
                                    return;
                                }

                                self->setCloseProgressDialog();

                                if (auto* bar = self->statusBar()) {
                                    bar->showMessage(message, 5000);
                                }
                            },
                            Qt::QueuedConnection);

                        return;
                    }
                    if (!self) {
                        return;
                    }

                    // 复制完成后，回到 Qt 主线程调用 SessionManager
                    QMetaObject::invokeMethod(
                        self.data(),
                        [self, voxels, outSize, spacing, origin]() mutable {
                            if (!self || self->isClosing_) {
                                return;
                            }

                            QString err;

                            const bool ok =
                                self->context_.getSessionManager().openReconstructedData(
                                    std::move(*voxels),
                                    outSize,
                                    spacing,
                                    origin,
                                    QStringLiteral("CT reconstruction"),
                                    &err);

                            if (!ok) {
                                if (self->ProgressDialog_) {
                                    self->ProgressDialog_->close();
                                    self->ProgressDialog_.clear();
                                }

                                if (auto* bar = self->statusBar()) {
                                    bar->showMessage(
                                        err.isEmpty()
                                        ? QStringLiteral(
                                            "Failed to open reconstruction session.")
                                        : err,
                                        3000);
                                }
                                return;
                            }
                            if (auto* bar = self->statusBar()) {
                                bar->showMessage(
                                    QStringLiteral(
                                        "Reconstruction data submitted to Core."),
                                    3000);
                            }

                            if (self->uiRecon3d_) {
                                self->uiRecon3d_->close();
                            }
                        },
                        Qt::QueuedConnection);
                });

            QObject::connect(
                copyThread,
                &QThread::finished,
                copyThread,
                &QObject::deleteLater);

            copyThreads_.push_back(copyThread);
            connect(copyThread,&QThread::finished,this,[this] {
                copyThreads_.erase(std::remove_if(copyThreads_.begin(),copyThreads_.end(),[](const auto& thread){return !thread||thread->isFinished();}),copyThreads_.end());
                if(uiRecon3d_&&!isClosing_)uiRecon3d_->setEnabled(true);
            });
            copyThread->start();

            }, Qt::QueuedConnection);
    }

    uiRecon3d_->show();
    uiRecon3d_->raise();
    uiRecon3d_->activateWindow();
}

//重建2
void CTViewer::openCtReconUi2()
{
    auto* dialog = new fdkui::OnlineReconstructionDialog(this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);

    connect(
        dialog,
        &fdkui::OnlineReconstructionDialog::reconstructionCompleted,
        this,
        [this](fdkui::ReconstructionResultPtr result) {
            if (!result || !result->voxelsZyx || result->voxelsZyx->empty()) {
                statusBar()->showMessage(
                    QStringLiteral("增量重建未返回有效体数据。"), 3000);
                return;
            }

            const std::array<int, 3> dims{
                static_cast<int>(result->sizeX),
                static_cast<int>(result->sizeY),
                static_cast<int>(result->sizeZ)
            };

            // 该换算的前提：SDK 的 FOV 是完整体积物理长度， center 是该体积中心坐标。下面“物理坐标”一节必须确认。
            const std::array<float, 3> spacing{
                static_cast<float>(result->fovXmm / result->sizeX),
                static_cast<float>(result->fovYmm / result->sizeY),
                static_cast<float>(result->fovZmm / result->sizeZ)
            };
            const std::array<float, 3> origin{
                static_cast<float>(result->centerXmm - result->fovXmm / 2.0),
                static_cast<float>(result->centerYmm - result->fovYmm / 2.0),
                static_cast<float>(result->centerZmm - result->fovZmm / 2.0)
            };

            setOpenProgressDialog(
                QStringLiteral("正在导入增量重建结果"),
                QStringLiteral("加载中"));

            auto copiedVoxels = std::make_shared<std::vector<float>>();
            QPointer<CTViewer> self(this);
            const QString sourcePath = result->configIniPath;

            auto* copyThread = QThread::create(
                [self, result, copiedVoxels, dims, spacing, origin, sourcePath]() {
                    try {
                        *copiedVoxels = *result->voxelsZyx;
                    }
                    catch (const std::exception& e) {
                        QMetaObject::invokeMethod(
                            self.data(),
                            [self, message = QString::fromUtf8(e.what())]() {
                                if (!self) return;
                                self->setCloseProgressDialog();
                                self->statusBar()->showMessage(
                                    QStringLiteral("复制重建结果失败：%1").arg(message),
                                    5000);
                            },
                            Qt::QueuedConnection);
                        return;
                    }

                    QMetaObject::invokeMethod(
                        self.data(),
                        [self, copiedVoxels, dims, spacing, origin, sourcePath]() mutable {
                            if (!self || self->isClosing_) return;

                            QString error;
                            const bool ok =
                                self->context_.getSessionManager().openReconstructedData(
                                    std::move(*copiedVoxels),
                                    dims,
                                    spacing,
                                    origin,
                                    sourcePath,
                                    &error);

                            if (!ok) {
                                self->setCloseProgressDialog();
                                self->statusBar()->showMessage(
                                    error.isEmpty()
                                    ? QStringLiteral("增量重建结果导入失败。")
                                    : error,
                                    5000);
                            }
                        },
                        Qt::QueuedConnection);
                });

            connect(copyThread, &QThread::finished,
                copyThread, &QObject::deleteLater);
            copyThreads_.push_back(copyThread);
            connect(copyThread,&QThread::finished,this,[this] {
                copyThreads_.erase(std::remove_if(copyThreads_.begin(),copyThreads_.end(),[](const auto& thread){return !thread||thread->isFinished();}),copyThreads_.end());
            });
            copyThread->start();
        });

    dialog->show();
    dialog->raise();
    dialog->activateWindow();
}

void CTViewer::set3DMode(
    HostRenderMode mode,
    HostVisibilityParams visibility)
{
    if (!context_.hasData()) {
        return;
    }

    auto& session = context_.getSessionManager();
	auto* panel = workspacePage_->getRenderPanel();

    HostViewSetRequest request;
    request.targetView.isViewRoleUsed = true;
    request.targetView.viewRole = HostRenderViewRole::Primary3D;
    request.mode = mode;
    request.visibility = std::move(visibility);
    if (mode == HostRenderMode::CompositeVolume)
    {
        request.opacity = panel->getopacityValue();
    }
    else if (mode == HostRenderMode::CompositeIsoSurface)
    {
        request.opacity = 1.0;
    }

    const auto target = request.targetView;
    QPointer<CTViewer> self(this);
    panel->setEnabled(false);

    auto syncMode = [target, self]() {//查询当前core的状态 ，同步到ui 

        if (!self || self->isClosing_) {
            return;
        }
        auto& session = self->context_.getSessionManager();
        auto* panel = self->workspacePage_->getRenderPanel();
        auto state = session.getRenderViewState(target);
        panel->setRenderMode(state->viewMode);
        panel->setEnabled(true);
        };
    
    bool ok = context_.getSessionManager().sendRequest(std::move(request),[syncMode](HostResult res) {
        syncMode();
    });

    if (!ok) {
        syncMode();
        return;
    }

    self->workspacePage_->getViewportGather()->requestRefresh();
    
}

void CTViewer::setvolumeQuality(HostVolumeQuality quality)
{
    if (!context_.hasData()) {
        return;
    }
	HostViewSetRequest request;
    request.targetView.isViewRoleUsed = true;
    request.targetView.viewRole = HostRenderViewRole::Primary3D;
    request.volumeQuality = quality;
    context_.getSessionManager().sendRequest(std::move(request));
    auto* ptr = workspacePage_->getViewportGather();
    ptr->requestRefresh();
}

void CTViewer::setVisibility(
    HostVisibilityParams visibility)
{
    if (!context_.hasData()) {
        return;
    }

    auto& sessionManager = context_.getSessionManager();
    bool isAccepted = true;

    HostVisibilityParams primaryVisibility;
    primaryVisibility.isPlanes3DVisible = visibility.isPlanes3DVisible;
    primaryVisibility.isCrosshairVisible = visibility.isCrosshairVisible;
    primaryVisibility.isRulerVisible = visibility.isRulerVisible;

    HostViewSetRequest request;
    request.targetView = {"", true, HostRenderViewRole::Primary3D };
    request.visibility = std::move(primaryVisibility);
    const bool isViewAccepted = sessionManager.sendRequest(std::move(request));
    isAccepted = isViewAccepted && isAccepted;
      
    constexpr std::array<HostRenderViewRole, 3> sliceRoles{
            HostRenderViewRole::TopDownSlice,
            HostRenderViewRole::FrontBackSlice,
            HostRenderViewRole::LeftRightSlice
    };
    for (const auto role : sliceRoles) {
            HostVisibilityParams sliceVisibility;
            sliceVisibility.isCrosshairVisible = visibility.isCrosshairVisible;
            HostViewSetRequest request;
            request.targetView = { "", true, role };
            request.visibility = std::move(sliceVisibility);
            const bool isViewAccepted = sessionManager.sendRequest(std::move(request));
            isAccepted = isViewAccepted && isAccepted;
    }
  
    if (!isAccepted) {
        statusBar()->showMessage(
            QStringLiteral("显示状态更新失败。"),
            3000);
    }
    workspacePage_->getViewportGather()->requestRefresh();
}

//void CTViewer::setrulerVisibility(HostVisibilityParams vis)
//{
//    if (context_.hasData()) {
//        return;
//    }
//    
//    SessionManager& manager = context_.getSessionManager();
//    HostVisibilityParams params;
//    params.isRulerVisible = vis.isRulerVisible;
//
//    HostViewSetRequest req;
//    req.targetView = { "", true, HostRenderViewRole::Primary3D };
//    req.visibility = std::move(params);
//    manager.sendRequest(std::move(req));
//
//    workspacePage_->getViewportGather()->requestRefresh();
//}

void CTViewer::setIsoValue(double isoValue)//ui的value ->core
{
    if (!context_.hasData() || !std::isfinite(isoValue)) {
        return;
    }

    HostViewSetRequest request;

    request.targetView.isViewRoleUsed = true;
    request.targetView.viewRole = HostRenderViewRole::Primary3D;
    request.iso = isoValue;
    const bool started = context_.getSessionManager().sendRequest(std::move(request));

    if (!started) 
    {
        return;
    }

    workspacePage_ ->getViewportGather() ->requestRefresh();
}

void CTViewer::setOpacityValue(double opacityValue)//ui的value ->core
{
    if (!context_.hasData() || !std::isfinite(opacityValue)) {
        return;
    }

    HostViewSetRequest request;

    request.targetView.isViewRoleUsed = true;
    request.targetView.viewRole = HostRenderViewRole::Primary3D;
    request.opacity = opacityValue;
    const bool started = context_.getSessionManager().sendRequest(std::move(request));

    if (!started)
    {
        return;
    }

    workspacePage_->getViewportGather()->requestRefresh();
}

void CTViewer::startBoxCrop()
{
    closeMeasurementTools();
    if (!context_.hasData()) {
        statusBar()->showMessage(
            QStringLiteral("请先加载数据。"),
            3000);
        return;
    }

    if (!context_.getSessionManager().startBoxCrop()) {
        statusBar()->showMessage(
            QStringLiteral("框裁切未启动。"),
            3000);
        return;
    }

    workspacePage_->getViewportGather()->requestRefresh();
}

void CTViewer::startPlaneCrop()
{
    closeMeasurementTools();
    if (!context_.hasData()) {
        statusBar()->showMessage(
            QStringLiteral("请先加载数据。"),
            3000);
        return;
    }

    if (!context_.getSessionManager().startPlaneCrop()) {
        statusBar()->showMessage(
            QStringLiteral("平面裁切未启动。"),
            3000);
        return;
    }

    workspacePage_->getViewportGather()->requestRefresh();
}

void CTViewer::updateCropTree()
{
    if (!workspacePage_) {
        return;
    }

    workspacePage_->getSceneTreePanel()->setCropTreeState(context_.getSessionManager().getCropTreeState());
    updateSceneTree();
}

void CTViewer::handleCropBuildFinished(
    bool isSuccess,
    QString message)
{
    const int sourceVolumeId = cropSourceVolumeId_;
    cropSourceVolumeId_ = 0;
    if (!isSuccess) {
        cropWindowLevels_ = {};
        statusBar()->showMessage(message, 5000);
        return;
    }
    closeMeasurementTools();
    auto& volumes = context_.getVolumeManager();
    volumes.setActiveVolumeid(0);
    QString captureError;
    const auto captured = context_.getSessionManager().capturedVolumeSnapshot(&captureError);

    if (!captured) {
        qDebug() << "[VolumeCapture] B failed:" << captureError;
    }
    else {
        latestCroppedVolumeId_ = volumes.addVolume(QStringLiteral("裁切体积 %1").arg(volumes.getVolumes().size() + 1), captured, sourceVolumeId);
        volumes.setActiveVolumeid(latestCroppedVolumeId_);
        const auto& b = captured;
        qDebug() << "[VolumeCapture] B saved"
            << "sourceVolumeId=" << sourceVolumeId
            << "version=" << b->binding->revision
            << "dims=" << b->image->GetDimensions()[0] << b->image->GetDimensions()[1] << b->image->GetDimensions()[2]
            << "hasMask=" << (b->validityMask != nullptr)
            << "image=" << static_cast<const void*>(b->image.GetPointer());
    }

	auto& sessionManager = context_.getSessionManager();

    for (int i = 0; i < 3; ++i)
    {
		const auto role = SliceRoles[i];
		HostViewResetRequest req;
        req.targetView.isViewRoleUsed = true;
        req.targetView.viewRole = role;
        sessionManager.sendRequest(std::move(req));     

        HostViewSetRequest setRequest;
        setRequest.targetView.isViewRoleUsed = true;
        setRequest.targetView.viewRole = role;
        setRequest.windowLevel = cropWindowLevels_[i];
        sessionManager.sendRequest(std::move(setRequest));
    }

    cropWindowLevels_ = {};
    updateSceneTree();
    bindMeasurements();

    workspacePage_->getViewportGather()->requestRefresh();
}

void CTViewer::activateVolume(int volumeId)
{
    if (volumeActivationBusy_) return;
    auto& volumes = context_.getVolumeManager();
    if (!context_.hasData() || volumeId == 0 || !volumes.getVolumes().count(volumeId)) return;
    if (volumeId == volumes.getActiveVolumeid()) return;
    if (context_.getSessionManager().getCropTreeState().isBuilding) return;
    closeMeasurementTools();
    saveActiveVolumeViewState();
    const QString name = volumes.getVolume(volumeId).name;
    volumeActivationBusy_ = true;
    setEnabled(false);

    struct ActivationState {
        DataRevisionRef revision;
        DataBindingRevision binding = 0;
        bool submitted = false;
        bool committed = false;
        std::optional<HostResult> result;
        std::map<std::string, std::uint64_t> renderTargets;
        QElapsedTimer elapsed;
    };
    auto activation = std::make_shared<ActivationState>();
    activation->elapsed.start();
    auto* timer = new QTimer(this);
    timer->setInterval(50);
    connect(timer, &QTimer::timeout, this, [this, timer, activation, name, volumeId] {
        if (isClosing_) { timer->stop(); timer->deleteLater(); volumeActivationBusy_ = false; return; }
        auto& session = context_.getSessionManager();
        const auto finish = [this, timer](const QString& message, bool restoreMeasurements) {
            timer->stop();
            timer->deleteLater();
            volumeActivationBusy_ = false;
            setEnabled(true);
            if (restoreMeasurements) bindMeasurements();
            workspacePage_->getViewportGather()->requestRefresh();
            if (!message.isEmpty()) QMessageBox::warning(this, QStringLiteral("体积切换未完成"), message);
        };
        QString report;
        if (!activation->submitted) {
            if (activation->elapsed.elapsed() >= 30000) {
                finish(QStringLiteral("等待当前交互结束超时，已保留当前体积。"), true);
                return;
            }
            auto& record = context_.getVolumeManager().getVolume(volumeId);
            DataBindingRevision binding = 0;
            bool isPending = false;
            if (!session.prepareVolumeActivation(record, binding, &report, &isPending)) {
                if (isPending) return;
                finish(report, true);
                return;
            }
            if (binding == std::numeric_limits<DataBindingRevision>::max()) {
                finish(QStringLiteral("数据绑定版本已耗尽。"), true);
                return;
            }
            activation->revision = record.sdkSwitch;
            activation->binding = binding + 1;
            activation->submitted = true;
            HostLoadActivationRequest request;
            request.dataRevision = activation->revision;
            request.expectedBindingRevision = binding;
            QPointer<CTViewer> self(this);
            QPointer<QTimer> pendingTimer(timer);
            const bool accepted = session.sendRequest(std::move(request),
                [self, pendingTimer, activation](HostResult result) {
                    if (!self || self->isClosing_ || !pendingTimer || !pendingTimer->isActive()) return;
                    activation->committed = result.isSucceeded;
                    if (result.isSucceeded) {
                        QString detail;
                        (void)self->context_.getSessionManager().areRenderViewsSynchronized(
                            activation->revision, activation->binding, activation->renderTargets, &detail);
                        if (activation->renderTargets.size() != 4) {
                            result.isSucceeded = false;
                            result.message = detail.toStdString();
                        }
                    }
                    activation->result = std::move(result);
                });
            if (!self || self->isClosing_) return;
            if (!accepted) {
                finish(QStringLiteral("SDK 未接纳体积激活请求，已保留当前体积。"), true);
                return;
            }
            workspacePage_->getViewportGather()->requestRefresh();
            return;
        }

        if (!activation->result) {
            if (activation->elapsed.elapsed() < 30000) return;
            session.clearSession();
            finish(session.getState() == SessionManager::State::Empty
                ? QStringLiteral("体积激活超时，SDK 请求已取消，请重新加载。")
                : QStringLiteral("体积激活超时，SDK 仍在停止，请关闭后重试。"), false);
            return;
        }
        if (!activation->result->isSucceeded) {
            if (activation->committed) {
                context_.getVolumeManager().setActiveVolumeid(0);
                updateSceneTree();
            }
            finish(activation->result->message.empty()
                ? QStringLiteral("SDK 未能完成体积激活，已保留现有数据。")
                : QString::fromStdString(activation->result->message), !activation->committed);
            return;
        }

        const bool synchronized = session.areRenderViewsSynchronized(
            activation->revision, activation->binding, activation->renderTargets, &report);
        if (!synchronized && activation->elapsed.elapsed() < 30000) return;
        timer->stop();
        timer->deleteLater();
        volumeActivationBusy_ = false;
        setEnabled(true);
        context_.getVolumeManager().setActiveVolumeid(volumeId);
        updateSceneTree();
        QString cleanup;
        const bool toolsReady = session.finishVolumeActivation(&cleanup);
        qDebug() << "[VolumeSwitch] activated" << name << "binding=" << activation->binding << report;
        statusBar()->showMessage(toolsReady
            ? QStringLiteral("已切换到 %1").arg(name)
            : QStringLiteral("已切换到 %1，正在清理旧裁切工具。").arg(name), 5000);
        if (!synchronized) {
            QMessageBox::warning(this, QStringLiteral("画面仍在更新"),
                QStringLiteral("体积选择已切换，部分画面尚未完成绘制。%1").arg(report));
        }
    });
    timer->start();
}

void CTViewer::setOpenProgressDialog(const QString& text, const QString& title)
{   
    setCloseProgressDialog();

    ProgressDialog_ = new QProgressDialog(
        text,
        QString(),
        0,
        0,
        this);

    ProgressDialog_->setWindowTitle(title);
    ProgressDialog_->setWindowModality(Qt::ApplicationModal);
    ProgressDialog_->setMinimumDuration(0);
    ProgressDialog_->setAutoClose(false);
    ProgressDialog_->setAutoReset(false);
    ProgressDialog_->setCancelButton(nullptr);
    ProgressDialog_->setRange(0, 0);
    ProgressDialog_->show();
}

void CTViewer::setCloseProgressDialog()
{
    if (!ProgressDialog_) {
        return;
    }

    ProgressDialog_->close();
    ProgressDialog_.clear();
}

void CTViewer::handleSessionChanged(
    SessionManager::State state)
{
    if (state != SessionManager::State::Ready) {
        closeMeasurementTools();
        context_.getVolumeManager().setActiveVolumeid(0);
    }
    if (workspacePage_) {
        workspacePage_->setDataState(
            state == SessionManager::State::Ready,
            context_.getSessionManager().getSourcePath());
        updateCropTree();
    }

    if (!tabBar_) {
        return;
    }

    applyUiState(buildUiState(tabBar_->currentIndex()));
}

void CTViewer::handleLoadFinished(
    bool issucc,
    QString message)
{
    setCloseProgressDialog();
    bool isDocuOpen = fileHasData_;

    if (!issucc) {
        if (isDocuOpen) {
			pageDocument_->notifyFail(message.isEmpty() ? QStringLiteral("加载失败，请检查输入参数。") : message);
        }
        return;
    }

    HostViewTarget target;
    target.isViewRoleUsed = true;
    target.viewRole = HostRenderViewRole::Primary3D;
    const auto state = context_.getSessionManager().getRenderViewState(target);

    if (state) {
        workspacePage_->getRenderPanel()->setRenderMode(state->viewMode);
    }

    auto& volumes = context_.getVolumeManager();
    volumes.setActiveVolumeid(0);
    originVolumeId_ = 0;
    latestCroppedVolumeId_ = 0;
    cropSourceVolumeId_ = 0;
    QString err;
    const auto original = context_.getSessionManager().capturedVolumeSnapshot(&err);

    if (!original) {
        qWarning() << "[volumeCaptured] a failed" << err;
    }
    else {
        // 登记同一份独立归档，不再捕获或复制一份体积。
        originVolumeId_ = volumes.addVolume(QStringLiteral("原始体积 %1").arg(volumes.getVolumes().size() + 1), original);
        volumes.setActiveVolumeid(originVolumeId_);
        //const auto& a = original;
        //qDebug() << "[VolumeCaptured] A saved"
        //    << "version=" << a->binding->revision
        //    << "dims=" << a->image->GetDimensions()[0] << a->image->GetDimensions()[1] << a->image->GetDimensions()[2]
        //    << "hasMask=" << (a->validityMask != nullptr)
        //    << "image=" << static_cast<void*>(a->image.GetPointer());
    }

    updateSceneTree();
    bindMeasurements();

    if (isDocuOpen) {
        pageDocument_->closeOpenDialog();
    }

    HostVisibilityParams p;
    p.isCrosshairVisible = false;
    setVisibility(std::move(p));
    setvolumeQuality(HostVolumeQuality::High);
    
    auto* viewport = workspacePage_->getViewportGather();
    viewport->requestRefresh();

    if (tabBar_->currentIndex() == TabIndex::File)
    {
        tabBar_->setCurrentIndex(TabIndex::Start);
        return;
    }
}

void CTViewer::closeMeasurementTools()
{
    if (measurementDock_) measurementDock_->hide();
    if (measurementPanel_) measurementPanel_->Bind({});
    if (!context_.getSessionManager().unbindMeasurements()) statusBar()->showMessage(QStringLiteral("测量交互尚未释放，请稍后重试。"), 4000);
}

void CTViewer::bindMeasurements()
{
    auto& volumes = context_.getVolumeManager();
    const int id = volumes.getActiveVolumeid();
    if (id != 0 && context_.hasData()) {
        if (!context_.getSessionManager().bindMeasurements(volumes.getVolume(id).measurements))
            std::cout << "绑定测量数据失败。" << std::endl;
    }
}

void CTViewer::updateSceneTree()
{
    if (!workspacePage_) return;
    auto& volumes = context_.getVolumeManager();
    std::vector<SceneNode> nodes;
    for (const auto& entry : volumes.getVolumes()) {
        const auto& volume = entry.second;
        const QString key = QStringLiteral("volume:%1").arg(volume.id);
        SceneNode parent;
        parent.key = key;
        parent.name = volume.name;
        parent.kind = SceneNodeKind::Volume;
        parent.volumeId = volume.id;
        parent.active = volume.id == volumes.getActiveVolumeid();
        parent.canActivate = true;
        nodes.push_back(std::move(parent));
        if (!measurementSubscriptions_.count(volume.id)) {
            const auto observer = volume.measurements->Subscribe([this](measure::MeasurementSession::Change change) {
                if (change == measure::MeasurementSession::Change::Objects) QTimer::singleShot(0, this, &CTViewer::updateSceneTree);
            });
            measurementSubscriptions_.emplace(volume.id, observer);
        }
        for (const auto& entity : volume.measurements->Entities()) {
            SceneNode node;
            node.key = key + QStringLiteral("/measurement:%1").arg(qulonglong(entity.id));
            node.parentKey = key;
            node.name = QString::fromUtf8(entity.name.c_str());
            node.detail = QString::fromUtf8(measure::FormatMeasurementLabel(entity.result).c_str());
            node.kind = SceneNodeKind::Measurement;
            node.volumeId = volume.id;
            node.objectId = entity.id;
            node.visible = entity.visible;
            node.canActivate = node.canRename = node.canCheck = node.canRemove = true;
            nodes.push_back(std::move(node));
        }
    }
    const auto crop = context_.getSessionManager().getCropTreeState();
    const int active = volumes.getActiveVolumeid();
    if (active != 0 && crop.isCropping) {
        const QString key = QStringLiteral("volume:%1/crop-edit").arg(active);
        SceneNode group;
        group.key = key;
        group.parentKey = QStringLiteral("volume:%1").arg(active);
        group.name = QStringLiteral("当前裁切编辑记录");
        group.volumeId = active;
        nodes.push_back(std::move(group));
        for (const auto& record : crop.items) {
            SceneNode node;
            node.key = key + QStringLiteral("/%1").arg(qulonglong(record.nodeId));
            node.parentKey = key;
            node.name = record.text;
            node.kind = SceneNodeKind::CropHistory;
            node.volumeId = active;
            node.objectId = record.nodeId;
            node.active = record.isCurrent;
            node.canActivate = record.isSelectable;
            nodes.push_back(std::move(node));
        }
    }
    workspacePage_->getSceneTreePanel()->setSceneNodes(nodes);
}

void CTViewer::saveActiveVolumeViewState()
{
    auto& volumes = context_.getVolumeManager();
    const int activeId = volumes.getActiveVolumeid();
    if (activeId == 0) return;
    auto& record = volumes.getVolume(activeId);
    for (int i = 0; i < 3; ++i) {
        HostViewTarget target;
        target.isViewRoleUsed = true;
        target.viewRole = SliceRoles[i];
        if (const auto state = context_.getSessionManager().getRenderViewState(target)) {
            record.windowLevels[i] = state->windowLevel;
            record.cursorWorld = state->cursorWorld;
        }
    }
}

void CTViewer::restoreActiveVolumeViewState()
{
    auto& volumes = context_.getVolumeManager();
    const auto& record = volumes.getVolume(volumes.getActiveVolumeid());
    auto& session = context_.getSessionManager();
    for (int i = 0; i < 3; ++i) {
        if (!record.windowLevels[i]) continue;
        HostViewSetRequest request;
        request.targetView.isViewRoleUsed = true;
        request.targetView.viewRole = SliceRoles[i];
        request.windowLevel = record.windowLevels[i];
        session.sendRequest(std::move(request));
    }
    if (record.cursorWorld) {
        HostSessionSetRequest request;
        request.cursor = HostCursorParams{*record.cursorWorld, -1};
        session.sendRequest(std::move(request));
    }
    session.RequestRender();
}
