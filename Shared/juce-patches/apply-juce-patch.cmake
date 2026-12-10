# Applies ONE patch to the JUCE that FetchContent fetched, once. Run by a FetchContent PATCH_COMMAND,
# whose working directory is the fetched JUCE:
#
#   find_package(Git REQUIRED)
#   set(RONE_JUCE_PATCHES "${CMAKE_CURRENT_SOURCE_DIR}/../Shared/juce-patches")
#   FetchContent_Declare(JUCE ...
#       PATCH_COMMAND "${CMAKE_COMMAND}" "-DGIT_EXECUTABLE=${GIT_EXECUTABLE}"
#                     "-DPATCH=${RONE_JUCE_PATCHES}/childprocess-double-close.patch"
#                     -P "${RONE_JUCE_PATCHES}/apply-juce-patch.cmake")
#
# - Idempotent: a JUCE that already has the change (a re-run of the patch step, a re-configure)
#   is left alone. A JUCE that has neither the old nor the new text fails the configure, so a
#   JUCE bump can never drop the fix without anyone noticing.
# - Whitespace-tolerant: JUCE keeps some files with CRLF in its own repository; the .patch is
#   stored byte for byte (.gitattributes) and applied with --ignore-whitespace, so an LF copy of
#   JUCE takes it too.
# - git apply, run inside a folder of ANOTHER repository, silently skips every file and still
#   says OK. GIT_CEILING_DIRECTORIES keeps git from looking above the JUCE folder, and the result
#   is checked afterwards (the patch must then apply in reverse).
# - FETCHCONTENT_SOURCE_DIR_JUCE (a shared JUCE folder, e.g. this PC's or the Mac's DEV builds)
#   skips every PATCH_COMMAND: such a build does not get the patch, by design (never write into
#   a folder other builds share).

cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED PATCH OR NOT EXISTS "${PATCH}")
    message(FATAL_ERROR "apply-juce-patch: -DPATCH=<file> is missing or does not exist (${PATCH}). "
                        "Shared/juce-patches comes with the rone-plugins monorepo: build the plugin inside it, "
                        "on a checkout that has that folder.")
endif()
if(NOT DEFINED GIT_EXECUTABLE OR NOT EXISTS "${GIT_EXECUTABLE}")
    find_program(GIT_EXECUTABLE git)
endif()
if(NOT GIT_EXECUTABLE)
    message(FATAL_ERROR "apply-juce-patch: git was not found")
endif()

set(_juce "${CMAKE_CURRENT_SOURCE_DIR}")          # in -P mode: the working directory
get_filename_component(_name "${PATCH}" NAME)
if(NOT EXISTS "${_juce}/modules/juce_core/juce_core.h")
    message(FATAL_ERROR "apply-juce-patch: ${_juce} is not a JUCE folder (no modules/juce_core) - ${_name} not applied")
endif()

# Every file the patch changes must be there (git would otherwise report "skipped" as success)
file(STRINGS "${PATCH}" _targets REGEX "^\\+\\+\\+ b/")
if(NOT _targets)
    message(FATAL_ERROR "apply-juce-patch: ${_name} names no file (no '+++ b/' line)")
endif()
foreach(_t IN LISTS _targets)
    string(REGEX REPLACE "^\\+\\+\\+ b/" "" _t "${_t}")
    string(STRIP "${_t}" _t)
    if(NOT EXISTS "${_juce}/${_t}")
        message(FATAL_ERROR "apply-juce-patch: ${_name}: ${_t} is not in this JUCE (${_juce})")
    endif()
endforeach()

get_filename_component(_above "${_juce}" DIRECTORY)
set(ENV{GIT_CEILING_DIRECTORIES} "${_above}")

function(_rone_git_apply out_rc out_err)
    execute_process(COMMAND "${GIT_EXECUTABLE}" apply --ignore-whitespace ${ARGN} "${PATCH}"
                    WORKING_DIRECTORY "${_juce}"
                    RESULT_VARIABLE _rc OUTPUT_QUIET ERROR_VARIABLE _err)
    set(${out_rc} "${_rc}" PARENT_SCOPE)
    set(${out_err} "${_err}" PARENT_SCOPE)
endfunction()

_rone_git_apply(_rc _err --reverse --check)
if(_rc EQUAL 0)
    message(STATUS "JUCE patch ${_name}: already in ${_juce}")
    return()
endif()

_rone_git_apply(_rc _err --check)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "JUCE patch ${_name} does not fit the JUCE in ${_juce}:\n${_err}\n"
                        "JUCE's code changed (a new JUCE tag?). Re-check the fix, then update or drop the patch.")
endif()

_rone_git_apply(_rc _err)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "JUCE patch ${_name}: git apply failed in ${_juce}:\n${_err}")
endif()

_rone_git_apply(_rc _err --reverse --check)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "JUCE patch ${_name}: git apply said OK but the change is not in ${_juce}:\n${_err}")
endif()

message(STATUS "JUCE patch ${_name}: applied to ${_juce}")
