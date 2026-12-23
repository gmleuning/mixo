/**********************************************************************

  mixo: A Digital Audio Editor

  PlotSpectrumBase.h

  Dominic Mazzoni
  Matthieu Hodgkinson split from FreqWindow.h

**********************************************************************/
#pragma once

#include "au3-utility/MemoryX.h"
#include "au3-fft/SpectrumAnalyst.h"
#include <memory>

class MixoProject;

class BUILTIN_EFFECTS_API PlotSpectrumBase
{
public:
    PlotSpectrumBase(MixoProject& project);

protected:
    bool GetAudio();

    MixoProject* mProject;
    std::unique_ptr<SpectrumAnalyst> mAnalyst;

    bool mDrawGrid;
    int mSize;
    SpectrumAnalyst::Algorithm mAlg;
    int mFunc;
    int mAxis;
    int dBRange;
    double mRate;
    size_t mDataLen;
    ArrayOf<float> mData;
    size_t mWindowSize;
};
