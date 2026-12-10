# SARS - University Timetable and Smart Room Reservation System

**CC211 Object-Oriented Programming Semester Project**

SARS is a local university scheduling demonstration built with **C++17 OOP**, **Crow**, and a simple **HTML/CSS/JavaScript** interface. Teachers can create or reschedule lectures, students can inspect section timetables, and the C++ program checks several rules before accepting a reservation.

## What makes SARS more than a booking form?

- Detects overlapping reservations for the **same room, teacher, or student section**.
- Checks whether the room can seat the section.
- Distinguishes **Theory** and **Lab** sessions through real C++ inheritance and virtual functions. Practical labs must use a laboratory; a laboratory can also host theory lectures.
- Finds **alternative available rooms and time slots**, taking the selected teacher, section, session type, and room capacity into account.
- Validates rescheduling before updating a booking.
- Saves bookings to disk and restores them after a restart. File replacement uses a temporary file to avoid truncating the previous timetable on a failed write.

The system is a **semester-project demonstration**, not a full university administration system. The teacher, room, and section catalogs are fixed; demo user login and role permissions are included, but there is no full administrative dashboard or automatic semester timetable generator.

## Run on Ubuntu

Install the basic tools if you do not already have them: a **C++17-capable `g++` compiler**, Git and an internet connection for the first dependency download. CMake is **optional**. No Node.js runtime or database is required to run the website.

Open a terminal in the project folder:

```bash
./scripts/run_server.sh
```

Open **http://127.0.0.1:18080**. Keep the terminal running. Press **Ctrl+C** to stop the program.

The terminal displays six temporary **demo login accounts** at startup. Select an account from the sign-in form and enter the password shown beside that username. For example, `teacher101` opens the teacher view, and `student1` opens the CS-A student view. Each account has its own randomly generated password, which **changes whenever the server restarts**. Passwords are not committed to Git or embedded in the webpage.

Sessions expire after one hour, and signing out invalidates the session. Use one teacher account and one student account during the TA demonstration to show the difference between authentication and authorization.

The build script fetches and verifies the following dependency commits into the ignored `build/` folder:

| Dependency | Source revision |
| --- | --- |
| Crow 1.2.1 | `575146274a8f1d8b7a455b71566325d5b15699ad` |
| standalone Asio | `12e0ce9e0500bf0f247dbd1ae894272656456079` |

After the first build, dependencies can be reused without another download. The script recompiles the backend when started.

### Run tests

```bash
./scripts/run_tests.sh
```

This checks the original booking and file tests and the new OOP/compatibility tests. If Node.js is installed, the script also checks JavaScript syntax.

An optional CMake build also works:

```bash
cmake -S . -B build/cmake
cmake --build build/cmake --parallel 2
ctest --test-dir build/cmake --output-on-failure
```

If the connection fails in the browser, verify that the server terminal is still running and open `http://127.0.0.1:18080/api/health`.

## Authentication and permissions

| Account | Available actions |
| --- | --- |
| Teacher (`teacher101`, `teacher102`, `teacher103`) | View section timetables, check rooms, get suggestions, create bookings **only under their own teacher ID**, reschedule **only their own lectures**. |
| Student (`student1`, `student2`, `student3`) | View only their **assigned section's** timetable. No room bookings, suggestions, or rescheduling. |
| Read-only demo visitor | When `SARS_READ_ONLY=1`, inspect sample timetables, rooms, and suggestions. Writes are forbidden. |

C++ enforces these rules in the Crow routes even if someone sends HTTP requests directly. Hiding buttons in JavaScript is **not** the security check. No admin account is included because the university catalogs are intentionally fixed for this semester demo.

## How to use the website

1. **Sign in:** Choose a teacher or student demo account, using the password printed in the server terminal.
2. **Section timetable:** Select a section to view its saved lectures.
3. **Room availability (teacher):** Select a date, start/end time, session type and student count. The system explains why each room is suitable or unsuitable.
4. **Book a lecture (teacher):** Choose a subject, Theory/Lab, teacher, section, room, date and time.
5. **Suggest Available Slots (teacher):** Uses the C++ booking rules to propose up to six alternatives from the selected day and next two days. Click **Use slot** to copy an option into the booking form; then confirm by clicking **Book Lecture**.
6. **Reschedule a lecture (teacher):** Select a saved booking and change its date, time or room. Its teacher, section, subject and session type remain unchanged.

**Demo example:** CS-A has 30 students. Computer Lab 1 has only 25 seats, so a 30-student lab cannot be booked there. A theory classroom cannot host a practical lab. Computer Lab 2 has 65 seats and is a suitable laboratory if no other conflict exists.

## Where the code lives

