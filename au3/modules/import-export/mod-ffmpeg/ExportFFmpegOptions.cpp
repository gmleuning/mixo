/**********************************************************************

   mixo: A Digital Audio Editor

   ExportFFmpegOptions.cpp

   Audacity(R) is copyright (c) 1999-2010 Audacity Team.
   License: GPL v2 or later.  See License.txt.

   LRN

   Vitaly Sverchinsky split from ExportFFmpegDialogs.cpp

**********************************************************************/

#include "ExportFFmpegOptions.h"

#include "FFmpegPresets.h"
#include "FFmpegDefines.h"
#include "au3-preferences/Prefs.h"

/// Format-codec compatibility list
/// Must end with NULL entry
CompatibilityEntry ExportFFmpegOptions::CompatibilityList[] =
{
    { wxT("adts"), MIXO_AV_CODEC_ID_AAC },

    { wxT("aiff"), MIXO_AV_CODEC_ID_PCM_S16BE },
    { wxT("aiff"), MIXO_AV_CODEC_ID_PCM_S8 },
    { wxT("aiff"), MIXO_AV_CODEC_ID_PCM_S24BE },
    { wxT("aiff"), MIXO_AV_CODEC_ID_PCM_S32BE },
    { wxT("aiff"), MIXO_AV_CODEC_ID_PCM_ALAW },
    { wxT("aiff"), MIXO_AV_CODEC_ID_PCM_MULAW },
    { wxT("aiff"), MIXO_AV_CODEC_ID_MACE3 },
    { wxT("aiff"), MIXO_AV_CODEC_ID_MACE6 },
    { wxT("aiff"), MIXO_AV_CODEC_ID_GSM },
    { wxT("aiff"), MIXO_AV_CODEC_ID_ADPCM_G726 },
    { wxT("aiff"), MIXO_AV_CODEC_ID_PCM_S16LE },
    { wxT("aiff"), MIXO_AV_CODEC_ID_ADPCM_IMA_QT },
    { wxT("aiff"), MIXO_AV_CODEC_ID_QDM2 },

    { wxT("amr"), MIXO_AV_CODEC_ID_AMR_NB },
    { wxT("amr"), MIXO_AV_CODEC_ID_AMR_WB },

    { wxT("asf"), MIXO_AV_CODEC_ID_PCM_S16LE },
    { wxT("asf"), MIXO_AV_CODEC_ID_PCM_U8 },
    { wxT("asf"), MIXO_AV_CODEC_ID_PCM_S24LE },
    { wxT("asf"), MIXO_AV_CODEC_ID_PCM_S32LE },
    { wxT("asf"), MIXO_AV_CODEC_ID_ADPCM_MS },
    { wxT("asf"), MIXO_AV_CODEC_ID_PCM_ALAW },
    { wxT("asf"), MIXO_AV_CODEC_ID_PCM_MULAW },
    { wxT("asf"), MIXO_AV_CODEC_ID_WMAVOICE },
    { wxT("asf"), MIXO_AV_CODEC_ID_ADPCM_IMA_WAV },
    { wxT("asf"), MIXO_AV_CODEC_ID_ADPCM_YAMAHA },
    { wxT("asf"), MIXO_AV_CODEC_ID_TRUESPEECH },
    { wxT("asf"), MIXO_AV_CODEC_ID_GSM_MS },
    { wxT("asf"), MIXO_AV_CODEC_ID_ADPCM_G726 },
    //{ wxT("asf"), MIXO_AV_CODEC_ID_MP2 }, Bug 59
    { wxT("asf"), MIXO_AV_CODEC_ID_MP3 },
#if LIBAVCODEC_VERSION_MAJOR < 58
    {
        wxT("asf"), MIXO_AV_CODEC_ID_VOXWARE
    },
#endif
    {
        wxT("asf"), MIXO_AV_CODEC_ID_AAC
    },
    { wxT("asf"), MIXO_AV_CODEC_ID_WMAV1 },
    { wxT("asf"), MIXO_AV_CODEC_ID_WMAV2 },
    { wxT("asf"), MIXO_AV_CODEC_ID_WMAPRO },
    { wxT("asf"), MIXO_AV_CODEC_ID_ADPCM_CT },
    { wxT("asf"), MIXO_AV_CODEC_ID_ATRAC3 },
    { wxT("asf"), MIXO_AV_CODEC_ID_IMC },
    { wxT("asf"), MIXO_AV_CODEC_ID_AC3 },
    { wxT("asf"), MIXO_AV_CODEC_ID_DTS },
    { wxT("asf"), MIXO_AV_CODEC_ID_FLAC },
    { wxT("asf"), MIXO_AV_CODEC_ID_ADPCM_SWF },
    { wxT("asf"), MIXO_AV_CODEC_ID_VORBIS },

    { wxT("au"), MIXO_AV_CODEC_ID_PCM_MULAW },
    { wxT("au"), MIXO_AV_CODEC_ID_PCM_S8 },
    { wxT("au"), MIXO_AV_CODEC_ID_PCM_S16BE },
    { wxT("au"), MIXO_AV_CODEC_ID_PCM_ALAW },

    { wxT("avi"), MIXO_AV_CODEC_ID_PCM_S16LE },
    { wxT("avi"), MIXO_AV_CODEC_ID_PCM_U8 },
    { wxT("avi"), MIXO_AV_CODEC_ID_PCM_S24LE },
    { wxT("avi"), MIXO_AV_CODEC_ID_PCM_S32LE },
    { wxT("avi"), MIXO_AV_CODEC_ID_ADPCM_MS },
    { wxT("avi"), MIXO_AV_CODEC_ID_PCM_ALAW },
    { wxT("avi"), MIXO_AV_CODEC_ID_PCM_MULAW },
    { wxT("avi"), MIXO_AV_CODEC_ID_WMAVOICE },
    { wxT("avi"), MIXO_AV_CODEC_ID_ADPCM_IMA_WAV },
    { wxT("avi"), MIXO_AV_CODEC_ID_ADPCM_YAMAHA },
    { wxT("avi"), MIXO_AV_CODEC_ID_TRUESPEECH },
    { wxT("avi"), MIXO_AV_CODEC_ID_GSM_MS },
    { wxT("avi"), MIXO_AV_CODEC_ID_ADPCM_G726 },
    // { wxT("avi"), MIXO_AV_CODEC_ID_MP2 }, //Bug 59
    { wxT("avi"), MIXO_AV_CODEC_ID_MP3 },
#if LIBAVCODEC_VERSION_MAJOR < 58
    {
        wxT("avi"), MIXO_AV_CODEC_ID_VOXWARE
    },
#endif
    {
        wxT("avi"), MIXO_AV_CODEC_ID_AAC
    },
    { wxT("avi"), MIXO_AV_CODEC_ID_WMAV1 },
    { wxT("avi"), MIXO_AV_CODEC_ID_WMAV2 },
    { wxT("avi"), MIXO_AV_CODEC_ID_WMAPRO },
    { wxT("avi"), MIXO_AV_CODEC_ID_ADPCM_CT },
    { wxT("avi"), MIXO_AV_CODEC_ID_ATRAC3 },
    { wxT("avi"), MIXO_AV_CODEC_ID_IMC },
    { wxT("avi"), MIXO_AV_CODEC_ID_AC3 },
    { wxT("avi"), MIXO_AV_CODEC_ID_DTS },
    { wxT("avi"), MIXO_AV_CODEC_ID_FLAC },
    { wxT("avi"), MIXO_AV_CODEC_ID_ADPCM_SWF },
    { wxT("avi"), MIXO_AV_CODEC_ID_VORBIS },

    { wxT("crc"), MIXO_AV_CODEC_ID_NONE },

    { wxT("dv"), MIXO_AV_CODEC_ID_PCM_S16LE },

    { wxT("ffm"), MIXO_AV_CODEC_ID_NONE },

    { wxT("flv"), MIXO_AV_CODEC_ID_MP3 },
    { wxT("flv"), MIXO_AV_CODEC_ID_PCM_S8 },
    { wxT("flv"), MIXO_AV_CODEC_ID_PCM_S16BE },
    { wxT("flv"), MIXO_AV_CODEC_ID_PCM_S16LE },
    { wxT("flv"), MIXO_AV_CODEC_ID_ADPCM_SWF },
    { wxT("flv"), MIXO_AV_CODEC_ID_AAC },
    { wxT("flv"), MIXO_AV_CODEC_ID_NELLYMOSER },

    { wxT("framecrc"), MIXO_AV_CODEC_ID_NONE },

    { wxT("gxf"), MIXO_AV_CODEC_ID_PCM_S16LE },

    { wxT("matroska"), MIXO_AV_CODEC_ID_PCM_S16LE },
    { wxT("matroska"), MIXO_AV_CODEC_ID_PCM_U8 },
    { wxT("matroska"), MIXO_AV_CODEC_ID_PCM_S24LE },
    { wxT("matroska"), MIXO_AV_CODEC_ID_PCM_S32LE },
    { wxT("matroska"), MIXO_AV_CODEC_ID_ADPCM_MS },
    { wxT("matroska"), MIXO_AV_CODEC_ID_PCM_ALAW },
    { wxT("matroska"), MIXO_AV_CODEC_ID_PCM_MULAW },
    { wxT("matroska"), MIXO_AV_CODEC_ID_WMAVOICE },
    { wxT("matroska"), MIXO_AV_CODEC_ID_ADPCM_IMA_WAV },
    { wxT("matroska"), MIXO_AV_CODEC_ID_ADPCM_YAMAHA },
    { wxT("matroska"), MIXO_AV_CODEC_ID_TRUESPEECH },
    { wxT("matroska"), MIXO_AV_CODEC_ID_GSM_MS },
    { wxT("matroska"), MIXO_AV_CODEC_ID_ADPCM_G726 },
    // { wxT("matroska"), MIXO_AV_CODEC_ID_MP2 }, // Bug 59
    { wxT("matroska"), MIXO_AV_CODEC_ID_MP3 },
#if LIBAVCODEC_VERSION_MAJOR < 58
    {
        wxT("matroska"), MIXO_AV_CODEC_ID_VOXWARE
    },
#endif
    {
        wxT("matroska"), MIXO_AV_CODEC_ID_AAC
    },
    { wxT("matroska"), MIXO_AV_CODEC_ID_WMAV1 },
    { wxT("matroska"), MIXO_AV_CODEC_ID_WMAV2 },
    { wxT("matroska"), MIXO_AV_CODEC_ID_WMAPRO },
    { wxT("matroska"), MIXO_AV_CODEC_ID_ADPCM_CT },
    { wxT("matroska"), MIXO_AV_CODEC_ID_ATRAC3 },
    { wxT("matroska"), MIXO_AV_CODEC_ID_IMC },
    { wxT("matroska"), MIXO_AV_CODEC_ID_AC3 },
    { wxT("matroska"), MIXO_AV_CODEC_ID_DTS },
    { wxT("matroska"), MIXO_AV_CODEC_ID_FLAC },
    { wxT("matroska"), MIXO_AV_CODEC_ID_ADPCM_SWF },
    { wxT("matroska"), MIXO_AV_CODEC_ID_VORBIS },

    { wxT("mmf"), MIXO_AV_CODEC_ID_ADPCM_YAMAHA },

    { wxT("mov"), MIXO_AV_CODEC_ID_PCM_S32BE }, //mov
    { wxT("mov"), MIXO_AV_CODEC_ID_PCM_S32LE },
    { wxT("mov"), MIXO_AV_CODEC_ID_PCM_S24BE },
    { wxT("mov"), MIXO_AV_CODEC_ID_PCM_S24LE },
    { wxT("mov"), MIXO_AV_CODEC_ID_PCM_S16BE },
    { wxT("mov"), MIXO_AV_CODEC_ID_PCM_S16LE },
    { wxT("mov"), MIXO_AV_CODEC_ID_PCM_S8 },
    { wxT("mov"), MIXO_AV_CODEC_ID_PCM_U8 },
    { wxT("mov"), MIXO_AV_CODEC_ID_PCM_MULAW },
    { wxT("mov"), MIXO_AV_CODEC_ID_PCM_ALAW },
    { wxT("mov"), MIXO_AV_CODEC_ID_ADPCM_IMA_QT },
    { wxT("mov"), MIXO_AV_CODEC_ID_MACE3 },
    { wxT("mov"), MIXO_AV_CODEC_ID_MACE6 },
    { wxT("mov"), MIXO_AV_CODEC_ID_MP3 },
    { wxT("mov"), MIXO_AV_CODEC_ID_AAC },
    { wxT("mov"), MIXO_AV_CODEC_ID_AMR_NB },
    { wxT("mov"), MIXO_AV_CODEC_ID_AMR_WB },
    { wxT("mov"), MIXO_AV_CODEC_ID_GSM },
    { wxT("mov"), MIXO_AV_CODEC_ID_ALAC },
    { wxT("mov"), MIXO_AV_CODEC_ID_QCELP },
    { wxT("mov"), MIXO_AV_CODEC_ID_QDM2 },
    { wxT("mov"), MIXO_AV_CODEC_ID_DVAUDIO },
    { wxT("mov"), MIXO_AV_CODEC_ID_WMAV2 },
    { wxT("mov"), MIXO_AV_CODEC_ID_ALAC },

    { wxT("mp4"), MIXO_AV_CODEC_ID_AAC },
    { wxT("mp4"), MIXO_AV_CODEC_ID_QCELP },
    { wxT("mp4"), MIXO_AV_CODEC_ID_MP3 },
    { wxT("mp4"), MIXO_AV_CODEC_ID_VORBIS },

    { wxT("psp"), MIXO_AV_CODEC_ID_AAC },
    { wxT("psp"), MIXO_AV_CODEC_ID_QCELP },
    { wxT("psp"), MIXO_AV_CODEC_ID_MP3 },
    { wxT("psp"), MIXO_AV_CODEC_ID_VORBIS },

    { wxT("ipod"), MIXO_AV_CODEC_ID_AAC },
    { wxT("ipod"), MIXO_AV_CODEC_ID_QCELP },
    { wxT("ipod"), MIXO_AV_CODEC_ID_MP3 },
    { wxT("ipod"), MIXO_AV_CODEC_ID_VORBIS },

    { wxT("3gp"), MIXO_AV_CODEC_ID_AAC },
    { wxT("3gp"), MIXO_AV_CODEC_ID_AMR_NB },
    { wxT("3gp"), MIXO_AV_CODEC_ID_AMR_WB },

    { wxT("3g2"), MIXO_AV_CODEC_ID_AAC },
    { wxT("3g2"), MIXO_AV_CODEC_ID_AMR_NB },
    { wxT("3g2"), MIXO_AV_CODEC_ID_AMR_WB },

    { wxT("mp3"), MIXO_AV_CODEC_ID_MP3 },

    { wxT("mpeg"), MIXO_AV_CODEC_ID_AC3 },
    { wxT("mpeg"), MIXO_AV_CODEC_ID_DTS },
    { wxT("mpeg"), MIXO_AV_CODEC_ID_PCM_S16BE },
    //{ wxT("mpeg"), MIXO_AV_CODEC_ID_MP2 },// Bug 59

    { wxT("vcd"), MIXO_AV_CODEC_ID_AC3 },
    { wxT("vcd"), MIXO_AV_CODEC_ID_DTS },
    { wxT("vcd"), MIXO_AV_CODEC_ID_PCM_S16BE },
    //{ wxT("vcd"), MIXO_AV_CODEC_ID_MP2 },// Bug 59

    { wxT("vob"), MIXO_AV_CODEC_ID_AC3 },
    { wxT("vob"), MIXO_AV_CODEC_ID_DTS },
    { wxT("vob"), MIXO_AV_CODEC_ID_PCM_S16BE },
    //{ wxT("vob"), MIXO_AV_CODEC_ID_MP2 },// Bug 59

    { wxT("svcd"), MIXO_AV_CODEC_ID_AC3 },
    { wxT("svcd"), MIXO_AV_CODEC_ID_DTS },
    { wxT("svcd"), MIXO_AV_CODEC_ID_PCM_S16BE },
    //{ wxT("svcd"), MIXO_AV_CODEC_ID_MP2 },// Bug 59

    { wxT("dvd"), MIXO_AV_CODEC_ID_AC3 },
    { wxT("dvd"), MIXO_AV_CODEC_ID_DTS },
    { wxT("dvd"), MIXO_AV_CODEC_ID_PCM_S16BE },
    //{ wxT("dvd"), MIXO_AV_CODEC_ID_MP2 },// Bug 59

    { wxT("nut"), MIXO_AV_CODEC_ID_PCM_S16LE },
    { wxT("nut"), MIXO_AV_CODEC_ID_PCM_U8 },
    { wxT("nut"), MIXO_AV_CODEC_ID_PCM_S24LE },
    { wxT("nut"), MIXO_AV_CODEC_ID_PCM_S32LE },
    { wxT("nut"), MIXO_AV_CODEC_ID_ADPCM_MS },
    { wxT("nut"), MIXO_AV_CODEC_ID_PCM_ALAW },
    { wxT("nut"), MIXO_AV_CODEC_ID_PCM_MULAW },
    { wxT("nut"), MIXO_AV_CODEC_ID_WMAVOICE },
    { wxT("nut"), MIXO_AV_CODEC_ID_ADPCM_IMA_WAV },
    { wxT("nut"), MIXO_AV_CODEC_ID_ADPCM_YAMAHA },
    { wxT("nut"), MIXO_AV_CODEC_ID_TRUESPEECH },
    { wxT("nut"), MIXO_AV_CODEC_ID_GSM_MS },
    { wxT("nut"), MIXO_AV_CODEC_ID_ADPCM_G726 },
    //{ wxT("nut"), MIXO_AV_CODEC_ID_MP2 },// Bug 59
    { wxT("nut"), MIXO_AV_CODEC_ID_MP3 },
 #if LIBAVCODEC_VERSION_MAJOR < 58
    {
        wxT("nut"), MIXO_AV_CODEC_ID_VOXWARE
    },
 #endif
    {
        wxT("nut"), MIXO_AV_CODEC_ID_AAC
    },
    { wxT("nut"), MIXO_AV_CODEC_ID_WMAV1 },
    { wxT("nut"), MIXO_AV_CODEC_ID_WMAV2 },
    { wxT("nut"), MIXO_AV_CODEC_ID_WMAPRO },
    { wxT("nut"), MIXO_AV_CODEC_ID_ADPCM_CT },
    { wxT("nut"), MIXO_AV_CODEC_ID_ATRAC3 },
    { wxT("nut"), MIXO_AV_CODEC_ID_IMC },
    { wxT("nut"), MIXO_AV_CODEC_ID_AC3 },
    { wxT("nut"), MIXO_AV_CODEC_ID_DTS },
    { wxT("nut"), MIXO_AV_CODEC_ID_FLAC },
    { wxT("nut"), MIXO_AV_CODEC_ID_ADPCM_SWF },
    { wxT("nut"), MIXO_AV_CODEC_ID_VORBIS },

    { wxT("ogg"), MIXO_AV_CODEC_ID_VORBIS },
    { wxT("ogg"), MIXO_AV_CODEC_ID_FLAC },
    { wxT("ogg"), MIXO_AV_CODEC_ID_OPUS },

    { wxT("ac3"), MIXO_AV_CODEC_ID_AC3 },

    { wxT("dts"), MIXO_AV_CODEC_ID_DTS },

    { wxT("flac"), MIXO_AV_CODEC_ID_FLAC },

    { wxT("RoQ"), MIXO_AV_CODEC_ID_ROQ_DPCM },

    { wxT("rm"), MIXO_AV_CODEC_ID_AC3 },

    { wxT("swf"), MIXO_AV_CODEC_ID_MP3 },

    { wxT("avm2"), MIXO_AV_CODEC_ID_MP3 },

    { wxT("voc"), MIXO_AV_CODEC_ID_PCM_U8 },

    { wxT("wav"), MIXO_AV_CODEC_ID_PCM_S16LE },
    { wxT("wav"), MIXO_AV_CODEC_ID_PCM_U8 },
    { wxT("wav"), MIXO_AV_CODEC_ID_PCM_S24LE },
    { wxT("wav"), MIXO_AV_CODEC_ID_PCM_S32LE },
    { wxT("wav"), MIXO_AV_CODEC_ID_ADPCM_MS },
    { wxT("wav"), MIXO_AV_CODEC_ID_PCM_ALAW },
    { wxT("wav"), MIXO_AV_CODEC_ID_PCM_MULAW },
    { wxT("wav"), MIXO_AV_CODEC_ID_WMAVOICE },
    { wxT("wav"), MIXO_AV_CODEC_ID_ADPCM_IMA_WAV },
    { wxT("wav"), MIXO_AV_CODEC_ID_ADPCM_YAMAHA },
    { wxT("wav"), MIXO_AV_CODEC_ID_TRUESPEECH },
    { wxT("wav"), MIXO_AV_CODEC_ID_GSM_MS },
    { wxT("wav"), MIXO_AV_CODEC_ID_ADPCM_G726 },
    //{ wxT("wav"), MIXO_AV_CODEC_ID_MP2 }, Bug 59 - It crashes.
    { wxT("wav"), MIXO_AV_CODEC_ID_MP3 },
#if LIBAVCODEC_VERSION_MAJOR < 58
    {
        wxT("wav"), MIXO_AV_CODEC_ID_VOXWARE
    },
#endif
    {
        wxT("wav"), MIXO_AV_CODEC_ID_AAC
    },
    // { wxT("wav"), MIXO_AV_CODEC_ID_WMAV1 },
    // { wxT("wav"), MIXO_AV_CODEC_ID_WMAV2 },
    { wxT("wav"), MIXO_AV_CODEC_ID_WMAPRO },
    { wxT("wav"), MIXO_AV_CODEC_ID_ADPCM_CT },
    { wxT("wav"), MIXO_AV_CODEC_ID_ATRAC3 },
    { wxT("wav"), MIXO_AV_CODEC_ID_IMC },
    { wxT("wav"), MIXO_AV_CODEC_ID_AC3 },
    //{ wxT("wav"), MIXO_AV_CODEC_ID_DTS },
    { wxT("wav"), MIXO_AV_CODEC_ID_FLAC },
    { wxT("wav"), MIXO_AV_CODEC_ID_ADPCM_SWF },
    { wxT("wav"), MIXO_AV_CODEC_ID_VORBIS },

    { NULL, MIXO_AV_CODEC_ID_NONE }
};

