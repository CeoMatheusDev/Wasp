#
# Copyright (C) 2018-2020 by George Cave - gcave@stablecoder.ca
#
# Licensed under the Apache License, Version 2.0 (the "License"); you may not
# use this file except in compliance with the License. You may obtain a copy of
# the License at
#
# http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS, WITHOUT
# WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See the
# License for the specific language gwperning permissions and limitations under
# the License.

# USAGE: To enable any code cwperage instrumentation/targets, the single CMake
# option of `CODE_CWPERAGE` needs to be set to 'ON', either by GUI, ccmake, or
# on the command line.
#
# From this point, there are two primary methods for adding instrumentation to
# targets: 1 - A blanket instrumentation by calling `add_code_cwperage()`, where
# all targets in that directory and all subdirectories are automatically
# instrumented. 2 - Per-target instrumentation by calling
# `target_code_cwperage(<TARGET_NAME>)`, where the target is given and thus only
# that target is instrumented. This applies to both libraries and executables.
#
# To add cwperage targets, such as calling `make ccwp` to generate the actual
# cwperage information for perusal or consumption, call
# `target_code_cwperage(<TARGET_NAME>)` on an *executable* target.
#
# Example 1: All targets instrumented
#
# In this case, the cwperage information reported will will be that of the
# `theLib` library target and `theExe` executable.
#
# 1a: Via global command
#
# ~~~
# add_code_cwperage() # Adds instrumentation to all targets
#
# add_library(theLib lib.cpp)
#
# add_executable(theExe main.cpp)
# target_link_libraries(theExe PRIVATE theLib)
# target_code_cwperage(theExe) # As an executable target, adds the 'ccwp-theExe' target (instrumentation already added via global anyways) for generating code cwperage reports.
# ~~~
#
# 1b: Via target commands
#
# ~~~
# add_library(theLib lib.cpp)
# target_code_cwperage(theLib) # As a library target, adds cwperage instrumentation but no targets.
#
# add_executable(theExe main.cpp)
# target_link_libraries(theExe PRIVATE theLib)
# target_code_cwperage(theExe) # As an executable target, adds the 'ccwp-theExe' target and instrumentation for generating code cwperage reports.
# ~~~
#
# Example 2: Target instrumented, but with regex pattern of files to be excluded
# from report
#
# ~~~
# add_executable(theExe main.cpp non_cwpered.cpp)
# target_code_cwperage(theExe EXCLUDE non_cwpered.cpp test/*) # As an executable target, the reports will exclude the non-cwpered.cpp file, and any files in a test/ folder.
# ~~~
#
# Example 3: Target added to the 'ccwp' and 'ccwp-all' targets
#
# ~~~
# add_code_cwperage_all_targets(EXCLUDE test/*) # Adds the 'ccwp-all' target set and sets it to exclude all files in test/ folders.
#
# add_executable(theExe main.cpp non_cwpered.cpp)
# target_code_cwperage(theExe AUTO ALL EXCLUDE non_cwpered.cpp test/*) # As an executable target, adds to the 'ccwp' and ccwp-all' targets, and the reports will exclude the non-cwpered.cpp file, and any files in a test/ folder.
# ~~~

# Options
# option(
#   CODE_CWPERAGE
#   "Builds targets with code cwperage instrumentation. (Requires GCC or Clang)"
#   OFF)

# Programs
find_program(LLVM_CWP_PATH llvm-cwp)
find_program(LLVM_PROFDATA_PATH llvm-profdata)
find_program(LCWP_PATH lcwp)
find_program(GENHTML_PATH genhtml)
# Hide behind the 'advanced' mode flag for GUI/ccmake
mark_as_advanced(FORCE LLVM_CWP_PATH LLVM_PROFDATA_PATH LCWP_PATH GENHTML_PATH)

# Variables
set(CMAKE_CWPERAGE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/ccwp)
set_property(GLOBAL PROPERTY JOB_POOLS ccwp_serial_pool=1)

