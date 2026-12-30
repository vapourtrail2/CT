#include "MainWindowActions.h"

#include <QAction>
#include <QKeySequence>
#include <QString>

namespace {
    QAction* makeAction(QObject& owner, const char* id, const QString& text)
    {
        auto* action = new QAction(text, &owner);
        action->setObjectName(QString::fromLatin1(id));
        return action;
    }
}

MainWindowActions::MainWindowActions(QObject& owner)
{
    openRaw = makeAction(owner, "openRaw", QStringLiteral("打开"));
    openRaw->setShortcut(QKeySequence::Open);
    openRaw->setAutoRepeat(false);
    openReconstruction = makeAction(owner, "openReconstruction", QStringLiteral("CT重建"));
    openIncrementalReconstruction = makeAction(owner, "openIncrementalReconstruction", QStringLiteral("增量CT重建"));
    saveImage = makeAction(owner, "saveImage", QStringLiteral("保存图像"));
    saveSliceStack = makeAction(owner, "saveSliceStack", QStringLiteral("保存影片/图像堆栈"));
    cropPlane = makeAction(owner, "cropPlane", QStringLiteral("裁剪平面"));
    cropBox = makeAction(owner, "cropBox", QStringLiteral("裁剪框"));
    openMeasurement = makeAction(owner, "openMeasurement", QStringLiteral("测量"));
    openGapAnalysis = makeAction(owner, "openGapAnalysis", QStringLiteral("孔隙分析"));

    //窗口刚创建时暂无数据
    saveImage->setEnabled(false);
    saveSliceStack->setEnabled(false);
    cropPlane->setEnabled(false);
    cropBox->setEnabled(false);
    openMeasurement->setEnabled(false);
    openGapAnalysis->setEnabled(false);
}