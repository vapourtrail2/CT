#pragma once

class QAction;
class QObject;

struct MainWindowActions
{
    explicit MainWindowActions(QObject& owner);

    QAction* openRaw = nullptr;
    QAction* openReconstruction = nullptr;
    QAction* openIncrementalReconstruction = nullptr;
    QAction* saveImage = nullptr;
    QAction* saveSliceStack = nullptr;
    QAction* cropPlane = nullptr;
    QAction* cropBox = nullptr;
    QAction* openMeasurement = nullptr;
    QAction* openGapAnalysis = nullptr;
};