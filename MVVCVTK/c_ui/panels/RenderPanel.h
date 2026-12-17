#pragma once

#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QSlider>
#include <QWidget>

#include "MVVCVTK/API/Host/Types/HostValueTypes.h"

class RenderPanel : public QWidget
{
    Q_OBJECT
public:
    explicit RenderPanel(QWidget* parent = nullptr);
    ~RenderPanel() override;
	double getopacityValue() const 
    {
        return opacitySlider_->value() / 100.0; 
    }
	void setRenderMode(HostRenderMode mode);
    void setIsoValue(double isovalue, double scalarMin, double scalarMax);
    void setOpacityValue(double opacity);
	void clearIsoValue();
  
signals:
    void primary3DModeRequested(HostRenderMode mode,HostVisibilityParams visibility);
    void visibilityRequested(HostVisibilityParams visibility);
    void isoValueRequested(double value);
    void volumeQualityRequested(HostVolumeQuality quality);
    void opacityValueRequested(double value);

private:
    void setConnect();

private:
    QLabel* isoValueLabel_ = nullptr;
    QLabel* opacityValueLabel_ = nullptr;
    QSlider* isoSlider_ = nullptr;
    QSlider* opacitySlider_ = nullptr;
    QComboBox* renderMode_ = nullptr;
    QComboBox* volumeQuality_ = nullptr;
    QCheckBox* mprPlanesToggle_ = nullptr;
    QCheckBox* crosshairToggle_ = nullptr;

private:
    double isoValue_ = 0.0;
    double scalarMin_ = 0.0;
    double scalarMax_ = 0.0;
    bool hasIsoState_ = false;
 /*   double windowWidth_ = 400.0;
    double windowCenter_ = 40.0;
    double windowWidthMin_ = 0.01;
    double windowWidthMax_ = 1.0;
    double windowCenterMin_ = 0.0;
    double windowCenterMax_ = 1.0;
    bool hasData_ = false;
    bool hasWindowLevelState_ = false;*/
};