/// AAC profiles
// The FF_PROFILE_* enumeration is defined in the ffmpeg library
// PRL:  I can't find where this preference is used!
ChoiceSetting AACProfiles { wxT("/FileFormats/FFmpegAACProfile"),
                            {
                                //: LC is the AAC "Low Complexity" profile
                                { wxT("1") /*FF_PROFILE_AAC_LOW*/, TranslatableString("import-export", "LC") },
                                { wxT("0") /*FF_PROFILE_AAC_MAIN*/, TranslatableString("import-export", "Main") },
                                // {wxT("2") /*FF_PROFILE_AAC_SSR*/, XO("SSR")}, //SSR is not supported
                                { wxT("3") /*FF_PROFILE_AAC_LTP*/, TranslatableString("import-export", "LTP") },
                            },
                            0, // "1"
};

/// List of export types
ExposedFormat ExportFFmpegOptions::fmts[] =
{
    { FMT_M4A,   wxT("M4A"),    wxT("m4a"),  wxT("ipod"), 48,  AV_CANMETA,              true,  TranslatableString("import-export", "M4A (AAC) Files (FFmpeg)"),
      MIXO_AV_CODEC_ID_AAC,    true },
    { FMT_AC3,   wxT("AC3"),    wxT("ac3"),  wxT("ac3"),  7,   AV_VERSION_INT(0, 0, 0),   false, TranslatableString("import-export", "AC3 Files (FFmpeg)"),
      MIXO_AV_CODEC_ID_AC3,    true },
    { FMT_AMRNB, wxT("AMRNB"),  wxT("amr"),  wxT("amr"),  1,   AV_VERSION_INT(0, 0, 0),   false, TranslatableString("import-export", "AMR (narrow band) Files (FFmpeg)"),
      MIXO_AV_CODEC_ID_AMR_NB, true },
   #ifdef SHOW_FFMPEG_OPUS_EXPORT
    {
        FMT_OPUS,  wxT("OPUS"),   wxT("opus"), wxT("opus"), 255, AV_CANMETA,              true,  TranslatableString("import-export", "Opus (OggOpus) Files (FFmpeg)"),
        MIXO_AV_CODEC_ID_OPUS,   true
    },
   #endif
    {
        FMT_WMA2,  wxT("WMA"),    wxT("wma"),  wxT("asf"),  2,   AV_VERSION_INT(52, 53, 0), true,  TranslatableString("import-export", "WMA (version 2) Files (FFmpeg)"),
        MIXO_AV_CODEC_ID_WMAV2,  true
    },
    { FMT_OTHER, wxT("FFMPEG"), wxT(""),     wxT(""),     255, AV_CANMETA,              true,  TranslatableString("import-export", "Custom FFmpeg Export"),
      MIXO_AV_CODEC_ID_NONE,   true }
};

