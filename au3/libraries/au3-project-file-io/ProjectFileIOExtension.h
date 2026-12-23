/*  SPDX-License-Identifier: GPL-2.0-or-later */
/*!********************************************************************

  mixo: A Digital Audio Editor

  ProjectFileIOExtension.h

  Dmitry Vedenko

**********************************************************************/
#pragma once

#include <functional>
#include <string>

class MixoProject;
class ProjectSerializer;

using ProjectSaveCallback
    =std::function<bool (const std::string& path, bool nameChanged)>;

//! Action the ProjectManager should take after the save hooks were called
enum class OnSaveAction
{
    //! Save was handled by the extension
    Handled,
    //! Save was cancelled by the extension
    Cancelled,
    //! Save was not handled by the extension
    Continue
};

//! Action the ProjectManager should take after the close hooks were called
enum class OnCloseAction
{
    //! Extension vetoed the close
    Veto,
    //! Extension did not veto the close
    Continue
};

//! Action the ProjectManager should take after the open hooks were called
enum class OnOpenAction
{
    //! Open was cancelled by the extension
    Cancel,
    //! ProjectManager should continue with the open
    Continue
};

//! Set of hooks for project file I/O
class PROJECT_FILE_IO_API ProjectFileIOExtension /* not final */
{
public:
    virtual ~ProjectFileIOExtension();

    //! This hook is called before the project is opened
    virtual OnOpenAction
    OnOpen(MixoProject& project, const std::string& path) = 0;
    //! This hook is called after the project is loaded
    virtual void OnLoad(MixoProject& project)             = 0;
    //! This hook is called before the project is saved
    virtual OnSaveAction OnSave(
        MixoProject& project, const ProjectSaveCallback& projectSaveCallback)      = 0;
    //! This hook is called before the project is closed
    virtual OnCloseAction OnClose(MixoProject& project) = 0;
    //! This hook is called after the project blob is saved
    virtual void OnUpdateSaved(
        MixoProject& project, const ProjectSerializer& serializer) = 0;
};

//! Extension registry for project file I/O extensions
struct PROJECT_FILE_IO_API ProjectFileIOExtensionRegistry final
{
    struct PROJECT_FILE_IO_API Extension final
    {
        explicit Extension(ProjectFileIOExtension& extension);
    };

    static OnOpenAction
    OnOpen(MixoProject& project, const std::string& path);
    static void OnLoad(MixoProject& project);
    static OnSaveAction OnSave(
        MixoProject& project, const ProjectSaveCallback& projectSaveCallback);
    static OnCloseAction OnClose(MixoProject& project);
    static void
    OnUpdateSaved(MixoProject& project, const ProjectSerializer& serializer);
};