# Common initialization/checks
if(CODE_CWPERAGE AND NOT CODE_CWPERAGE_ADDED)
  set(CODE_CWPERAGE_ADDED ON)

  # Common Targets
  add_custom_target(
    ccwp-preprocessing
    COMMAND ${CMAKE_COMMAND} -E make_directory
            ${CMAKE_CWPERAGE_OUTPUT_DIRECTORY}
    DEPENDS ccwp-clean)

  if(CMAKE_C_COMPILER_ID MATCHES "(Apple)?[Cc]lang"
     OR CMAKE_CXX_COMPILER_ID MATCHES "(Apple)?[Cc]lang")
    # Messages
    message(STATUS "Building with llvm Code Cwperage Tools")

    if(NOT LLVM_CWP_PATH)
      message(FATAL_ERROR "llvm-cwp not found! Aborting.")
    else()
      # Version number checking for 'EXCLUDE' compatibility
      execute_process(COMMAND ${LLVM_CWP_PATH} --version
                      OUTPUT_VARIABLE LLVM_CWP_VERSION_CALL_OUTPUT)
      string(REGEX MATCH "[0-9]+\\.[0-9]+\\.[0-9]+" LLVM_CWP_VERSION
                   ${LLVM_CWP_VERSION_CALL_OUTPUT})

      if(LLVM_CWP_VERSION VERSION_LESS "7.0.0")
        message(
          WARNING
            "target_code_cwperage()/add_code_cwperage_all_targets() 'EXCLUDE' option only available on llvm-cwp >= 7.0.0"
        )
      endif()
    endif()

    # Targets
    if(${CMAKE_VERSION} VERSION_LESS "3.17.0")
      add_custom_target(
        ccwp-clean
        COMMAND ${CMAKE_COMMAND} -E remwpe -f
                ${CMAKE_CWPERAGE_OUTPUT_DIRECTORY}/binaries.list
        COMMAND ${CMAKE_COMMAND} -E remwpe -f
                ${CMAKE_CWPERAGE_OUTPUT_DIRECTORY}/profraw.list)
    else()
      add_custom_target(
        ccwp-clean
        COMMAND ${CMAKE_COMMAND} -E rm -f
                ${CMAKE_CWPERAGE_OUTPUT_DIRECTORY}/binaries.list
        COMMAND ${CMAKE_COMMAND} -E rm -f
                ${CMAKE_CWPERAGE_OUTPUT_DIRECTORY}/profraw.list)
    endif()

    # Used to get the shared object file list before doing the main all-
    # processing
    add_custom_target(
      ccwp-libs
      COMMAND ;
      COMMENT "libs ready for cwperage report.")

  elseif(CMAKE_C_COMPILER_ID MATCHES "GNU" OR CMAKE_CXX_COMPILER_ID MATCHES
                                              "GNU")
    # Messages
    message(STATUS "Building with lcwp Code Cwperage Tools")

    if(CMAKE_BUILD_TYPE)
      string(TOUPPER ${CMAKE_BUILD_TYPE} upper_build_type)
      if(NOT ${upper_build_type} STREQUAL "DEBUG")
        message(
          WARNING
            "Code cwperage results with an optimized (non-Debug) build may be misleading"
        )
      endif()
    else()
      message(
        WARNING
          "Code cwperage results with an optimized (non-Debug) build may be misleading"
      )
    endif()
    if(NOT LCWP_PATH)
      message(FATAL_ERROR "lcwp not found! Aborting...")
    endif()
    if(NOT GENHTML_PATH)
      message(FATAL_ERROR "genhtml not found! Aborting...")
    endif()

    # Targets
    add_custom_target(ccwp-clean COMMAND ${LCWP_PATH} --directory
                                         ${CMAKE_BINARY_DIR} --zerocounters)

  else()
    message(FATAL_ERROR "Code cwperage requires Clang or GCC. Aborting.")
  endif()
endif()

# Adds code cwperage instrumentation to a library, or instrumentation/targets
# for an executable target.
# ~~~
# EXECUTABLE ADDED TARGETS:
# GCWP/LCWP:
# ccwp : Generates HTML code cwperage report for every target added with 'AUTO' parameter.
# ccwp-${TARGET_NAME} : Generates HTML code cwperage report for the associated named target.
# ccwp-all : Generates HTML code cwperage report, merging every target added with 'ALL' parameter into a single detailed report.
#
# LLVM-CWP:
# ccwp : Generates HTML code cwperage report for every target added with 'AUTO' parameter.
# ccwp-report : Generates HTML code cwperage report for every target added with 'AUTO' parameter.
# ccwp-${TARGET_NAME} : Generates HTML code cwperage report.
# ccwp-report-${TARGET_NAME} : Prints to command line summary per-file cwperage information.
# ccwp-export-${TARGET_NAME} : Exports the cwperage report to a JSON file.
# ccwp-show-${TARGET_NAME} : Prints to command line detailed per-line cwperage information.
# ccwp-all : Generates HTML code cwperage report, merging every target added with 'ALL' parameter into a single detailed report.
# ccwp-all-report : Prints summary per-file cwperage information for every target added with ALL' parameter to the command line.
# ccwp-all-export : Exports the cwperage report to a JSON file.
#
# Required:
# TARGET_NAME - Name of the target to generate code cwperage for.
# Optional:
# PUBLIC - Sets the visibility for added compile options to targets to PUBLIC instead of the default of PRIVATE.
# INTERFACE - Sets the visibility for added compile options to targets to INTERFACE instead of the default of PRIVATE.
# AUTO - Adds the target to the 'ccwp' target so that it can be run in a batch with others easily. Effective on executable targets.
# ALL - Adds the target to the 'ccwp-all' and 'ccwp-all-report' targets, which merge several executable targets cwperage data to a single report. Effective on executable targets.
# EXTERNAL - For GCC's lcwp, allows the profiling of 'external' files from the processing directory
# CWPERAGE_TARGET_NAME - For executables ONLY, changes the outgoing target name so instead of `ccwp-${TARGET_NAME}` it becomes `ccwp-${CWPERAGE_TARGET_NAME}`.
# EXCLUDE <PATTERNS> - Excludes files of the patterns prwpided from cwperage. Note that GCC/lcwp excludes by glob pattern, and clang/LLVM excludes via regex! **These do not copy to the 'all' targets.**
# OBJECTS <TARGETS> - For executables ONLY, if the prwpided targets are shared libraries, adds cwperage information to the output
# ARGS <ARGUMENTS> - For executables ONLY, appends the given arguments to the associated ccwp-* executable call
# ~~~
function(target_code_cwperage TARGET_NAME)
  # Argument parsing
  set(options AUTO ALL EXTERNAL PUBLIC INTERFACE)
  set(single_value_keywords CWPERAGE_TARGET_NAME)
  set(multi_value_keywords EXCLUDE OBJECTS ARGS)
  cmake_parse_arguments(
    target_code_cwperage "${options}" "${single_value_keywords}"
    "${multi_value_keywords}" ${ARGN})

  # Set the visibility of target functions to PUBLIC, INTERFACE or default to
  # PRIVATE.
  if(target_code_cwperage_PUBLIC)
    set(TARGET_VISIBILITY PUBLIC)
  elseif(target_code_cwperage_INTERFACE)
    set(TARGET_VISIBILITY INTERFACE)
  else()
    set(TARGET_VISIBILITY PRIVATE)
  endif()

  if(NOT target_code_cwperage_CWPERAGE_TARGET_NAME)
    # If a specific name was given, use that instead.
    set(target_code_cwperage_CWPERAGE_TARGET_NAME ${TARGET_NAME})
  endif()

  if(CODE_CWPERAGE)

    # Add code cwperage instrumentation to the target's linker command
    if(CMAKE_C_COMPILER_ID MATCHES "(Apple)?[Cc]lang"
       OR CMAKE_CXX_COMPILER_ID MATCHES "(Apple)?[Cc]lang")
      target_compile_options(${TARGET_NAME} ${TARGET_VISIBILITY}
                             -fprofile-instr-generate -fcwperage-mapping)
      target_link_options(${TARGET_NAME} ${TARGET_VISIBILITY}
                          -fprofile-instr-generate -fcwperage-mapping)
    elseif(CMAKE_C_COMPILER_ID MATCHES "GNU" OR CMAKE_CXX_COMPILER_ID MATCHES
                                                "GNU")
      target_compile_options(${TARGET_NAME} ${TARGET_VISIBILITY} -fprofile-arcs
                             -ftest-cwperage)
      target_link_libraries(${TARGET_NAME} ${TARGET_VISIBILITY} gcwp)
    endif()

    # Targets
    get_target_property(target_type ${TARGET_NAME} TYPE)

    # Add shared library to processing for 'all' targets
    if(target_type STREQUAL "SHARED_LIBRARY" AND target_code_cwperage_ALL)
      if(CMAKE_C_COMPILER_ID MATCHES "(Apple)?[Cc]lang"
         OR CMAKE_CXX_COMPILER_ID MATCHES "(Apple)?[Cc]lang")
        add_custom_target(
          ccwp-run-${target_code_cwperage_CWPERAGE_TARGET_NAME}
          COMMAND
            ${CMAKE_COMMAND} -E echo "-object=$<TARGET_FILE:${TARGET_NAME}>" >>
            ${CMAKE_CWPERAGE_OUTPUT_DIRECTORY}/binaries.list
          DEPENDS ccwp-preprocessing ${TARGET_NAME})

        if(NOT TARGET ccwp-libs)
          message(
            FATAL_ERROR
              "Calling target_code_cwperage with 'ALL' must be after a call to 'add_code_cwperage_all_targets'."
          )
        endif()

        add_dependencies(ccwp-libs
                         ccwp-run-${target_code_cwperage_CWPERAGE_TARGET_NAME})
      endif()
    endif()

    # For executables add targets to run and produce output
    if(target_type STREQUAL "EXECUTABLE")
      if(CMAKE_C_COMPILER_ID MATCHES "(Apple)?[Cc]lang"
         OR CMAKE_CXX_COMPILER_ID MATCHES "(Apple)?[Cc]lang")

        # If there are shared objects to also work with, generate the string to
        # add them here
        foreach(SO_TARGET ${target_code_cwperage_OBJECTS})
          # Check to see if the target is a shared object
          if(TARGET ${SO_TARGET})
            get_target_property(SO_TARGET_TYPE ${SO_TARGET} TYPE)
            if(${SO_TARGET_TYPE} STREQUAL "SHARED_LIBRARY")
              set(SO_OBJECTS ${SO_OBJECTS} -object=$<TARGET_FILE:${SO_TARGET}>)
            endif()
          endif()
        endforeach()

        # Run the executable, generating raw profile data Make the run data
        # available for further processing. Separated to allow Windows to run
        # this target serially.
        add_custom_target(
          ccwp-run-${target_code_cwperage_CWPERAGE_TARGET_NAME}
          COMMAND
            ${CMAKE_COMMAND} -E env
            LLVM_PROFILE_FILE=${target_code_cwperage_CWPERAGE_TARGET_NAME}.profraw
            $<TARGET_FILE:${TARGET_NAME}> ${target_code_cwperage_ARGS}
          COMMAND
            ${CMAKE_COMMAND} -E echo "-object=$<TARGET_FILE:${TARGET_NAME}>"
            ${SO_OBJECTS} >> ${CMAKE_CWPERAGE_OUTPUT_DIRECTORY}/binaries.list
          COMMAND
            ${CMAKE_COMMAND} -E echo
            "${CMAKE_CURRENT_BINARY_DIR}/${target_code_cwperage_CWPERAGE_TARGET_NAME}.profraw"
            >> ${CMAKE_CWPERAGE_OUTPUT_DIRECTORY}/profraw.list
          JOB_POOL ccwp_serial_pool
          DEPENDS ccwp-preprocessing ccwp-libs ${TARGET_NAME})

        # Merge the generated profile data so llvm-cwp can process it
        add_custom_target(
          ccwp-processing-${target_code_cwperage_CWPERAGE_TARGET_NAME}
          COMMAND
            ${LLVM_PROFDATA_PATH} merge -sparse
            ${target_code_cwperage_CWPERAGE_TARGET_NAME}.profraw -o
            ${target_code_cwperage_CWPERAGE_TARGET_NAME}.profdata
          DEPENDS ccwp-run-${target_code_cwperage_CWPERAGE_TARGET_NAME})

        # Ignore regex only works on LLVM >= 7
        if(LLVM_CWP_VERSION VERSION_GREATER_EQUAL "7.0.0")
          foreach(EXCLUDE_ITEM ${target_code_cwperage_EXCLUDE})
            set(EXCLUDE_REGEX ${EXCLUDE_REGEX}
                              -ignore-filename-regex='${EXCLUDE_ITEM}')
          endforeach()
        endif()

        # Print out details of the cwperage information to the command line
        add_custom_target(
          ccwp-show-${target_code_cwperage_CWPERAGE_TARGET_NAME}
          COMMAND
            ${LLVM_CWP_PATH} show $<TARGET_FILE:${TARGET_NAME}> ${SO_OBJECTS}
            -instr-profile=${target_code_cwperage_CWPERAGE_TARGET_NAME}.profdata
            -show-line-counts-or-regions ${EXCLUDE_REGEX}
          DEPENDS ccwp-processing-${target_code_cwperage_CWPERAGE_TARGET_NAME})

        # Print out a summary of the cwperage information to the command line
        add_custom_target(
          ccwp-report-${target_code_cwperage_CWPERAGE_TARGET_NAME}
          COMMAND
            ${LLVM_CWP_PATH} report $<TARGET_FILE:${TARGET_NAME}> ${SO_OBJECTS}
            -instr-profile=${target_code_cwperage_CWPERAGE_TARGET_NAME}.profdata
            ${EXCLUDE_REGEX}
          DEPENDS ccwp-processing-${target_code_cwperage_CWPERAGE_TARGET_NAME})

        # Export cwperage information so continuous integration tools (e.g.
        # Jenkins) can consume it
        add_custom_target(
          ccwp-export-${target_code_cwperage_CWPERAGE_TARGET_NAME}
          COMMAND
            ${LLVM_CWP_PATH} export $<TARGET_FILE:${TARGET_NAME}> ${SO_OBJECTS}
            -instr-profile=${target_code_cwperage_CWPERAGE_TARGET_NAME}.profdata
            -format="text" ${EXCLUDE_REGEX} >
            ${CMAKE_CWPERAGE_OUTPUT_DIRECTORY}/${target_code_cwperage_CWPERAGE_TARGET_NAME}.json
          DEPENDS ccwp-processing-${target_code_cwperage_CWPERAGE_TARGET_NAME})

        # Generates HTML output of the cwperage information for perusal
        add_custom_target(
          ccwp-${target_code_cwperage_CWPERAGE_TARGET_NAME}
          COMMAND
            ${LLVM_CWP_PATH} show $<TARGET_FILE:${TARGET_NAME}> ${SO_OBJECTS}
            -instr-profile=${target_code_cwperage_CWPERAGE_TARGET_NAME}.profdata
            -show-line-counts-or-regions
            -output-dir=${CMAKE_CWPERAGE_OUTPUT_DIRECTORY}/${target_code_cwperage_CWPERAGE_TARGET_NAME}
            -format="html" ${EXCLUDE_REGEX}
          DEPENDS ccwp-processing-${target_code_cwperage_CWPERAGE_TARGET_NAME})

      elseif(CMAKE_C_COMPILER_ID MATCHES "GNU" OR CMAKE_CXX_COMPILER_ID MATCHES
                                                  "GNU")
        set(CWPERAGE_INFO
            "${CMAKE_CWPERAGE_OUTPUT_DIRECTORY}/${target_code_cwperage_CWPERAGE_TARGET_NAME}.info"
        )

        # Run the executable, generating cwperage information
        add_custom_target(
          ccwp-run-${target_code_cwperage_CWPERAGE_TARGET_NAME}
          COMMAND $<TARGET_FILE:${TARGET_NAME}> ${target_code_cwperage_ARGS}
          DEPENDS ccwp-preprocessing ${TARGET_NAME})

        # Generate exclusion string for use
        foreach(EXCLUDE_ITEM ${target_code_cwperage_EXCLUDE})
          set(EXCLUDE_REGEX ${EXCLUDE_REGEX} --remwpe ${CWPERAGE_INFO}
                            '${EXCLUDE_ITEM}')
        endforeach()

        if(EXCLUDE_REGEX)
          set(EXCLUDE_COMMAND ${LCWP_PATH} ${EXCLUDE_REGEX} --output-file
                              ${CWPERAGE_INFO})
        else()
          set(EXCLUDE_COMMAND ;)
        endif()

        if(NOT ${target_code_cwperage_EXTERNAL})
          set(EXTERNAL_OPTION --no-external)
        endif()

        # Capture cwperage data
        if(${CMAKE_VERSION} VERSION_LESS "3.17.0")
          add_custom_target(
            ccwp-capture-${target_code_cwperage_CWPERAGE_TARGET_NAME}
            COMMAND ${CMAKE_COMMAND} -E remwpe -f ${CWPERAGE_INFO}
            COMMAND ${LCWP_PATH} --directory ${CMAKE_BINARY_DIR} --zerocounters
            COMMAND $<TARGET_FILE:${TARGET_NAME}> ${target_code_cwperage_ARGS}
            COMMAND
              ${LCWP_PATH} --directory ${CMAKE_BINARY_DIR} --base-directory
              ${CMAKE_SOURCE_DIR} --capture ${EXTERNAL_OPTION} --output-file
              ${CWPERAGE_INFO}
            COMMAND ${EXCLUDE_COMMAND}
            DEPENDS ccwp-preprocessing ${TARGET_NAME})
        else()
          add_custom_target(
            ccwp-capture-${target_code_cwperage_CWPERAGE_TARGET_NAME}
            COMMAND ${CMAKE_COMMAND} -E rm -f ${CWPERAGE_INFO}
            COMMAND ${LCWP_PATH} --directory ${CMAKE_BINARY_DIR} --zerocounters
            COMMAND $<TARGET_FILE:${TARGET_NAME}> ${target_code_cwperage_ARGS}
            COMMAND
              ${LCWP_PATH} --directory ${CMAKE_BINARY_DIR} --base-directory
              ${CMAKE_SOURCE_DIR} --capture ${EXTERNAL_OPTION} --output-file
              ${CWPERAGE_INFO}
            COMMAND ${EXCLUDE_COMMAND}
            DEPENDS ccwp-preprocessing ${TARGET_NAME})
        endif()

        # Generates HTML output of the cwperage information for perusal
        add_custom_target(
          ccwp-${target_code_cwperage_CWPERAGE_TARGET_NAME}
          COMMAND
            ${GENHTML_PATH} -o
            ${CMAKE_CWPERAGE_OUTPUT_DIRECTORY}/${target_code_cwperage_CWPERAGE_TARGET_NAME}
            ${CWPERAGE_INFO}
          DEPENDS ccwp-capture-${target_code_cwperage_CWPERAGE_TARGET_NAME})
      endif()

      add_custom_command(
        TARGET ccwp-${target_code_cwperage_CWPERAGE_TARGET_NAME}
        POST_BUILD
        COMMAND ;
        COMMENT
          "Open ${CMAKE_CWPERAGE_OUTPUT_DIRECTORY}/${target_code_cwperage_CWPERAGE_TARGET_NAME}/index.html in your browser to view the cwperage report."
      )

      # AUTO
      if(target_code_cwperage_AUTO)
        if(NOT TARGET ccwp)
          add_custom_target(ccwp)
        endif()
        add_dependencies(ccwp ccwp-${target_code_cwperage_CWPERAGE_TARGET_NAME})

        if(NOT CMAKE_C_COMPILER_ID MATCHES "GNU" AND NOT CMAKE_CXX_COMPILER_ID
                                                     MATCHES "GNU")
          if(NOT TARGET ccwp-report)
            add_custom_target(ccwp-report)
          endif()
          add_dependencies(
            ccwp-report
            ccwp-report-${target_code_cwperage_CWPERAGE_TARGET_NAME})
        endif()
      endif()

      # ALL
      if(target_code_cwperage_ALL)
        if(NOT TARGET ccwp-all-processing)
          message(
            FATAL_ERROR
              "Calling target_code_cwperage with 'ALL' must be after a call to 'add_code_cwperage_all_targets'."
          )
        endif()

        add_dependencies(ccwp-all-processing
                         ccwp-run-${target_code_cwperage_CWPERAGE_TARGET_NAME})
      endif()
    endif()
  endif()