/// Some controls (parameters they represent) are only applicable to a number
/// of codecs and/or formats.
/// Syntax: first, enable a control for each applicable format-codec combination
/// then disable it for anything else
/// "any" - any format
/// MIXO_AV_CODEC_ID_NONE - any codec
/// This list must end with {FALSE,FFmpegExportCtrlID(0),MIXO_AV_CODEC_ID_NONE,NULL}
ApplicableFor ExportFFmpegOptions::apptable[] =
{
    { TRUE, FEQualityID, MIXO_AV_CODEC_ID_AAC, "any" },
    { TRUE, FEQualityID, MIXO_AV_CODEC_ID_MP3, "any" },
    { TRUE, FEQualityID, MIXO_AV_CODEC_ID_VORBIS, "any" },
    { FALSE, FEQualityID, MIXO_AV_CODEC_ID_NONE, "any" },

    { TRUE, FECutoffID, MIXO_AV_CODEC_ID_AC3, "any" },
    { TRUE, FECutoffID, MIXO_AV_CODEC_ID_AAC, "any" },
    { TRUE, FECutoffID, MIXO_AV_CODEC_ID_VORBIS, "any" },
    { FALSE, FECutoffID, MIXO_AV_CODEC_ID_NONE, "any" },

    { TRUE, FEFrameSizeID, MIXO_AV_CODEC_ID_FLAC, "any" },
    { FALSE, FEFrameSizeID, MIXO_AV_CODEC_ID_NONE, "any" },

    { TRUE, FEProfileID, MIXO_AV_CODEC_ID_AAC, "any" },
    { FALSE, FEProfileID, MIXO_AV_CODEC_ID_NONE, "any" },

    { TRUE, FECompLevelID, MIXO_AV_CODEC_ID_FLAC, "any" },
    { FALSE, FECompLevelID, MIXO_AV_CODEC_ID_NONE, "any" },

    { TRUE, FEUseLPCID, MIXO_AV_CODEC_ID_FLAC, "any" },
    { FALSE, FEUseLPCID, MIXO_AV_CODEC_ID_NONE, "any" },

    { TRUE, FELPCCoeffsID, MIXO_AV_CODEC_ID_FLAC, "any" },
    { FALSE, FELPCCoeffsID, MIXO_AV_CODEC_ID_NONE, "any" },

    { TRUE, FEMinPredID, MIXO_AV_CODEC_ID_FLAC, "any" },
    { FALSE, FEMinPredID, MIXO_AV_CODEC_ID_NONE, "any" },

    { TRUE, FEMaxPredID, MIXO_AV_CODEC_ID_FLAC, "any" },
    { FALSE, FEMaxPredID, MIXO_AV_CODEC_ID_NONE, "any" },

    { TRUE, FEPredOrderID, MIXO_AV_CODEC_ID_FLAC, "any" },
    { FALSE, FEPredOrderID, MIXO_AV_CODEC_ID_NONE, "any" },

    { TRUE, FEMinPartOrderID, MIXO_AV_CODEC_ID_FLAC, "any" },
    { FALSE, FEMinPartOrderID, MIXO_AV_CODEC_ID_NONE, "any" },

    { TRUE, FEMaxPartOrderID, MIXO_AV_CODEC_ID_FLAC, "any" },
    { FALSE, FEMaxPartOrderID, MIXO_AV_CODEC_ID_NONE, "any" },

    { TRUE, FEMuxRateID, MIXO_AV_CODEC_ID_NONE, "mpeg" },
    { TRUE, FEMuxRateID, MIXO_AV_CODEC_ID_NONE, "vcd" },
    { TRUE, FEMuxRateID, MIXO_AV_CODEC_ID_NONE, "vob" },
    { TRUE, FEMuxRateID, MIXO_AV_CODEC_ID_NONE, "svcd" },
    { TRUE, FEMuxRateID, MIXO_AV_CODEC_ID_NONE, "dvd" },
    { FALSE, FEMuxRateID, MIXO_AV_CODEC_ID_NONE, "any" },

    { TRUE, FEPacketSizeID, MIXO_AV_CODEC_ID_NONE, "mpeg" },
    { TRUE, FEPacketSizeID, MIXO_AV_CODEC_ID_NONE, "vcd" },
    { TRUE, FEPacketSizeID, MIXO_AV_CODEC_ID_NONE, "vob" },
    { TRUE, FEPacketSizeID, MIXO_AV_CODEC_ID_NONE, "svcd" },
    { TRUE, FEPacketSizeID, MIXO_AV_CODEC_ID_NONE, "dvd" },
    { FALSE, FEPacketSizeID, MIXO_AV_CODEC_ID_NONE, "any" },

    { TRUE, FELanguageID, MIXO_AV_CODEC_ID_NONE, "matroska" },
    { TRUE, FELanguageID, MIXO_AV_CODEC_ID_NONE, "mov" },
    { TRUE, FELanguageID, MIXO_AV_CODEC_ID_NONE, "3gp" },
    { TRUE, FELanguageID, MIXO_AV_CODEC_ID_NONE, "mp4" },
    { TRUE, FELanguageID, MIXO_AV_CODEC_ID_NONE, "psp" },
    { TRUE, FELanguageID, MIXO_AV_CODEC_ID_NONE, "3g2" },
    { TRUE, FELanguageID, MIXO_AV_CODEC_ID_NONE, "ipod" },
    { TRUE, FELanguageID, MIXO_AV_CODEC_ID_NONE, "mpegts" },
    { FALSE, FELanguageID, MIXO_AV_CODEC_ID_NONE, "any" },

    { TRUE, FEBitReservoirID, MIXO_AV_CODEC_ID_MP3, "any" },
    { TRUE, FEBitReservoirID, MIXO_AV_CODEC_ID_WMAV1, "any" },
    { TRUE, FEBitReservoirID, MIXO_AV_CODEC_ID_WMAV2, "any" },
    { FALSE, FEBitReservoirID, MIXO_AV_CODEC_ID_NONE, "any" },

    { TRUE, FEVariableBlockLenID, MIXO_AV_CODEC_ID_WMAV1, "any" },
    { TRUE, FEVariableBlockLenID, MIXO_AV_CODEC_ID_WMAV2, "any" },
    { FALSE, FEVariableBlockLenID, MIXO_AV_CODEC_ID_NONE, "any" },

    { FALSE, FFmpegExportCtrlID(0), MIXO_AV_CODEC_ID_NONE, NULL }
};

