/*
 * mixo: A Digital Audio Editor
 */
#include "SavedMasterEffectList.h"
#include "au3-project/Project.h"

SavedMasterEffectList::SavedMasterEffectList(MixoProject& project)
    : m_project(project)
{
    UpdateCopy();
}

void SavedMasterEffectList::UpdateCopy()
{
    mLastSavedList = std::make_unique<RealtimeEffectList>(RealtimeEffectList::Get(m_project));
}

static const MixoProject::AttachedObjects::RegisteredFactory key2{
    [](MixoProject& project)
    {
        return std::make_shared<SavedMasterEffectList>(project);
    } };

SavedMasterEffectList& SavedMasterEffectList::Get(MixoProject& project)
{
    return project.AttachedObjects::Get<SavedMasterEffectList>(key2);
}

const SavedMasterEffectList& SavedMasterEffectList::Get(const MixoProject& project)
{
    return Get(const_cast<MixoProject&>(project));
}

RealtimeEffectList& SavedMasterEffectList::List()
{
    return *mLastSavedList;
}

const RealtimeEffectList& SavedMasterEffectList::List() const
{
    return *mLastSavedList;
}
