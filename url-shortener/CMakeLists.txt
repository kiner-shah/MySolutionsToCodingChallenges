cmake_minimum_required(VERSION 3.14)
project(UrlShortener CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(KUrlShortener
    utils.cpp
    UrlShortenerApp.cpp
    SqliteManager.cpp 
    main.cpp)
if (WIN32 OR MSVC)
    # Need to copy clang_rt.asan_dbg_dynamic-x86_64.dll from
    # C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Tools\MSVC\<your-version>\bin\Hostx64\x64
    #target_compile_options(KUrlShortener PUBLIC /fsanitize=address /W4 /WX)
elseif (UNIX)
    # target_compile_options(KUrlShortener PUBLIC -fsanitize=address -Wall -Werror)
    # target_link_libraries(KUrlShortener PRIVATE -lasan)
endif()

find_package(SQLite3 MODULE REQUIRED)
find_package(Crow REQUIRED)
target_link_libraries(KUrlShortener PRIVATE SQLite::SQLite3 Crow::Crow)