namespace {
/// Prediction order method - names.
const TranslatableStrings PredictionOrderMethodNames {
    TranslatableString("import-export", "Estimate"),
    TranslatableString("import-export", "2-level"),
    TranslatableString("import-export", "4-level"),
    TranslatableString("import-export", "8-level"),
    TranslatableString("import-export", "Full search"),
    //: "Log" is short for "logarithmic"
    TranslatableString("import-export", "Log search"),
};
}

ExportFFmpegOptions::~ExportFFmpegOptions()
{
}

ExportFFmpegOptions::ExportFFmpegOptions()
{
    mFFmpeg = FFmpegFunctions::Load();
//    //FFmpegLibsInst()->LoadLibs(NULL,true); //Loaded at startup or from Prefs now

//     mPresets = std::make_unique<FFmpegPresets>();
//     mPresets->GetPresetList(mPresetNames);
    if (mFFmpeg) {
        FetchFormatList();
        FetchCodecList();
    }
}

///
///
void ExportFFmpegOptions::FetchFormatList()
{
    if (!mFFmpeg) {
        return;
    }

    for (auto ofmt : mFFmpeg->GetOutputFormats()) {
        // Any audio-capable format has default audio codec.
        // If it doesn't, then it doesn't supports any audio codecs
        if (ofmt->GetAudioCodec() != MIXO_AV_CODEC_ID_NONE) {
            mFormatNames.push_back(wxString::FromUTF8(ofmt->GetName()));
            mFormatLongNames.push_back(wxString::Format(wxT("%s - %s"), mFormatNames.back(), wxString::FromUTF8(ofmt->GetLongName())));
        }
    }
    // Show all formats
    mShownFormatNames = mFormatNames;
    mShownFormatLongNames =  mFormatLongNames;
}

std::vector<std::string> ExportFFmpegOptions::GetFormatNames() const
{
    std::vector<std::string> list;
    for (const auto& format : mShownFormatNames) {
        list.push_back(format.ToStdString());
    }

    return list;
}

