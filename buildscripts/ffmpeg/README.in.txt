FFmpeg @VERSION@ in mixo
======================

mixo uses the libraries avformat, avcodec, avutil and swresample of the FFmpeg
project under the GNU Lesser General Public License, version 2.1 or later
(COPYING.LGPLv2.1). They open and write formats such as M4A and WMA.

Source: ffmpeg-@VERSION@.tar.xz, unchanged. It is next to the download of this
version of mixo, and at https://ffmpeg.org/releases/ffmpeg-@VERSION@.tar.xz

They were built with buildscripts/ffmpeg/build.sh in the source of mixo. You can
replace them by libraries of your own: put them in place of these, or choose
them in mixo under Settings > General > FFmpeg library.

The options of the build:

