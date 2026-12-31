#pragma once

#include "c_ui/context/SessionManager.h"
#include "c_ui/context/VolumeManager.h"

class AppContext
{
public:
    SessionManager& getSessionManager()
    {
        return sessionManager_;
    }

    const SessionManager& getSessionManager() const
    {
        return sessionManager_;
    }

    VolumeManager& getVolumeManager()
    {
        return volumeManager_;
    }

    const VolumeManager& getVolumeManager() const
    {
        return volumeManager_;
    }

    bool hasData() const
    {
        return sessionManager_.gethasData();
    }

private:
    SessionManager sessionManager_;
    VolumeManager volumeManager_;
};