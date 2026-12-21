#pragma once

#include "MVVCVTK/SPI/Interaction/InteractionTypes.h"

class vtkRenderer;

namespace measure {

class MeasureViewAdapter;

class MeasurementZoomHandler final {
public:
    MeasurementZoomHandler(
        MeasureViewAdapter* adapter,
        vtkRenderer* renderer);

    InteractionResult Send(const InteractionEvent& event);

private:
    MeasureViewAdapter* m_adapter = nullptr;
    vtkRenderer* m_renderer = nullptr;
    bool m_zooming = false;
    int m_lastY = 0;
};

} 
