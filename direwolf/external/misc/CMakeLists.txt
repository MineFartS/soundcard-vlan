
set(MISC_LIBRARIES misc CACHE INTERNAL "misc")

include_directories(
  ${CMAKE_SOURCE_DIR}/src
  )

if (NOT HAVE_STRLCPY)
list(APPEND misc_SOURCES
    ${CUSTOM_MISC_DIR}/strlcpy.c
    )
endif()

if (NOT HAVE_STRLCAT)
list(APPEND misc_SOURCES
    ${CUSTOM_MISC_DIR}/strlcat.c
    )
endif()

# Add_library doesn't like to get an empty source file list.
# I tried several variations on this theme to test whether the list
# was not empty and was not successful in getting it to work
# on both Alpine and RPi.
#if("${misc_SOURCES}")
# This is less elegant and less maintainable but it works.

if ((NOT HAVE_STRLCPY) OR (NOT HAVE_STRLCAT))
add_library(misc STATIC
    ${misc_SOURCES}
    )
else()
set(MISC_LIBRARIES "" CACHE INTERNAL "")
endif()

