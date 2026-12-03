# Every saver tears its GL context down before it releases the window's device
# context: wglMakeCurrent(NULL, NULL), wglDeleteContext, then ReleaseDC. All
# thirteen used to release the DC first, while the context was still current
# on it. ReleaseDC is user32 rather than GL, so the recording stub never sees
# it and the order can only be checked in the source text.

if(NOT DEFINED REPO_ROOT)
    message(FATAL_ERROR "REPO_ROOT was not passed to check-teardown-order.cmake")
endif()

file(GLOB SOURCE_FILES "${REPO_ROOT}/src/*/*.cpp")

set(FAILURES "")
set(CHECKED_FILES 0)

foreach(source_file ${SOURCE_FILES})
    file(STRINGS "${source_file}" source_lines)
    set(line_number 0)
    set(detach_line 0)
    set(delete_line 0)
    set(release_line 0)

    foreach(source_line ${source_lines})
        math(EXPR line_number "${line_number} + 1")
        string(STRIP "${source_line}" stripped_line)
        if(stripped_line MATCHES "^(//|/[*]|[*])")
            continue()
        endif()

        if(stripped_line MATCHES "^wglMakeCurrent[(]NULL, NULL[)]")
            set(detach_line ${line_number})
        elseif(stripped_line MATCHES "^wglDeleteContext[(]")
            set(delete_line ${line_number})
        elseif(stripped_line MATCHES "^ReleaseDC[(]")
            set(release_line ${line_number})
        endif()
    endforeach()

    if(release_line EQUAL 0)
        continue()
    endif()
    math(EXPR CHECKED_FILES "${CHECKED_FILES} + 1")

    if(detach_line EQUAL 0 OR delete_line EQUAL 0)
        list(APPEND FAILURES "${source_file}: releases the DC but never detaches and deletes the context")
    elseif(NOT (detach_line LESS delete_line AND delete_line LESS release_line))
        list(APPEND FAILURES "${source_file}: ReleaseDC must follow wglMakeCurrent(NULL, NULL) and wglDeleteContext")
    endif()
endforeach()

list(LENGTH FAILURES failure_count)
if(failure_count GREATER 0)
    string(REPLACE ";" "\n  " failure_report "${FAILURES}")
    message(FATAL_ERROR "Found ${failure_count} saver(s) with the wrong teardown order:\n  ${failure_report}")
endif()

if(NOT CHECKED_FILES EQUAL 13)
    message(FATAL_ERROR "TeardownOrder: expected 13 savers that release a DC, found ${CHECKED_FILES}")
endif()

message(STATUS "TeardownOrder: checked ${CHECKED_FILES} savers")