///
///
void ExportFFmpegOptions::FetchCodecList()
{
    if (!mFFmpeg) {
        return;
    }
    // Enumerate all codecs
    std::unique_ptr<AVCodecWrapper> codec;
    for (auto codec : mFFmpeg->GetCodecs()) {
        // We're only interested in audio and only in encoders
        if (codec->IsAudio() && mFFmpeg->av_codec_is_encoder(codec->GetWrappedValue())) {
            // MP2 Codec is broken.  Don't allow it.
            if (codec->GetId() == mFFmpeg->GetAVCodecID(MIXO_AV_CODEC_ID_MP2)) {
                continue;
            }

            mCodecNames.push_back(wxString::FromUTF8(codec->GetName()));
            mCodecLongNames.push_back(wxString::Format(wxT("%s - %s"), mCodecNames.back(), wxString::FromUTF8(codec->GetLongName())));
        }
    }
    // Show all codecs
    mShownCodecNames = mCodecNames;
    mShownCodecLongNames = mCodecLongNames;
}

std::vector<std::string> ExportFFmpegOptions::GetCodecNames() const
{
    std::vector<std::string> list;
    for (const auto& codec : mShownCodecNames) {
        list.push_back(codec.ToStdString());
    }

    return list;
}

std::vector<std::string> ExportFFmpegOptions::GetProfiles() const
{
    std::vector<std::string> list;
    for (const auto& profile : AACProfiles.GetSymbols().GetMsgids()) {
        list.push_back(profile.translated().toStdString());
    }

    return list;
}

std::vector<std::string> ExportFFmpegOptions::GetPredictionOrderMethods() const
{
    std::vector<std::string> list;
    for (const auto& method : PredictionOrderMethodNames) {
        list.push_back(method.translated().toStdString());
    }

    return list;
}

///
///
// void ExportFFmpegOptions::PopulateOrExchange(ShuttleGui& S)
// {
//     IntSetting PredictionOrderSetting{ L"/FileFormats/FFmpegPredOrderMethod",
//                                        4 }; // defaults to Full search

//     S.StartVerticalLay(1);
//     S.StartMultiColumn(1, wxEXPAND);
//     {
//         S.SetStretchyRow(3);
//         S.StartMultiColumn(7, wxEXPAND);
//         {
//             S.SetStretchyCol(1);
//             mPresetCombo = S.Id(FEPresetID).AddCombo(XXO("Preset:"), gPrefs->Read(wxT(
//                                                                                       "/FileFormats/FFmpegPreset"), wxEmptyString),
//                                                      mPresetNames);
//             S.Id(FELoadPresetID).AddButton(XXO("Load Preset"));
//             S.Id(FESavePresetID).AddButton(XXO("Save Preset"));
//             S.Id(FEDeletePresetID).AddButton(XXO("Delete Preset"));
//             S.Id(FEImportPresetsID).AddButton(XXO("Import Presets"));
//             S.Id(FEExportPresetsID).AddButton(XXO("Export Presets"));
//         }
//         S.EndMultiColumn();
//         S.StartMultiColumn(4, wxALIGN_LEFT);
//         {
//             S.SetStretchyCol(1);
//             S.SetStretchyCol(3);
//             S.Id(FEFormatLabelID).AddFixedText(XO("Format:"));
//             mFormatName = S.Id(FEFormatNameID).AddVariableText({});
//             /*: "codec" is short for a "coder-decoder" algorithm */
//             S.Id(FECodecLabelID).AddFixedText(XO("Codec:"));
//             mCodecName = S.Id(FECodecNameID).AddVariableText({});
//         }
//         S.EndMultiColumn();
//         S.AddVariableText(XO(
//                               "Not all formats and codecs are compatible. Nor are all option combinations compatible with all codecs."),
//                           false);
//         S.StartMultiColumn(2, wxEXPAND);
//         {
//             S.StartMultiColumn(2, wxEXPAND);
//             {
//                 S.SetStretchyRow(1);
//                 S.Id(FEAllFormatsID).AddButton(XXO("Show All Formats"));
//                 S.Id(FEAllCodecsID).AddButton(XXO("Show All Codecs"));
//                 mFormatList = S.Id(FEFormatID).Name(XO("Formats")).
//                               AddListBox(mFormatNames);
//                 mFormatList->DeselectAll();
//                 mCodecList = S.Id(FECodecID).Name(XO("Codecs")).
//                              AddListBox(mCodecNames);
//                 mCodecList->DeselectAll();
// #if wxUSE_ACCESSIBILITY
//                 // so that names can be set on standard controls
//                 safenew WindowAccessible(mFormatList);
//                 safenew WindowAccessible(mCodecList);
// #endif
// }
// S.EndMultiColumn();
// S.StartVerticalLay();
// {
//     //S.StartScroller( );
//     S.SetBorder(3);
//     S.StartStatic(XO("General Options"), 0);
//     {
//         S.StartMultiColumn(8, wxEXPAND);
//         {
//             S.Id(FELanguageID)
//             .ToolTip(XO("ISO 639 3-letter language code\nOptional\nempty - automatic"))
//             .TieTextBox(XXO("Language:"), { wxT("/FileFormats/FFmpegLanguage"), wxEmptyString }, 9);

//             S.AddSpace(20, 0);
//             S.AddVariableText(XO("Bit Reservoir"));
//             S.Id(FEBitReservoirID).TieCheckBox({}, { wxT("/FileFormats/FFmpegBitReservoir"), true });

//             S.AddSpace(20, 0);
//             S.AddVariableText(XO("VBL"));
//             S.Id(FEVariableBlockLenID).TieCheckBox({}, { wxT("/FileFormats/FFmpegVariableBlockLen"), true });
//         }
//         S.EndMultiColumn();
//         S.StartMultiColumn(4, wxALIGN_LEFT);
//         {
//             S.Id(FETagID)
//             /*: "codec" is short for a "coder-decoder" algorithm */
//             .ToolTip(XO("Codec tag (FOURCC)\nOptional\nempty - automatic"))
//             .TieTextBox(XXO("Tag:"), { wxT("/FileFormats/FFmpegTag"), wxEmptyString }, 4);

//             S.Id(FEBitrateID)
//         .ToolTip(XO(
//                      "Bit Rate (bits/second) - influences the resulting file size and quality\nSome codecs may only accept specific values (128k, 192k, 256k etc)\n0 - automatic\nRecommended - 192000"))
//         .TieSpinCtrl(XXO("Bit Rate:"), { wxT("/FileFormats/FFmpegBitRate"), 0 }, 1000000, 0);

//         S.Id(FEQualityID)
//         .ToolTip(XO(
//                      "Overall quality, used differently by different codecs\nRequired for vorbis\n0 - automatic\n-1 - off (use bitrate instead)"))
//         .TieSpinCtrl(XXO("Quality:"), { wxT("/FileFormats/FFmpegQuality"), 0 }, 500, -1);

//         S.Id(FESampleRateID)
//         .ToolTip(XO("Sample rate (Hz)\n0 - don't change sample rate"))
//         .TieSpinCtrl(XXO("Sample Rate:"), { wxT("/FileFormats/FFmpegSampleRate"), 0 }, 200000, 0);

//         S.Id(FECutoffID)
//         .ToolTip(XO("Audio cutoff bandwidth (Hz)\nOptional\n0 - automatic"))
//         .TieSpinCtrl(XXO("Cutoff:"), { wxT("/FileFormats/FFmpegCutOff"), 0 }, 10000000, 0);

//         // PRL:  As commented elsewhere, this preference does nothing
//         S.Id(FEProfileID)
//         .ToolTip(XO("AAC Profile\nLow Complexity - default\nMost players won't play anything other than LC"))
//         .MinSize({ 100, -1 })
//         .TieChoice(XXO("Profile:"), AACProfiles);
//     }
//     S.EndMultiColumn();
// }
// S.EndStatic();
// S.StartStatic(XO("FLAC options"), 0);
// {
//     S.StartMultiColumn(4, wxALIGN_LEFT);
//     {
//         S
//         .ToolTip(XO(
//                      "Compression level\nRequired for FLAC\n-1 - automatic\nmin - 0 (fast encoding, large output file)\nmax - 10 (slow encoding, small output file)"))
//         .Id(FECompLevelID).TieSpinCtrl(XXO("Compression:"), { wxT("/FileFormats/FFmpegCompLevel"), 0 }, 10, -1);

//         S.Id(FEFrameSizeID)
//         .ToolTip(XO("Frame size\nOptional\n0 - default\nmin - 16\nmax - 65535"))
//         .TieSpinCtrl(XXO("Frame:"), { wxT("/FileFormats/FFmpegFrameSize"), 0 }, 65535, 0);

