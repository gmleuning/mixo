/*
 * mixo: A Digital Audio Editor
 */
#pragma once

#include "au3-registries/ClientData.h"
#include "RealtimeEffectList.h"
#include <memory>

class MixoProject;
class RealtimeEffectList;

class SavedMasterEffectList final : public ClientData::Base
{
public:
    SavedMasterEffectList(MixoProject& project);

    static SavedMasterEffectList& Get(MixoProject& project);
    static const SavedMasterEffectList& Get(const MixoProject& project);

    void UpdateCopy();
    RealtimeEffectList& List();
    const RealtimeEffectList& List() const;

private:

    MixoProject& m_project;
    std::unique_ptr<RealtimeEffectList> mLastSavedList;
};