```text
SARS-OOP-Project/
  backend/
    include/           Class declarations (.h), including AuthManager.h
    src/               C++ implementations (.cpp), advisor and Crow server
    tests/             C++ tests
  frontend/
    index.html         Forms and tables
    css/style.css      Basic styling
    js/app.js          Browser requests and rendering
  data/
    lecture_bookings.txt  Locally generated bookings (ignored by Git)
  scripts/
    build_server.sh    Compile the C++ server
    run_server.sh      Build and start the server
    run_tests.sh       Compile and run all C++ test suites
  CMakeLists.txt        Optional CMake build
```

### C++ class responsibilities

| Class | Responsibility |
| --- | --- |
| `AuthManager` | Temporary demo accounts, session tokens, sign-in and sign-out |
| `Room` | Base room information, capacity, virtual room suitability |
| `Classroom`, `LabRoom` | Derived types with overridden session rules |
| `Teacher` | Teacher identity |
| `Section` | Student section and student count |
| `Lecture` | Booking ID, subject, type, teacher, section, room, date and time |
| `ScheduleAdvisor` | Recommend available room/time alternatives using the booking rules |
| `BookingManager` | Detect clashes, book lectures, check availability and reschedule |
| `FileManager` | Read and atomically replace the bookings text file |

The main decisions are made in **C++**, not JavaScript. Crow receives HTTP requests from the website and calls the appropriate C++ methods.

## Saved data and backwards compatibility

The `data/lecture_bookings.txt` file stays local and is intentionally not published to GitHub. Existing eight-field records load as `Theory` sessions. Newly saved records include a ninth, quoted `session_type` field (`"Theory"` or `"Lab"`).

A missing/empty booking file produces three example lectures. A malformed file or a saved lecture that refers to a missing catalog item is **not overwritten**; the API reports a storage error instead. The generated `data/lecture_bookings.txt` is **ignored by Git** so personal demo bookings are not accidentally shared when pushing the project. When updating an existing checkout, the publication script preserves its local booking file.

**When updating an older project folder:** keep a backup of `data/lecture_bookings.txt`. The upload helper makes a dated backup and never copies any booking-data file.

You can use an alternate bookings file without touching the saved one:

```bash
SARS_DATA_FILE=/tmp/sars_demo_bookings.txt ./scripts/run_server.sh
```

## API summary

| Method | Route | Purpose |
| --- | --- | --- |
| POST | `/api/auth/login` | Authenticate demo account and set an HttpOnly session cookie |
| GET | `/api/auth/me` | Return the signed-in role and assigned teacher or section |
| POST | `/api/auth/logout` | Revoke session and clear cookie |
| GET | `/api/health` | Backend/storage status and read-only flag |
| GET | `/api/rooms` | Room name, type and capacity |
| GET | `/api/teachers` | Demo teacher catalog |
| GET | `/api/sections` | Demo section catalog |
| GET | `/api/bookings` | List current bookings |
| GET | `/api/timetable?section_id=1` | Section timetable |
| GET | `/api/availability` | Check all rooms for a date, time, capacity and session type |
| GET | `/api/suggestions` | Find suitable room/time alternatives for a teacher and section |
| POST | `/api/bookings` | Book after C++ checks |
| PUT | `/api/bookings/<id>` | Validate and reschedule |

## Security and deployment limitations

By default, the server binds to `127.0.0.1` for local use. Editable routes require a local demo login and enforce teacher ownership in C++. Login uses temporary per-startup credentials and in-memory sessions, not a durable university identity service. **Do not publicly expose writable mode.**

For a public demonstration, run with `SARS_READ_ONLY=1`; visitors enter a guest read-only view and booking/rescheduling writes return HTTP 403. External binding is blocked unless read-only mode is enabled. Public deployment files are intentionally not included in this source-only package.

Demo login is deliberately local-only: session cookies do not have HTTPS-only `Secure` mode on HTTP localhost; passwords are not stored as salted hashes and there is no rate limiting, account management, or server-side CSRF token. Production authentication would require those controls alongside HTTPS, a persistent user store, and a proper identity provider.

SARS is designed for **one server process with a local data file**. It does not provide multi-process database coordination. The local mode is the complete, editable semester-project version.

## Project status

The 18 original unit tests, 18 advanced unit tests, and 12 authentication unit tests pass in this updated package. Local API checks also verified student/teacher permissions, teacher-only writes, logout, and read-only guest access. The JavaScript syntax check passed. A complete local browser visual walkthrough should still be repeated on your Ubuntu laptop. On your laptop, repeat a student login, teacher login, a valid booking, a rejected conflicting booking, rescheduling, and restart persistence. No GitHub commit, push or live deployment was performed as part of this handoff.
