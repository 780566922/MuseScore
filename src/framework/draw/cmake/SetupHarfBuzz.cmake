# SPDX-License-Identifier: GPL-3.0-only
# MuseScore-CLA-applies
#
# MuseScore
# Music Composition & Notation
#
# Copyright (C) 2024 MuseScore Limited and others
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License version 3 as
# published by the Free Software Foundation.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program.  If not, see <https://www.gnu.org/licenses/>.

if (MUE_COMPILE_USE_SYSTEM_HARFBUZZ)
    find_package(HarfBuzz)

    if (HarfBuzz_FOUND)
        message(STATUS "Found HarfBuzz")

        # See HarfBuzz's harfbuzz-config.cmake, which is quite minimalistic
        set(HARFBUZZ_LIBRARIES harfbuzz::harfbuzz)
        set(HARFBUZZ_INCLUDE_DIRS ${HARFBUZZ_INCLUDE_DIR})

        return()
    else()
        message(WARNING "Set MUE_COMPILE_USE_SYSTEM_HARFBUZZ=ON, but system harfbuzz not found, built-in will be used")
    endif()
endif()

# If not MUE_COMPILE_USE_SYSTEM_HARFBUZZ, or if it was not found,
# download and build harfbuzz

set(local_path ${PROJECT_BINARY_DIR}/_deps/harfbuzz)
set(hb_archive ${local_path}/harfbuzz_src.7z)
set(hb_api_url "https://api.github.com/repos/musescore/muse_deps/contents/harfbuzz/12.3.0/harfbuzz_src.7z?ref=legacy")

if (NOT EXISTS ${hb_archive})
    file(MAKE_DIRECTORY ${local_path})
    message(STATUS "[harfbuzz] Downloading source archive")
    file(DOWNLOAD ${hb_api_url} ${hb_archive}
        HTTPHEADER "Accept: application/vnd.github.raw+json"
        STATUS hb_download_status
    )
    list(GET hb_download_status 0 hb_download_code)
    if (NOT hb_download_code EQUAL 0)
        message(FATAL_ERROR "[harfbuzz] Failed to download source: ${hb_download_status}")
    endif()
endif()

if (NOT EXISTS ${local_path}/harfbuzz)
    file(ARCHIVE_EXTRACT INPUT ${hb_archive} DESTINATION ${local_path})
endif()

set(HB_HAVE_FREETYPE ON)

add_subdirectory(${local_path}/harfbuzz harfbuzz)

target_no_warning(harfbuzz -Wno-conversion)
target_no_warning(harfbuzz -Wno-unused-parameter)
target_no_warning(harfbuzz -Wno-unused-variable)
target_no_warning(harfbuzz -WMSVC-no-hides-previous)
target_no_warning(harfbuzz -WMSVC-no-unreachable)

#add_subdirectory(thirdparty/msdfgen)

set(HARFBUZZ_LIBRARIES harfbuzz)
set(HARFBUZZ_INCLUDE_DIRS ${local_path}/harfbuzz/harfbuzz/src)
