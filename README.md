# SARS-OOP-Project
University Timetable and Smart Room Reservation System using C++ OOP

## Run the web server

Requirements: a C++17 compiler, Git, and an internet connection the first
time you run the script. It fetches pinned Crow and standalone Asio sources
from their official repositories into the ignored `build/` directory, then
compiles and runs the server. CMake is not required for this workflow, and
the server stays in the foreground in the terminal where you start it.

From the project root:

```bash
./scripts/run_server.sh
```

Open <http://127.0.0.1:18080> in a browser and select **Check Connection**.
Keep the terminal open while using the page; press Ctrl+C to stop the server.

An optional CMake build is also available for environments with CMake 3.20 or
newer:

```bash
cmake -S . -B build
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/sars_server
```
