#[[
A library responsible for custom rendering in mixo
]]

set( TARGET au3-graphics )

set( SOURCES
   FrameStatistics.cpp
   FrameStatistics.h

   graphics/Color.h
   graphics/Point.h
   graphics/Rect.h
   graphics/Size.h
)
set( LIBRARIES
PUBLIC
   au3-utility
)
mixo_library( ${TARGET} "${SOURCES}" "${LIBRARIES}"
   "" ""
)
