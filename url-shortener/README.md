Implemented URL shortener as per the [challenge description](https://codingchallenges.fyi/challenges/challenge-url-shortener).

## Dependencies
- [sqlite 3.54.1](https://www.sqlite.org/2026/sqlite-src-3540100.zip)
- [Crow 1.3.5](https://github.com/CrowCpp/Crow/archive/refs/tags/v1.3.5.zip)
- [Asio 1.30.2](https://think-async.com/Asio/)

These dependencies should be present in the project root directory.
- sqlite should be compiled into a library and the install folder should be present in the project root directory (pass path of sqlite3 installation folder to `CMAKE_PREFIX_PATH`).
    ```
    mkdir build; cd build
    ../configure --prefix=<install-path>
    make -j8 install
    ```
- Crow should be compiled with CMake (instructions below) and the install folder should be present in the project root directory (pass path of sqlite3 installation folder to `CMAKE_PREFIX_PATH`).
    ```
    mkdir build; cd build
    cmake -DCROW_BUILD_EXAMPLES=OFF -DCROW_BUILD_TESTS=OFF -DCMAKE_BUILD_TYPE=Release -DASIO_INCLUDE_DIR=/path/to/asio-1.30.2/include -DCMAKE_INSTALL_PREFIX=crow-1.3.5-install ..
    make -j8 install
    ```
- Asio should be downloaded and extracted in the project root directory
