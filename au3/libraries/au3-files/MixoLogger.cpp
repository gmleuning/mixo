/**********************************************************************

  mixo: A Digital Audio Editor

  MixoLogger.cpp

******************************************************************//**

\class MixoLogger
\brief MixoLogger is a thread-safe logger class

Provides thread-safe logging based on the wxWidgets log facility.

*//*******************************************************************/

#include "MixoLogger.h"

#include "au3-strings/Internat.h"
#include "au3-utility/MemoryX.h"

#include <memory>
#include <mutex>
#include <wx/ffile.h>
#include <wx/log.h>
#include <wx/tokenzr.h>

//
// MixoLogger class
//
// By providing an mixo specific logging class, it can be made thread-safe and,
//     as such, can be used by the ever growing threading within mixo.
//

MixoLogger* MixoLogger::Get()
{
    static std::once_flag flag;
    std::call_once(flag, []{
        // wxWidgets will clean up the logger for the main thread, so we can say
        // safenew.  See:
        // http://docs.wxwidgets.org/3.0/classwx_log.html#a2525bf54fa3f31dc50e6e3cd8651e71d
        std::unique_ptr < wxLog > // DELETE any previous logger
        { wxLog::SetActiveTarget(safenew MixoLogger) };
    });

    // Use dynamic_cast so that we get a NULL ptr in case our logger
    // is no longer the target.
    return dynamic_cast<MixoLogger*>(wxLog::GetActiveTarget());
}

MixoLogger::MixoLogger()
    :  wxEvtHandler(),
    wxLog()
{
    mUpdated = false;
}

MixoLogger::~MixoLogger()  = default;

void MixoLogger::Flush()
{
    if (mUpdated && mListener && mListener()) {
        mUpdated = false;
    }
}

auto MixoLogger::SetListener(Listener listener) -> Listener
{
    auto result = std::move(mListener);
    mListener = std::move(listener);
    return result;
}

void MixoLogger::DoLogText(const wxString& str)
{
    if (!wxIsMainThread()) {
        wxMutexGuiEnter();
    }

    if (mBuffer.empty()) {
        wxString stamp;

        TimeStamp(&stamp);

        mBuffer << stamp << _TS("mixo ") << MIXO_VERSION_STRING << wxT("\n");
    }

    mBuffer << str << wxT("\n");

    mUpdated = true;

    Flush();

    if (!wxIsMainThread()) {
        wxMutexGuiLeave();
    }
}

bool MixoLogger::SaveLog(const wxString& fileName) const
{
    wxFFile file(fileName, wxT("w"));

    if (file.IsOpened()) {
        file.Write(mBuffer);
        file.Close();
        return true;
    }

    return false;
}

bool MixoLogger::ClearLog()
{
    mBuffer = wxEmptyString;
    DoLogText(wxT("Log Cleared."));

    return true;
}

wxString MixoLogger::GetLog(int count)
{
    if (count == 0) {
        return mBuffer;
    }

    wxString buffer;

    auto lines = wxStringTokenize(mBuffer, wxT("\r\n"), wxTOKEN_RET_DELIMS);
    for (int index = lines.size() - 1; index >= 0 && count > 0; --index, --count) {
        buffer.Prepend(lines[index]);
    }

    return buffer;
}