//         S.Id(FELPCCoeffsID)
//         .ToolTip(XO("LPC coefficients precision\nOptional\n0 - default\nmin - 1\nmax - 15"))
//         .TieSpinCtrl(XXO("LPC"), { wxT("/FileFormats/FFmpegLPCCoefPrec"), 0 }, 15, 0);

//         S.Id(FEPredOrderID)
//         .ToolTip(XO(
//                      "Prediction Order Method\nEstimate - fastest, lower compression\nLog search - slowest, best compression\nFull search - default"))
//         .MinSize({ 100, -1 })
//         .TieNumberAsChoice(
//             XXO("PdO Method:"),
//             PredictionOrderSetting,
//             PredictionOrderMethodNames
//             );

//         S.Id(FEMinPredID)
//         .ToolTip(XO("Minimal prediction order\nOptional\n-1 - default\nmin - 0\nmax - 32 (with LPC) or 4 (without LPC)"))
//         .TieSpinCtrl(XXO("Min. PdO"), { wxT("/FileFormats/FFmpegMinPredOrder"), -1 }, 32, -1);

//         S.Id(FEMaxPredID)
//         .ToolTip(XO("Maximal prediction order\nOptional\n-1 - default\nmin - 0\nmax - 32 (with LPC) or 4 (without LPC)"))
//         .TieSpinCtrl(XXO("Max. PdO"), { wxT("/FileFormats/FFmpegMaxPredOrder"), -1 }, 32, -1);

//         S.Id(FEMinPartOrderID)
//         .ToolTip(XO("Minimal partition order\nOptional\n-1 - default\nmin - 0\nmax - 8"))
//         .TieSpinCtrl(XXO("Min. PtO"), { wxT("/FileFormats/FFmpegMinPartOrder"), -1 }, 8, -1);

//         S.Id(FEMaxPartOrderID)
//         .ToolTip(XO("Maximal partition order\nOptional\n-1 - default\nmin - 0\nmax - 8"))
//         .TieSpinCtrl(XXO("Max. PtO"), { wxT("/FileFormats/FFmpegMaxPartOrder"), -1 }, 8, -1);

//         /*: Abbreviates "Linear Predictive Coding",
//            but this text needs to be kept very short */
//         S.AddVariableText(XO("Use LPC"));
//         // PRL:  This preference is not used anywhere!
//         S.Id(FEUseLPCID).TieCheckBox({}, { wxT("/FileFormats/FFmpegUseLPC"), true });
//     }
//     S.EndMultiColumn();
// }
// S.EndStatic();
// S.StartStatic(XO("MPEG container options"), 0);
// {
//                     S.StartMultiColumn(4, wxALIGN_LEFT);
//                     {
//                         S.Id(FEMuxRateID)
//                         .ToolTip(XO("Maximum bit rate of the multiplexed stream\nOptional\n0 - default"))
//                         /*: 'mux' is short for multiplexor, a device that selects between several inputs
//                           'Mux Rate' is a parameter that has some bearing on compression ratio for MPEG
//                           it has a hard to predict effect on the degree of compression */
//                         .TieSpinCtrl(XXO("Mux Rate:"), { wxT("/FileFormats/FFmpegMuxRate"), 0 }, 10000000, 0);

//                         S.Id(FEPacketSizeID)
//                         /*: 'Packet Size' is a parameter that has some bearing on compression ratio for MPEG
//                           compression.  It measures how big a chunk of audio is compressed in one piece. */
//                         .ToolTip(XO("Packet size\nOptional\n0 - default"))
//                         /*: 'Packet Size' is a parameter that has some bearing on compression ratio for MPEG
//                           compression.  It measures how big a chunk of audio is compressed in one piece. */
//                         .TieSpinCtrl(XXO("Packet Size:"), { wxT("/FileFormats/FFmpegPacketSize"), 0 }, 10000000, 0);
//                     }
//                     S.EndMultiColumn();
//                 }
//                 S.EndStatic();
//                 //S.EndScroller();
//                 S.SetBorder(5);
//                 S.AddStandardButtons(eOkButton | eCancelButton | eHelpButton);
//             }
//             S.EndVerticalLay();
//         }
//         S.EndMultiColumn();
//     }
//     S.EndMultiColumn();
//     S.EndVerticalLay();

//     Layout();
//     Fit();
//     SetMinSize(GetSize());
//     Center();

//     return;
// }

///
///
int ExportFFmpegOptions::FetchCompatibleCodecList(MixoAVCodecID id, const wxChar* fmt)
{
    const auto ffmpegId = mFFmpeg->GetAVCodecID(id);

    // By default assume that id is not in the list
    int index = -1;
    // By default no codecs are compatible (yet)
    mShownCodecNames.clear();
    mShownCodecLongNames.clear();

    // Zero - format is not found at all
    int found = 0;
    wxString str(fmt);
    for (int i = 0; CompatibilityList[i].fmt != NULL; i++) {
        if (str == CompatibilityList[i].fmt) {
            // Format is found in the list
            found = 1;
            if (CompatibilityList[i].codec.value == MIXO_AV_CODEC_ID_NONE) {
                // Format is found in the list and it is compatible with MIXO_AV_CODEC_ID_NONE (means that it is compatible to anything)
                found = 2;
                break;
            }
            // Find the codec, that is claimed to be compatible
            std::unique_ptr<AVCodecWrapper> codec = mFFmpeg->CreateEncoder(mFFmpeg->GetAVCodecID(CompatibilityList[i].codec));
            // If it exists, is audio and has encoder
            if (codec != NULL && codec->IsAudio() && mFFmpeg->av_codec_is_encoder(codec->GetWrappedValue())) {
                // If it was selected - remember its NEW index
                if ((ffmpegId >= 0) && codec->GetId() == ffmpegId) {
                    index = mShownCodecNames.size();
                }

                mShownCodecNames.push_back(wxString::FromUTF8(codec->GetName()));
                mShownCodecLongNames.push_back(wxString::Format(wxT("%s - %s"), mShownCodecNames.back(),
                                                                wxString::FromUTF8(codec->GetLongName())));
            }
        }
    }
    // All codecs are compatible with this format
    if (found == 2) {
        std::unique_ptr<AVCodecWrapper> codec;
        for (auto codec : mFFmpeg->GetCodecs()) {
            if (codec->IsAudio() && mFFmpeg->av_codec_is_encoder(codec->GetWrappedValue())) {
                // MP2 is broken.
                if (codec->GetId() == mFFmpeg->GetAVCodecID(MIXO_AV_CODEC_ID_MP2)) {
                    continue;
                }

                if (!make_iterator_range(mShownCodecNames)
                    .contains(wxString::FromUTF8(codec->GetName()))) {
                    if ((ffmpegId >= 0) && codec->GetId() == ffmpegId) {
                        index = mShownCodecNames.size();
                    }

                    mShownCodecNames.push_back(wxString::FromUTF8(codec->GetName()));
                    mShownCodecLongNames.push_back(wxString::Format(wxT("%s - %s"), mShownCodecNames.back(),
                                                                    wxString::FromUTF8(codec->GetLongName())));
                }
            }
        }
    }
    // Format is not found - find format in libavformat and add its default audio codec
    // This allows us to provide limited support for NEW formats without modifying the compatibility list
    else if (found == 0) {
        wxCharBuffer buf = str.ToUTF8();
        auto format = mFFmpeg->GuessOutputFormat(buf, nullptr, nullptr);

        if (format != nullptr) {
            auto codec = mFFmpeg->CreateEncoder(format->GetAudioCodec());

            if (
                codec != nullptr && codec->IsAudio() && mFFmpeg->av_codec_is_encoder(codec->GetWrappedValue())) {
                if ((ffmpegId >= 0) && codec->GetId() == ffmpegId) {
                    index = mShownCodecNames.size();
                }

                mShownCodecNames.push_back(wxString::FromUTF8(codec->GetName()));
                mShownCodecLongNames.push_back(wxString::Format(wxT("%s - %s"), mShownCodecNames.back(),
                                                                wxString::FromUTF8(codec->GetLongName())));
            }
        }
    }

    return index;
}

void ExportFFmpegOptions::FetchCompatibleCodecList(const std::string& format,
                                                   const std::string& codec)
{
    auto fmt = mFFmpeg->GuessOutputFormat(wxString(format).ToUTF8(), NULL, NULL);
    if (fmt == NULL) {
        // This shouldn't really happen
        assert(false);
        return;
    }

    MixoAVCodecID selcdcid = MIXO_AV_CODEC_ID_NONE;

    if (!codec.empty()) {
        auto cdc = mFFmpeg->CreateEncoder(wxString(codec).ToUTF8());

        if (cdc != nullptr) {
            selcdcid = mFFmpeg->GetMixoCodecID(cdc->GetId());
        }
    }

    FetchCompatibleCodecList(selcdcid, wxString(format));

    return;
}