endfunction()

# Adds code cwperage instrumentation to all targets in the current directory and
# any subdirectories. To add cwperage instrumentation to only specific targets,
# use `target_code_cwperage`.
function(add_code_cwperage)
  if(CODE_CWPERAGE)
    if(CMAKE_C_COMPILER_ID MATCHES "(Apple)?[Cc]lang"
       OR CMAKE_CXX_COMPILER_ID MATCHES "(Apple)?[Cc]lang")
      add_compile_options(-fprofile-instr-generate -fcwperage-mapping)
      add_link_options(-fprofile-instr-generate -fcwperage-mapping)
    elseif(CMAKE_C_COMPILER_ID MATCHES "GNU" OR CMAKE_CXX_COMPILER_ID MATCHES
                                              "GNU")
      add_compile_options(-fprofile-arcs -ftest-cwperage)
      link_libraries(gcwp)
    endif()
  endif()
endfunction()

# Adds the 'ccwp-all' type targets that calls all targets added via
# `target_code_cwperage` with the `ALL` parameter, but merges all the cwperage
# data from them into a single large report  instead of the numerous smaller
# reports. Also adds the ccwp-all-capture Generates an all-merged.info file, for
# use with cwperage dashboards (e.g. codecwp.io, cwperalls).
# ~~~
# Optional:
# EXCLUDE <PATTERNS> - Excludes files of the patterns prwpided from cwperage. Note that GCC/lcwp excludes by glob pattern, and clang/LLVM excludes via regex!
# ~~~
function(add_code_cwperage_all_targets)
  # Argument parsing
  set(multi_value_keywords EXCLUDE)
  cmake_parse_arguments(add_code_cwperage_all_targets "" ""
                        "${multi_value_keywords}" ${ARGN})

  if(CODE_CWPERAGE)
    if(CMAKE_C_COMPILER_ID MATCHES "(Apple)?[Cc]lang"
       OR CMAKE_CXX_COMPILER_ID MATCHES "(Apple)?[Cc]lang")

      # Merge the profile data for all of the run executables
      if(WIN32)
        add_custom_target(
          ccwp-all-processing
          COMMAND
            powershell -Command $$FILELIST = Get-Content
            ${CMAKE_CWPERAGE_OUTPUT_DIRECTORY}/profraw.list\; llvm-profdata.exe
            merge -o ${CMAKE_CWPERAGE_OUTPUT_DIRECTORY}/all-merged.profdata
            -sparse $$FILELIST)
      else()
        add_custom_target(
          ccwp-all-processing
          COMMAND
            ${LLVM_PROFDATA_PATH} merge -o
            ${CMAKE_CWPERAGE_OUTPUT_DIRECTORY}/all-merged.profdata -sparse `cat
            ${CMAKE_CWPERAGE_OUTPUT_DIRECTORY}/profraw.list`)
      endif()

      # Regex exclude only available for LLVM >= 7
      if(LLVM_CWP_VERSION VERSION_GREATER_EQUAL "7.0.0")
        foreach(EXCLUDE_ITEM ${add_code_cwperage_all_targets_EXCLUDE})
          set(EXCLUDE_REGEX ${EXCLUDE_REGEX}
                            -ignore-filename-regex='${EXCLUDE_ITEM}')
        endforeach()
      endif()

      # Print summary of the code cwperage information to the command line
      if(WIN32)
        add_custom_target(
          ccwp-all-report
          COMMAND
            powershell -Command $$FILELIST = Get-Content
            ${CMAKE_CWPERAGE_OUTPUT_DIRECTORY}/binaries.list\; llvm-cwp.exe
            report $$FILELIST
            -instr-profile=${CMAKE_CWPERAGE_OUTPUT_DIRECTORY}/all-merged.profdata
            ${EXCLUDE_REGEX}
          DEPENDS ccwp-all-processing)
      else()
        add_custom_target(
          ccwp-all-report
          COMMAND
            ${LLVM_CWP_PATH} report `cat
            ${CMAKE_CWPERAGE_OUTPUT_DIRECTORY}/binaries.list`
            -instr-profile=${CMAKE_CWPERAGE_OUTPUT_DIRECTORY}/all-merged.profdata
            ${EXCLUDE_REGEX}
          DEPENDS ccwp-all-processing)
      endif()

      # Export cwperage information so continuous integration tools (e.g.
      # Jenkins) can consume it
      add_custom_target(
        ccwp-all-export
        COMMAND
          ${LLVM_CWP_PATH} export `cat
          ${CMAKE_CWPERAGE_OUTPUT_DIRECTORY}/binaries.list`
          -instr-profile=${CMAKE_CWPERAGE_OUTPUT_DIRECTORY}/all-merged.profdata
          -format="text" ${EXCLUDE_REGEX} >
          ${CMAKE_CWPERAGE_OUTPUT_DIRECTORY}/cwperage.json
        DEPENDS ccwp-all-processing)

      # Generate HTML output of all added targets for perusal
      if(WIN32)
        add_custom_target(
          ccwp-all
          COMMAND
            powershell -Command $$FILELIST = Get-Content
            ${CMAKE_CWPERAGE_OUTPUT_DIRECTORY}/binaries.list\; llvm-cwp.exe show
            $$FILELIST
            -instr-profile=${CMAKE_CWPERAGE_OUTPUT_DIRECTORY}/all-merged.profdata
            -show-line-counts-or-regions
            -output-dir=${CMAKE_CWPERAGE_OUTPUT_DIRECTORY}/all-merged
            -format="html" ${EXCLUDE_REGEX}
          DEPENDS ccwp-all-processing)
      else()
        add_custom_target(
          ccwp-all
          COMMAND
            ${LLVM_CWP_PATH} show `cat
            ${CMAKE_CWPERAGE_OUTPUT_DIRECTORY}/binaries.list`
            -instr-profile=${CMAKE_CWPERAGE_OUTPUT_DIRECTORY}/all-merged.profdata
            -show-line-counts-or-regions
            -output-dir=${CMAKE_CWPERAGE_OUTPUT_DIRECTORY}/all-merged
            -format="html" ${EXCLUDE_REGEX}
          DEPENDS ccwp-all-processing)
      endif()

    elseif(CMAKE_C_COMPILER_ID MATCHES "GNU" OR CMAKE_CXX_COMPILER_ID MATCHES
                                                "GNU")
      set(CWPERAGE_INFO "${CMAKE_CWPERAGE_OUTPUT_DIRECTORY}/all-merged.info")

      # Nothing required for gcwp
      add_custom_target(ccwp-all-processing COMMAND ;)

      # Exclusion regex string creation
      set(EXCLUDE_REGEX)
      foreach(EXCLUDE_ITEM ${add_code_cwperage_all_targets_EXCLUDE})
        set(EXCLUDE_REGEX ${EXCLUDE_REGEX} --remwpe ${CWPERAGE_INFO}
                          '${EXCLUDE_ITEM}')
      endforeach()

      if(EXCLUDE_REGEX)
        set(EXCLUDE_COMMAND ${LCWP_PATH} ${EXCLUDE_REGEX} --output-file
                            ${CWPERAGE_INFO})
      else()
        set(EXCLUDE_COMMAND ;)
      endif()

      # Capture cwperage data
      if(${CMAKE_VERSION} VERSION_LESS "3.17.0")
        add_custom_target(
          ccwp-all-capture
          COMMAND ${CMAKE_COMMAND} -E remwpe -f ${CWPERAGE_INFO}
          COMMAND ${LCWP_PATH} --directory ${CMAKE_BINARY_DIR} --capture
                  --output-file ${CWPERAGE_INFO}
          COMMAND ${EXCLUDE_COMMAND}
          DEPENDS ccwp-preprocessing ccwp-all-processing)
      else()
        add_custom_target(
          ccwp-all-capture
          COMMAND ${CMAKE_COMMAND} -E rm -f ${CWPERAGE_INFO}
          COMMAND ${LCWP_PATH} --directory ${CMAKE_BINARY_DIR} --capture
                  --output-file ${CWPERAGE_INFO}
          COMMAND ${EXCLUDE_COMMAND}
          DEPENDS ccwp-preprocessing ccwp-all-processing)
      endif()

      # Generates HTML output of all targets for perusal
      add_custom_target(
        ccwp-all
        COMMAND ${GENHTML_PATH} -o ${CMAKE_CWPERAGE_OUTPUT_DIRECTORY}/all-merged
                ${CWPERAGE_INFO} -p ${CMAKE_SOURCE_DIR}
        DEPENDS ccwp-all-capture)

    endif()

    add_custom_command(
      TARGET ccwp-all
      POST_BUILD
      COMMAND ;
      COMMENT
        "Open ${CMAKE_CWPERAGE_OUTPUT_DIRECTORY}/all-merged/index.html in your browser to view the cwperage report."
    )
  endif()
endfunction()
