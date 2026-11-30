include(FetchContent)

function(rod_add_tracy)
    set(TRACY_ENABLE ON)
    set(TRACY_STATIC ON)
    set(TRACY_ON_DEMAND ON)
    FetchContent_Declare(tracy
        GIT_REPOSITORY https://github.com/wolfpld/tracy.git
        GIT_TAG v0.14.1
        GIT_SHALLOW TRUE
        EXCLUDE_FROM_ALL
        SYSTEM
    )
    FetchContent_MakeAvailable(tracy)
endfunction()

rod_add_tracy()
add_library(Rod::Tracy ALIAS TracyClient)
