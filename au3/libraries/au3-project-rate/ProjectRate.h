/*!********************************************************************

mixo: A Digital Audio Editor

@file ProjectRate.h
@brief an object holding per-project preferred sample rate

Paul Licameli split from ProjectSettings.h

**********************************************************************/

#ifndef __MIXO_PROJECT_RATE__
#define __MIXO_PROJECT_RATE__

class MixoProject;

#include "au3-registries/ClientData.h"
#include "au3-utility/Observer.h"

///\brief Holds project sample rate
class PROJECT_RATE_API ProjectRate final : public ClientData::Base, public Observer::Publisher<double>
{
public:
    static ProjectRate& Get(MixoProject& project);
    static const ProjectRate& Get(const MixoProject& project);

    explicit ProjectRate(MixoProject& project);
    ProjectRate(const ProjectRate&) = delete;
    ProjectRate& operator=(const ProjectRate&) = delete;

    void SetRate(double rate);
    double GetRate() const;

private:
    double mRate;
};

#endif
