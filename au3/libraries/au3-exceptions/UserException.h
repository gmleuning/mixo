/*!
 @file UserException.h
 @brief An MixoException with no visible message

 Created by Paul Licameli on 11/27/16.

*/

#ifndef __MIXO_USER_EXCEPTION__
#define __MIXO_USER_EXCEPTION__

#include "MixoException.h"

//! Can be thrown when user cancels operations, as with a progress dialog.  Delayed handler does nothing
/*! This class does not inherit from MessageBoxException. */
class EXCEPTIONS_API UserException final : public MixoException
{
public:
    UserException() {}

    ~UserException() override;

    void DelayedHandlerAction() override;

    using ProgressReporter = std::function<void (double)>;

    //! A frequently useful convenience wraps a lambda and may throw this type
    static void WithCancellableProgress(
        std::function<void(const ProgressReporter&)> action, TranslatableString title, TranslatableString message);
};

#endif