///
///
int ExportFFmpegOptions::FetchCompatibleFormatList(MixoAVCodecID id, const wxString* selfmt)
{
    int index = -1;
    mShownFormatNames.clear();
    mShownFormatLongNames.clear();

    wxArrayString FromList;
    // Find all formats compatible to this codec in compatibility list
    for (int i = 0; CompatibilityList[i].fmt != NULL; i++) {
        if (CompatibilityList[i].codec == id || (CompatibilityList[i].codec.value == MIXO_AV_CODEC_ID_NONE)) {
            if ((selfmt != NULL) && (*selfmt == CompatibilityList[i].fmt)) {
                index = mShownFormatNames.size();
            }
            FromList.push_back(CompatibilityList[i].fmt);
            mShownFormatNames.push_back(CompatibilityList[i].fmt);
            auto tofmt = mFFmpeg->GuessOutputFormat(
                wxString(CompatibilityList[i].fmt).ToUTF8(), nullptr, nullptr);

            if (tofmt != NULL) {
                mShownFormatLongNames.push_back(wxString::Format(
                                                    wxT("%s - %s"), CompatibilityList[i].fmt,
                                                    wxString::FromUTF8(tofmt->GetLongName())));
            }
        }
    }
    bool found = false;
    if (selfmt != NULL) {
        for (int i = 0; CompatibilityList[i].fmt != NULL; i++) {
            if (*selfmt == CompatibilityList[i].fmt) {
                found = true;
                break;
            }
        }
    }
    // Format was in the compatibility list
    if (found) {
        // Find all formats which have this codec as default and which are not in the list yet and add them too
        for (auto ofmt  : mFFmpeg->GetOutputFormats()) {
            if (ofmt->GetAudioCodec() == mFFmpeg->GetAVCodecID(id)) {
                wxString ofmtname = wxString::FromUTF8(ofmt->GetName());
                found = false;
                for (unsigned int i = 0; i < FromList.size(); i++) {
                    if (ofmtname == FromList[i]) {
                        found = true;
                        break;
                    }
                }
                if (!found) {
                    if ((selfmt != NULL)
                        && (*selfmt == wxString::FromUTF8(ofmt->GetName()))) {
                        index = mShownFormatNames.size();
                    }

                    mShownFormatNames.push_back(wxString::FromUTF8(ofmt->GetName()));

                    mShownFormatLongNames.push_back(wxString::Format(
                                                        wxT("%s - %s"), mShownFormatNames.back(),
                                                        wxString::FromUTF8(ofmt->GetLongName())));
                }
            }
        }
    }

    return index;
}

void ExportFFmpegOptions::FetchCompatibleFormatList(const std::string& format,
                                                    const std::string& codec)
{
    auto cdc = mFFmpeg->CreateEncoder(wxString(codec).ToUTF8());
    if (cdc == nullptr) {
        //This shouldn't really happen
        /*: "codec" is short for a "coder-decoder" algorithm */
        return;
    }

    wxString selfmt(format);
    FetchCompatibleFormatList(mFFmpeg->GetMixoCodecID(cdc->GetId()), &selfmt);

    return;
}

///
///
// void ExportFFmpegOptions::OnDeletePreset(wxCommandEvent& WXUNUSED(event))
// {
//     wxComboBox* preset = dynamic_cast<wxComboBox*>(FindWindowById(FEPresetID, this));
//     wxString presetname = preset->GetValue();
//     if (presetname.empty()) {
//         MixoMessageBox(XO("You can't delete a preset without name"));
//         return;
//     }

//     auto query = XO("Delete preset '%s'?").Format(presetname);
//     int action = MixoMessageBox(
//         query,
//         XO("Confirm Deletion"),
//         wxYES_NO | wxCENTRE);
//     if (action == wxNO) {
//         return;
//     }

//     mPresets->DeletePreset(presetname);
//     long index = preset->FindString(presetname);
//     preset->SetValue(wxEmptyString);
//     preset->Delete(index);
//     mPresetNames.erase(
//         std::find(mPresetNames.begin(), mPresetNames.end(), presetname)
//         );
// }

// ///
// ///
// void ExportFFmpegOptions::OnSavePreset(wxCommandEvent& WXUNUSED(event))
// {
//     const bool kCheckForOverwrite = true;
//     SavePreset(kCheckForOverwrite);
// }

// Return false if failed to save.
// bool ExportFFmpegOptions::SavePreset(bool bCheckForOverwrite)
// {
//     wxComboBox* preset = dynamic_cast<wxComboBox*>(FindWindowById(FEPresetID, this));
//     wxString name = preset->GetValue();
//     if (name.empty()) {
//         MixoMessageBox(XO("You can't save a preset without a name"));
//         return false;
//     }
//     if (bCheckForOverwrite && !mPresets->OverwriteIsOk(name)) {
//         return false;
//     }
//     if (!mPresets->SavePreset(this, name)) {
//         return false;
//     }
//     int index = mPresetNames.Index(name, false);
//     if (index == -1) {
//         mPresetNames.push_back(name);
//         mPresetCombo->Clear();
//         mPresetCombo->Append(mPresetNames);
//         mPresetCombo->Select(mPresetNames.Index(name, false));
//     }
//     return true;
// }

///
///
// void ExportFFmpegOptions::OnLoadPreset(wxCommandEvent& WXUNUSED(event))
// {
//     wxComboBox* preset = dynamic_cast<wxComboBox*>(FindWindowById(FEPresetID, this));
//     wxString presetname = preset->GetValue();

//     mShownFormatNames = mFormatNames;
//     mShownFormatLongNames = mFormatLongNames;
//     mFormatList->Clear();
//     mFormatList->Append(mFormatNames);

//     mShownCodecNames = mCodecNames;
//     mShownCodecLongNames = mCodecLongNames;
//     mCodecList->Clear();
//     mCodecList->Append(mCodecNames);

//     mPresets->LoadPreset(this, presetname);

//     DoOnFormatList();
//     DoOnCodecList();
// }

// static const FileNames::FileTypes& FileTypes()
// {
//     static const FileNames::FileTypes result{
//         FileNames::XMLFiles, FileNames::AllFiles };
//     return result;
// }

// ///
// ///
// void ExportFFmpegOptions::OnImportPresets(wxCommandEvent& WXUNUSED(event))
// {
//     wxString path;
//     FileDialogWrapper dlg(this,
//                           XO("Select xml file with presets to import"),
//                           gPrefs->Read(wxT("/FileFormats/FFmpegPresetDir")),
//                           wxEmptyString,
//                           FileTypes(),
//                           wxFD_OPEN);
//     if (dlg.ShowModal() == wxID_CANCEL) {
//         return;
//     }
//     path = dlg.GetPath();
//     mPresets->ImportPresets(path);
//     mPresets->GetPresetList(mPresetNames);
//     mPresetCombo->Clear();
//     mPresetCombo->Append(mPresetNames);
// }

///
///
// void ExportFFmpegOptions::OnExportPresets(wxCommandEvent& WXUNUSED(event))
// {
//     const bool kCheckForOverwrite = true;
//     // Bug 1180 save any pending preset before exporting the lot.
//     // If saving fails, don't try to export.
//     if (!SavePreset(!kCheckForOverwrite)) {
//         return;
//     }

//     wxArrayString presets;
//     mPresets->GetPresetList(presets);
//     if (presets.Count() < 1) {
//         MixoMessageBox(XO("No presets to export"));
//         return;
//     }

//     wxString path;
//     FileDialogWrapper dlg(this,
//                           XO("Select xml file to export presets into"),
//                           gPrefs->Read(wxT("/FileFormats/FFmpegPresetDir")),
//                           wxEmptyString,
//                           FileTypes(),
//                           wxFD_SAVE | wxFD_OVERWRITE_PROMPT);
//     if (dlg.ShowModal() == wxID_CANCEL) {
//         return;
//     }
//     path = dlg.GetPath();
//     mPresets->ExportPresets(path);
// }

///
///
// void ExportFFmpegOptions::OnAllFormats(wxCommandEvent& WXUNUSED(event))
// {
//     mShownFormatNames = mFormatNames;
//     mShownFormatLongNames = mFormatLongNames;
//     mFormatList->Clear();
//     mFormatList->Append(mFormatNames);
// }

// ///
// ///
// void ExportFFmpegOptions::OnAllCodecs(wxCommandEvent& WXUNUSED(event))
// {
//     mShownCodecNames = mCodecNames;
//     mShownCodecLongNames = mCodecLongNames;
//     mCodecList->Clear();
//     mCodecList->Append(mCodecNames);
// }

/// ReportIfBadCombination will trap
/// bad combinations of format and codec and report
/// using a message box.
/// We may later extend it to catch bad parameters too.
/// @return true iff a bad combination was reported
/// At the moment we don't trap unrecognised format
/// or codec.  (We do not expect them to happen ever).
// bool ExportFFmpegOptions::ReportIfBadCombination()
// {
//     wxString* selcdc = nullptr;
//     wxString* selcdclong = nullptr;

//     FindSelectedCodec(&selcdc, &selcdclong);

//     if (selcdc == nullptr) {
//         return false; // unrecognised codec. Treated as OK
//     }
//     auto cdc = mFFmpeg->CreateEncoder(selcdc->ToUTF8());

//     if (cdc == nullptr) {
//         return false; // unrecognised codec. Treated as OK
//     }
//     wxString* selfmt = nullptr;
//     wxString* selfmtlong = nullptr;

//     FindSelectedFormat(&selfmt, &selfmtlong);

//     if (selfmt == nullptr) {
//         return false; // unrecognised format; Treated as OK
//     }
//     // This is intended to test for illegal combinations.
//     // However, the list updating now seems to be working correctly
//     // making it impossible to select illegal combinations
//     bool bFound = false;
//     for (int i = 0; CompatibilityList[i].fmt != NULL; i++) {
//         if (*selfmt == CompatibilityList[i].fmt) {
//             if (CompatibilityList[i].codec == mFFmpeg->GetMixoCodecID(cdc->GetId())
//                 || (CompatibilityList[i].codec == MIXO_AV_CODEC_ID_NONE)) {
//                 bFound = true;
//                 break;
//             }
//         }
//     }

//     // We can put extra code in here, to disallow combinations
//     // We could also test for illegal parameters, and deliver
//     // custom error messages in that case.
//     // The below would make AAC codec disallowed.
//     //if( cdc->id == MIXO_AV_CODEC_ID_AAC)
//     //   bFound = false;

//     // Valid combination was found, so no reporting.
//     if (bFound) {
//         return false;
//     }

//     MixoMessageBox(
//         /*: "codec" is short for a "coder-decoder" algorithm */
//         XO("Format %s is not compatible with codec %s.")
//         .Format(*selfmt, *selcdc),
//         /*: "codec" is short for a "coder-decoder" algorithm */
//         XO("Incompatible format and codec"));

//     return true;
// }

// void ExportFFmpegOptions::EnableDisableControls(AVCodecWrapper* cdc, wxString* selfmt)
// {
//     int handled = -1;
//     for (int i = 0; apptable[i].control != 0; i++) {
//         if (apptable[i].control != handled) {
//             bool codec = false;
//             bool format = false;
//             if (apptable[i].codec == MIXO_AV_CODEC_ID_NONE) {
//                 codec = true;
//             } else if (
//                 cdc != NULL
//                 && apptable[i].codec == mFFmpeg->GetMixoCodecID(cdc->GetId())) {
//                 codec = true;
//             }

//             if (wxString::FromUTF8(apptable[i].format) == wxT("any")) {
//                 format = true;
//             } else if (selfmt != NULL
//                        && *selfmt == wxString::FromUTF8(apptable[i].format)) {
//                 format = true;
//             }
//             if (codec && format) {
//                 handled = apptable[i].control;
//                 wxWindow* item = FindWindowById(apptable[i].control, this);
//                 if (item != NULL) {
//                     item->Enable(apptable[i].enable);
//                 }
//             }
//         }
//     }
// }

// void ExportFFmpegOptions::DoOnFormatList()
// {
//     wxString* selfmt = NULL;
//     wxString* selfmtlong = NULL;
//     FindSelectedFormat(&selfmt, &selfmtlong);
//     if (selfmt == NULL) {
//         return;
//     }

//     wxString* selcdc = NULL;
//     wxString* selcdclong = NULL;
//     FindSelectedCodec(&selcdc, &selcdclong);

//     auto fmt = mFFmpeg->GuessOutputFormat(selfmt->ToUTF8(), NULL, NULL);
//     if (fmt == NULL) {
//         //This shouldn't really happen
//         mFormatName->SetLabel(wxString(_("Failed to guess format")));
//         return;
//     }
//     mFormatName->SetLabel(wxString::Format(wxT("%s"), *selfmtlong));

//     MixoAVCodecID selcdcid = MIXO_AV_CODEC_ID_NONE;

//     if (selcdc != nullptr) {
//         auto cdc = mFFmpeg->CreateEncoder(selcdc->ToUTF8());

//         if (cdc != nullptr) {
//             selcdcid = mFFmpeg->GetMixoCodecID(cdc->GetId());
//         }
//     }
//     int newselcdc
//         =FetchCompatibleCodecList(*selfmt, selcdcid);

//     if (newselcdc >= 0) {
//         mCodecList->Select(newselcdc);
//     }

//     std::unique_ptr<AVCodecWrapper> cdc;

//     if (selcdc != nullptr) {
//         cdc = mFFmpeg->CreateEncoder(selcdc->ToUTF8());
//     }

//     EnableDisableControls(cdc.get(), selfmt);
//     Layout();
//     Fit();
//     return;
// }

// void ExportFFmpegOptions::DoOnCodecList()
// {
//     wxString* selcdc = nullptr;
//     wxString* selcdclong = nullptr;

//     FindSelectedCodec(&selcdc, &selcdclong);

//     if (selcdc == nullptr) {
//         return;
//     }

//     wxString* selfmt = nullptr;
//     wxString* selfmtlong = nullptr;

//     FindSelectedFormat(&selfmt, &selfmtlong);

//     auto cdc = mFFmpeg->CreateEncoder(selcdc->ToUTF8());
//     if (cdc == nullptr) {
//         //This shouldn't really happen
//         /*: "codec" is short for a "coder-decoder" algorithm */
//         mCodecName->SetLabel(wxString(_("Failed to find the codec")));
//         return;
//     }

//     mCodecName->SetLabel(wxString::Format(wxT("[%d] %s"), (int)mFFmpeg->GetMixoCodecID(cdc->GetId()).value, *selcdclong));

//     if (selfmt != nullptr) {
//         auto fmt = mFFmpeg->GuessOutputFormat(selfmt->ToUTF8(), nullptr, nullptr);
//         if (fmt == nullptr) {
//             selfmt = nullptr;
//             selfmtlong = nullptr;
//         }
//     }

//     int newselfmt = FetchCompatibleFormatList(
//         mFFmpeg->GetMixoCodecID(cdc->GetId()), selfmt);

//     if (newselfmt >= 0) {
//         mFormatList->Select(newselfmt);
//     }

//     EnableDisableControls(cdc.get(), selfmt);
//     Layout();
//     Fit();
//     return;
// }

// ///
// ///
// void ExportFFmpegOptions::OnFormatList(wxCommandEvent& WXUNUSED(event))
// {
//     DoOnFormatList();
// }

// ///
// ///
// void ExportFFmpegOptions::OnCodecList(wxCommandEvent& WXUNUSED(event))
// {
//     DoOnCodecList();
// }

///
///
// void ExportFFmpegOptions::OnOK(wxCommandEvent& WXUNUSED(event))
// {
//     if (ReportIfBadCombination()) {
//         return;
//     }

//     int selcdc = mCodecList->GetSelection();
//     int selfmt = mFormatList->GetSelection();
//     if (selcdc > -1) {
//         gPrefs->Write(wxT("/FileFormats/FFmpegCodec"), mCodecList->GetString(selcdc));
//     }
//     if (selfmt > -1) {
//         gPrefs->Write(wxT("/FileFormats/FFmpegFormat"), mFormatList->GetString(selfmt));
//     }
//     gPrefs->Flush();

//     ShuttleGui S(this, eIsSavingToPrefs);
//     PopulateOrExchange(S);

//     gPrefs->Flush();

//     EndModal(wxID_OK);

//     return;
// }

// void ExportFFmpegOptions::OnGetURL(wxCommandEvent& WXUNUSED(event))
// {
//     HelpSystem::ShowHelp(this, L"Custom_FFmpeg_Export_Options");
// }
