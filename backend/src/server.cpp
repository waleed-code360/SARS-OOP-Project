#include <crow.h>
#include <optional>
#include "../include/AuthManager.h"
#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <vector>
#include "../include/BookingManager.h"
#include "../include/Lecture.h"
#include "../include/Room.h"
#include "../include/Section.h"
#include "../include/ScheduleAdvisor.h"
#include "../include/Teacher.h"

#ifndef SARS_FRONTEND_DIR
#define SARS_FRONTEND_DIR "frontend"
#endif

namespace {
const std::string DEFAULT_BOOKING_FILE = "data/lecture_bookings.txt";

struct AppState {
    AuthManager auth;
    BookingManager bookingManager;
    std::vector<std::unique_ptr<Room>> rooms;
    std::vector<Teacher> teachers{
        Teacher(101, "Dr. Ada Lovelace"),
        Teacher(102, "Dr. Alan Turing"),
        Teacher(103, "Prof. Grace Hopper")};
    std::vector<Section> sections{
        Section(1, "CS-A", 30),
        Section(2, "CS-B", 24),
        Section(3, "CS-C", 55)};
    std::mutex mutex;
    std::string bookingFile = DEFAULT_BOOKING_FILE;
    std::string storageError;
    bool storageReady = false;
    bool readOnly = false;

    AppState() {
        rooms.push_back(std::make_unique<Classroom>("Science Hall 101", 50));
        rooms.push_back(std::make_unique<LabRoom>("Computer Lab 1", 25));
        rooms.push_back(std::make_unique<Classroom>("Lecture Hall A", 100));
        rooms.push_back(std::make_unique<LabRoom>("Computer Lab 2", 65));
        rooms.push_back(std::make_unique<Classroom>("Classroom 204", 65));
        rooms.push_back(std::make_unique<Classroom>("Seminar Hall", 80));
    }
};

bool validateSavedCatalog(const AppState& state, std::string& reason);

std::string todayDate() {
    const std::time_t now = std::chrono::system_clock::to_time_t(
        std::chrono::system_clock::now());
    const std::tm* localTime = std::localtime(&now);
    if (localTime == nullptr) {
        return "2026-12-07";
    }

    std::ostringstream date;
    date << std::put_time(localTime, "%Y-%m-%d");
    return date.str();
}

void initializeBookings(AppState& state) {
    if (const char* readonly = std::getenv("SARS_READ_ONLY")) {
        state.readOnly = std::string(readonly) == "1";
    }
    if (const char* path = std::getenv("SARS_DATA_FILE")) {
        if (*path != '\0') {
            state.bookingFile = path;
        }
    }

    if (!state.bookingManager.loadBookings(state.storageError,
                                           state.bookingFile)) {
        std::cerr << "Could not load saved bookings: "
                  << state.storageError << "\n";
        return;
    }

    if (!validateSavedCatalog(state, state.storageError)) {
        std::cerr << "Invalid saved timetable: " << state.storageError << "\n";
        return;
    }
    state.storageReady = true;
    if (!state.bookingManager.getLectures().empty()) {
        std::cout << "Loaded "
                  << state.bookingManager.getLectures().size()
                  << " saved lecture(s); demo bookings were not added.\n";
        return;
    }

    const std::string date = todayDate();
    const Lecture samples[] = {
        Lecture(1, "C++ Programming", 101, 1, "Science Hall 101",
                date, "09:00", "10:00"),
        Lecture(2, "Discrete Mathematics", 102, 2, "Computer Lab 1",
                date, "10:00", "11:00"),
        Lecture(3, "Data Structures", 103, 3, "Lecture Hall A",
                date, "11:00", "12:00")};

    for (const Lecture& sample : samples) {
        const Section* section = nullptr;
        const Room* room = nullptr;
        for (const Section& candidate : state.sections) {
            if (candidate.getId() == sample.getSectionId()) {
                section = &candidate;
                break;
            }
        }
        for (const auto& candidate : state.rooms) {
            if (candidate->getName() == sample.getRoomName()) {
                room = candidate.get();
                break;
            }
        }

        if (section == nullptr || room == nullptr ||
            !state.bookingManager.addLecture(sample, *section, *room,
                                              state.storageError)) {
            state.storageReady = false;
            std::cerr << "Could not add demo booking: "
                      << state.storageError << "\n";
            return;
        }
    }

    if (!state.readOnly &&
        !state.bookingManager.saveBookings(state.storageError,
                                            state.bookingFile)) {
        state.storageReady = false;
        std::cerr << "Could not save demo bookings: "
                  << state.storageError << "\n";
        return;
    }
    std::cout << "Created three demo bookings for " << date << ".\n";
}

crow::response jsonResponse(int status, crow::json::wvalue body) {
    crow::response response(status);
    response.set_header("Content-Type", "application/json; charset=utf-8");
    response.body = body.dump();
    return response;
}

crow::response messageResponse(int status, bool success,
                               const std::string& message) {
    crow::json::wvalue body;
    body["success"] = success;
    body["message"] = message;
    return jsonResponse(status, std::move(body));
}

bool parseInteger(const std::string& text, int& value) {
    if (text.empty()) {
        return false;
    }

    int parsed = 0;
    const char* first = text.data();
    const char* last = first + text.size();
    const auto result = std::from_chars(first, last, parsed);
    if (result.ec != std::errc() || result.ptr != last) {
        return false;
    }

    value = parsed;
    return true;
}

bool getQueryValue(const crow::request& request, const char* key,
                   std::string& value) {
    const char* parameter = request.url_params.get(key);
    if (parameter == nullptr || *parameter == '\0') {
        return false;
    }
    value = parameter;
    return true;
}

bool readStringField(const crow::json::rvalue& body, const char* field,
                     std::string& value) {
    if (!body.has(field) ||
        body[field].t() != crow::json::type::String) {
        return false;
    }
    value = body[field].s();
    return true;
}

bool readIntegerField(const crow::json::rvalue& body, const char* field,
                      int& value) {
    if (!body.has(field) ||
        body[field].t() != crow::json::type::Number) {
        return false;
    }

    const double number = body[field].d();
    if (number < std::numeric_limits<int>::min() ||
        number > std::numeric_limits<int>::max() ||
        number != static_cast<int>(number)) {
        return false;
    }

    value = static_cast<int>(number);
    return true;
}

const Room* findRoom(const AppState& state, const std::string& name) {
    for (const auto& room : state.rooms) {
        if (room->getName() == name) {
            return room.get();
        }
    }
    return nullptr;
}

const Section* findSection(const AppState& state, int id) {
    for (const Section& section : state.sections) {
        if (section.getId() == id) {
            return &section;
        }
    }
    return nullptr;
}

const Teacher* findTeacher(const AppState& state, int id) {
    for (const Teacher& teacher : state.teachers) {
        if (teacher.getId() == id) {
            return &teacher;
        }
    }
    return nullptr;
}

bool validateSavedCatalog(const AppState& state, std::string& reason) {
    for (const Lecture& lecture : state.bookingManager.getLectures()) {
        const Room* room = findRoom(state, lecture.getRoomName());
        const Section* section = findSection(state, lecture.getSectionId());
        if (!room || !section || !findTeacher(state, lecture.getTeacherId())) {
            reason = "Saved lecture " + std::to_string(lecture.getId()) +
                     " refers to an unknown room, teacher, or section.";
            return false;
        }
        if (!room->canFit(section->getStudentCount()) ||
            !room->canHost(lecture.getSessionType())) {
            reason = "Saved lecture " + std::to_string(lecture.getId()) +
                     " does not satisfy room capacity or session type.";
            return false;
        }
    }
    reason.clear();
    return true;
}

std::string teacherName(const AppState& state, int id) {
    const Teacher* teacher = findTeacher(state, id);
    return teacher == nullptr ? "Unknown teacher" : teacher->getName();
}

std::string sectionName(const AppState& state, int id) {
    const Section* section = findSection(state, id);
    return section == nullptr ? "Unknown section" : section->getName();
}

crow::json::wvalue lectureToJson(const AppState& state,
                                 const Lecture& lecture) {
    crow::json::wvalue item;
    item["id"] = lecture.getId();
    item["subject"] = lecture.getSubject();
    item["teacher_id"] = lecture.getTeacherId();
    item["teacher_name"] = teacherName(state, lecture.getTeacherId());
    item["section_id"] = lecture.getSectionId();
    item["section_name"] = sectionName(state, lecture.getSectionId());
    item["room_name"] = lecture.getRoomName();
    item["date"] = lecture.getDate();
    item["start_time"] = lecture.getStartTime();
    item["end_time"] = lecture.getEndTime();
    item["session_type"] = lecture.getSessionType();
    return item;
}

crow::json::wvalue::list lectureList(const AppState& state,
                                     const std::vector<Lecture>& lectures,
                                     int sectionId = 0) {
    crow::json::wvalue::list list;
    for (const Lecture& lecture : lectures) {
        if (sectionId != 0 && lecture.getSectionId() != sectionId) {
            continue;
        }
        list.emplace_back(lectureToJson(state, lecture));
    }
    return list;
}

std::string sessionCookie(const crow::request& request) {
    const std::string cookies = request.get_header_value("Cookie");
    std::istringstream input(cookies);
    std::string part;
    while (std::getline(input, part, ';')) {
        const auto first = part.find_first_not_of(' ');
        if (first != std::string::npos &&
            part.substr(first, 13) == "sars_session=") {
            return part.substr(first + 13);
        }
    }
    return "";
}

std::optional<UserIdentity> signedInUser(const crow::request& request,
                                         AppState& state) {
    const auto user = state.auth.getUser(sessionCookie(request));
    if (user) return user;
    if (state.readOnly) {
        return UserIdentity{"demo", "Public Demo", "guest", 0, 0};
    }
    return std::nullopt;
}

crow::response loginRequired() {
    return messageResponse(401, false, "Please sign in to continue.");
}

crow::response teacherRequired() {
    return messageResponse(403, false, "Teacher access is required.");
}

crow::json::wvalue userToJson(const UserIdentity& user) {
    crow::json::wvalue item;
    item["username"] = user.username;
    item["display_name"] = user.displayName;
    item["role"] = user.role;
    item["teacher_id"] = user.teacherId;
    item["section_id"] = user.sectionId;
    return item;
}

int bookingFailureStatus(const std::string& reason) {
    if (reason.find("conflict") != std::string::npos ||
        reason.find("capacity") != std::string::npos ||
        reason.find("Room type") != std::string::npos ||
        reason.find("already exists") != std::string::npos) {
        return 409;
    }
    return 400;
}

crow::response serveFrontendFile(const std::string& fileName,
                                 const std::string& contentType) {
    const std::filesystem::path filePath =
        std::filesystem::path(SARS_FRONTEND_DIR) / fileName;
    std::ifstream input(filePath, std::ios::binary);
    if (!input.is_open()) {
        return crow::response(404, "Frontend file not found.");
    }

    std::ostringstream content;
    content << input.rdbuf();
    if (input.bad()) {
        return crow::response(500, "Could not read frontend file.");
    }

    crow::response response(content.str());
    response.set_header("Content-Type", contentType);
    return response;
}

crow::response getAvailability(const crow::request& request,
                               AppState& state) {
    std::string date;
    std::string startTime;
    std::string endTime;
    std::string studentCountText;
    int studentCount = 0;
    if (!getQueryValue(request, "date", date) ||
        !getQueryValue(request, "start_time", startTime) ||
        !getQueryValue(request, "end_time", endTime) ||
        !getQueryValue(request, "student_count", studentCountText) ||
        !parseInteger(studentCountText, studentCount) || studentCount <= 0) {
        return messageResponse(
            400, false,
            "Provide date, start_time, end_time, and a positive student_count.");
    }

    std::string sessionType = "Theory";
    if (getQueryValue(request, "session_type", sessionType) &&
        sessionType != "Theory" && sessionType != "Lab") {
        return messageResponse(400, false, "Invalid session type.");
    }

    const Section searchSection(-1, "Availability search", studentCount);
    const LabRoom validationRoom("Availability validation", 1);
    const Lecture validationLecture(
        -1, "Availability search", -1, -1, validationRoom.getName(),
        date, startTime, endTime, sessionType);
    std::string reason;
    if (!state.bookingManager.checkLectureAvailability(
            validationLecture, searchSection, validationRoom, reason) &&
        reason.find("capacity") == std::string::npos) {
        return messageResponse(400, false, reason);
    }

    crow::json::wvalue::list rooms;
    for (const auto& room : state.rooms) {
        const Lecture candidate(-1, "Availability search", -1, -1,
                                room->getName(), date, startTime, endTime,
                                sessionType);
        const bool available = state.bookingManager.checkLectureAvailability(
            candidate, searchSection, *room, reason);
        crow::json::wvalue item;
        item["name"] = room->getName();
        item["capacity"] = room->getCapacity();
        item["room_type"] = room->getType();
        item["available"] = available;
        item["reason"] = available ? "" : reason;
        rooms.emplace_back(std::move(item));
    }

    crow::json::wvalue response;
    response["rooms"] = std::move(rooms);
    return jsonResponse(200, std::move(response));
}

crow::response getSuggestions(const crow::request& request, AppState& state) {
    std::string date;
    std::string startTime;
    std::string endTime;
    std::string sessionType;
    std::string teacherText;
    std::string sectionText;
    int teacherId = 0;
    int sectionId = 0;
    if (!getQueryValue(request, "date", date) ||
        !getQueryValue(request, "start_time", startTime) ||
        !getQueryValue(request, "end_time", endTime) ||
        !getQueryValue(request, "session_type", sessionType) ||
        !getQueryValue(request, "teacher_id", teacherText) ||
        !parseInteger(teacherText, teacherId) ||
        !getQueryValue(request, "section_id", sectionText) ||
        !parseInteger(sectionText, sectionId)) {
        return messageResponse(400, false, "Incomplete suggestion request.");
    }

    const Section* section = findSection(state, sectionId);
    if (!section || !findTeacher(state, teacherId)) {
        return messageResponse(400, false, "Select a valid teacher and section.");
    }
    const LabRoom validationRoom("Validation", section->getStudentCount());
    const Lecture validation(-1, "Suggestion", teacherId, sectionId,
                             validationRoom.getName(), date,
                             startTime, endTime, sessionType);
    std::string reason;
    if (!state.bookingManager.checkLectureAvailability(
            validation, *section, validationRoom, reason) &&
        reason.find("conflict") == std::string::npos) {
        return messageResponse(400, false, reason);
    }

    std::vector<const Room*> rooms;
    for (const auto& room : state.rooms) {
        rooms.push_back(room.get());
    }
    const auto options = ScheduleAdvisor::findAlternatives(
        state.bookingManager, rooms, *section, teacherId, date,
        startTime, endTime, sessionType);

    crow::json::wvalue::list results;
    for (const SuggestedSlot& option : options) {
        crow::json::wvalue item;
        item["date"] = option.date;
        item["start_time"] = option.startTime;
        item["end_time"] = option.endTime;
        item["room_name"] = option.roomName;
        item["room_type"] = option.roomType;
        item["capacity"] = option.capacity;
        results.emplace_back(std::move(item));
    }
    crow::json::wvalue response;
    response["suggestions"] = std::move(results);
    return jsonResponse(200, std::move(response));
}

crow::response createBooking(const crow::request& request,
                             AppState& state) {
    if (!state.storageReady) {
        return messageResponse(503, false, state.storageError);
    }
    if (state.readOnly) {
        return messageResponse(403, false, "This is a read-only demo.");
    }

    const crow::json::rvalue body = crow::json::load(request.body);
    if (!body || body.t() != crow::json::type::Object) {
        return messageResponse(400, false, "Request body must be a JSON object.");
    }

    std::string subject;
    std::string roomName;
    std::string date;
    std::string startTime;
    std::string endTime;
    int teacherId = 0;
    int sectionId = 0;
    std::string sessionType = "Theory";
    if (body.has("session_type") &&
        !readStringField(body, "session_type", sessionType)) {
        return messageResponse(400, false, "Invalid session type.");
    }
    if (!readStringField(body, "subject", subject) || subject.empty() ||
        subject.size() > 100 ||
        !readIntegerField(body, "teacher_id", teacherId) ||
        !readIntegerField(body, "section_id", sectionId) ||
        !readStringField(body, "room_name", roomName) ||
        !readStringField(body, "date", date) ||
        !readStringField(body, "start_time", startTime) ||
        !readStringField(body, "end_time", endTime)) {
        return messageResponse(
            400, false,
            "Provide subject, teacher_id, section_id, room_name, date, "
            "start_time, and end_time with valid types.");
    }

    const Room* room = findRoom(state, roomName);
    const Section* section = findSection(state, sectionId);
    if (room == nullptr || section == nullptr ||
        findTeacher(state, teacherId) == nullptr) {
        return messageResponse(400, false,
                               "Select a listed room, teacher, and section.");
    }

    int nextId = 1;
    for (const Lecture& lecture : state.bookingManager.getLectures()) {
        if (lecture.getId() == std::numeric_limits<int>::max()) {
            return messageResponse(
                409, false,
                "No more lecture IDs are available for new bookings.");
        }
        nextId = std::max(nextId, lecture.getId() + 1);
    }
    const Lecture lecture(nextId, subject, teacherId, sectionId, roomName,
                          date, startTime, endTime, sessionType);

    const BookingManager previousState = state.bookingManager;
    std::string reason;
    if (!state.bookingManager.addLecture(lecture, *section, *room, reason)) {
        return messageResponse(bookingFailureStatus(reason), false, reason);
    }
    if (!state.bookingManager.saveBookings(reason, state.bookingFile)) {
        state.bookingManager = previousState;
        return messageResponse(500, false, "Booking was not saved: " + reason);
    }

    crow::json::wvalue response;
    response["success"] = true;
    response["message"] = "Lecture booked successfully.";
    response["lecture_id"] = nextId;
    return jsonResponse(201, std::move(response));
}

crow::response updateBooking(int lectureId, const crow::request& request,
                             AppState& state) {
    if (!state.storageReady) {
        return messageResponse(503, false, state.storageError);
    }
    if (state.readOnly) {
        return messageResponse(403, false, "This is a read-only demo.");
    }

    const crow::json::rvalue body = crow::json::load(request.body);
    if (!body || body.t() != crow::json::type::Object) {
        return messageResponse(400, false, "Request body must be a JSON object.");
    }

    std::string roomName;
    std::string date;
    std::string startTime;
    std::string endTime;
    if (!readStringField(body, "room_name", roomName) ||
        !readStringField(body, "date", date) ||
        !readStringField(body, "start_time", startTime) ||
        !readStringField(body, "end_time", endTime)) {
        return messageResponse(
            400, false,
            "Provide room_name, date, start_time, and end_time.");
    }

    const Lecture* current = nullptr;
    for (const Lecture& lecture : state.bookingManager.getLectures()) {
        if (lecture.getId() == lectureId) {
            current = &lecture;
            break;
        }
    }
    if (current == nullptr) {
        return messageResponse(404, false, "Lecture was not found.");
    }

    const Room* room = findRoom(state, roomName);
    const Section* section = findSection(state, current->getSectionId());
    if (room == nullptr || section == nullptr) {
        return messageResponse(400, false, "Select a listed room.");
    }

    const Lecture updated(current->getId(), current->getSubject(),
                         current->getTeacherId(), current->getSectionId(),
                         roomName, date, startTime, endTime,
                         current->getSessionType());
    const BookingManager previousState = state.bookingManager;
    std::string reason;
    if (!state.bookingManager.rescheduleLecture(
            lectureId, updated, *section, *room, reason)) {
        return messageResponse(bookingFailureStatus(reason), false, reason);
    }
    if (!state.bookingManager.saveBookings(reason, state.bookingFile)) {
        state.bookingManager = previousState;
        return messageResponse(500, false,
                               "Reschedule was not saved: " + reason);
    }

    crow::json::wvalue response;
    response["success"] = true;
    response["message"] = "Lecture rescheduled successfully.";
    response["lecture"] = lectureToJson(state, updated);
    return jsonResponse(200, std::move(response));
}
}

int main() {
    AppState state;
    initializeBookings(state);

    unsigned short port = 18080;
    if (const char* portText = std::getenv("SARS_PORT")) {
        int configuredPort = 0;
        if (parseInteger(portText, configuredPort) &&
            configuredPort > 0 && configuredPort <= 65535) {
            port = static_cast<unsigned short>(configuredPort);
        } else {
            std::cerr << "Ignoring invalid SARS_PORT; using 18080.\n";
        }
    }

    crow::SimpleApp app;

    CROW_ROUTE(app, "/")([] {
        return serveFrontendFile("index.html", "text/html; charset=utf-8");
    });

    CROW_ROUTE(app, "/css/style.css")([] {
        return serveFrontendFile("css/style.css", "text/css; charset=utf-8");
    });

    CROW_ROUTE(app, "/js/app.js")([] {
        return serveFrontendFile("js/app.js",
                                 "text/javascript; charset=utf-8");
    });

    CROW_ROUTE(app, "/api/health")([&state] {
        std::lock_guard<std::mutex> lock(state.mutex);
        crow::json::wvalue health;
        health["read_only"] = state.readOnly;
        if (!state.storageReady) {
            health["status"] = "error";
            health["message"] = state.storageError;
            return jsonResponse(503, std::move(health));
        }
        health["status"] = "ok";
        health["message"] = "C++ backend connected";
        return jsonResponse(200, std::move(health));
    });

    CROW_ROUTE(app, "/api/auth/login")
        .methods("POST"_method)([&state](const crow::request& request) {
            std::lock_guard<std::mutex> lock(state.mutex);
            const crow::json::rvalue body = crow::json::load(request.body);
            if (!body || body.t() != crow::json::type::Object) {
                return messageResponse(400, false, "Invalid login details.");
            }
            std::string username;
            std::string password;
            if (!readStringField(body, "username", username) ||
                !readStringField(body, "password", password)) {
                return messageResponse(400, false, "Username and password are required.");
            }
            const std::string token = state.auth.signIn(username, password);
            if (token.empty()) {
                return messageResponse(401, false, "Incorrect username or password.");
            }
            const auto user = state.auth.getUser(token);
            crow::json::wvalue result;
            result["success"] = true;
            result["user"] = userToJson(*user);
            auto response = jsonResponse(200, std::move(result));
            response.set_header("Set-Cookie", "sars_session=" + token +
                "; HttpOnly; SameSite=Strict; Path=/; Max-Age=3600");
            response.set_header("Cache-Control", "no-store");
            return response;
        });

    CROW_ROUTE(app, "/api/auth/me")([&state](const crow::request& request) {
        std::lock_guard<std::mutex> lock(state.mutex);
        const auto user = signedInUser(request, state);
        if (!user) return loginRequired();
        crow::json::wvalue result;
        result["user"] = userToJson(*user);
        return jsonResponse(200, std::move(result));
    });

    CROW_ROUTE(app, "/api/auth/logout")
        .methods("POST"_method)([&state](const crow::request& request) {
            std::lock_guard<std::mutex> lock(state.mutex);
            state.auth.signOut(sessionCookie(request));
            crow::json::wvalue result;
            result["success"] = true;
            auto response = jsonResponse(200, std::move(result));
            response.set_header("Set-Cookie",
                "sars_session=; HttpOnly; SameSite=Strict; Path=/; Max-Age=0");
            response.set_header("Cache-Control", "no-store");
            return response;
        });

    CROW_ROUTE(app, "/api/rooms")([&state](const crow::request& request) {
        std::lock_guard<std::mutex> lock(state.mutex);
        const auto user = signedInUser(request, state);
        if (!user) return loginRequired();
        if (user->role != "teacher" && user->role != "guest") {
            return teacherRequired();
        }
        crow::json::wvalue::list rooms;
        for (const auto& room : state.rooms) {
            crow::json::wvalue item;
            item["name"] = room->getName();
            item["capacity"] = room->getCapacity();
            item["room_type"] = room->getType();
            rooms.emplace_back(std::move(item));
        }
        crow::json::wvalue response;
        response["rooms"] = std::move(rooms);
        return jsonResponse(200, std::move(response));
    });

    CROW_ROUTE(app, "/api/teachers")([&state](const crow::request& request) {
        std::lock_guard<std::mutex> lock(state.mutex);
        const auto user = signedInUser(request, state);
        if (!user) return loginRequired();
        if (user->role != "teacher" && user->role != "guest") {
            return teacherRequired();
        }
        crow::json::wvalue::list teachers;
        for (const Teacher& teacher : state.teachers) {
            if (user->role == "teacher" &&
                teacher.getId() != user->teacherId) continue;
            crow::json::wvalue item;
            item["id"] = teacher.getId();
            item["name"] = teacher.getName();
            teachers.emplace_back(std::move(item));
        }
        crow::json::wvalue response;
        response["teachers"] = std::move(teachers);
        return jsonResponse(200, std::move(response));
    });

    CROW_ROUTE(app, "/api/sections")([&state](const crow::request& request) {
        std::lock_guard<std::mutex> lock(state.mutex);
        const auto user = signedInUser(request, state);
        if (!user) return loginRequired();
        crow::json::wvalue::list sections;
        for (const Section& section : state.sections) {
            if (user->role == "student" &&
                section.getId() != user->sectionId) continue;
            crow::json::wvalue item;
            item["id"] = section.getId();
            item["name"] = section.getName();
            item["student_count"] = section.getStudentCount();
            sections.emplace_back(std::move(item));
        }
        crow::json::wvalue response;
        response["sections"] = std::move(sections);
        return jsonResponse(200, std::move(response));
    });

    CROW_ROUTE(app, "/api/bookings")([&state](const crow::request& request) {
        std::lock_guard<std::mutex> lock(state.mutex);
        const auto user = signedInUser(request, state);
        if (!user) return loginRequired();
        if (user->role != "teacher" && user->role != "guest") {
            return teacherRequired();
        }
        if (!state.storageReady) {
            return messageResponse(503, false, state.storageError);
        }
        crow::json::wvalue response;
        crow::json::wvalue::list list;
        for (const Lecture& lecture : state.bookingManager.getLectures()) {
            if (user->role == "guest" ||
                lecture.getTeacherId() == user->teacherId) {
                list.emplace_back(lectureToJson(state, lecture));
            }
        }
        response["lectures"] = std::move(list);
        return jsonResponse(200, std::move(response));
    });

    CROW_ROUTE(app, "/api/timetable")([&state](const crow::request& request) {
        std::lock_guard<std::mutex> lock(state.mutex);
        const auto user = signedInUser(request, state);
        if (!user) return loginRequired();
        if (!state.storageReady) {
            return messageResponse(503, false, state.storageError);
        }
        std::string sectionIdText;
        int sectionId = 0;
        if (!getQueryValue(request, "section_id", sectionIdText) ||
            !parseInteger(sectionIdText, sectionId) ||
            findSection(state, sectionId) == nullptr) {
            return messageResponse(400, false,
                                   "Provide a valid section_id.");
        }

        if (user->role == "student" && user->sectionId != sectionId) {
            return messageResponse(403, false, "You can only view your own section.");
        }
        crow::json::wvalue response;
        response["section_id"] = sectionId;
        response["section_name"] = sectionName(state, sectionId);
        response["lectures"] =
            lectureList(state, state.bookingManager.getLectures(), sectionId);
        return jsonResponse(200, std::move(response));
    });

    CROW_ROUTE(app, "/api/availability")
        ([&state](const crow::request& request) {
            std::lock_guard<std::mutex> lock(state.mutex);
            const auto user = signedInUser(request, state);
            if (!user) return loginRequired();
            if (user->role != "teacher" && user->role != "guest") {
                return teacherRequired();
            }
            if (!state.storageReady) {
                return messageResponse(503, false, state.storageError);
            }
            return getAvailability(request, state);
        });

    CROW_ROUTE(app, "/api/suggestions")
        ([&state](const crow::request& request) {
            std::lock_guard<std::mutex> lock(state.mutex);
            const auto user = signedInUser(request, state);
            if (!user) return loginRequired();
            if (user->role != "teacher" && user->role != "guest") {
                return teacherRequired();
            }
            std::string teacherText;
            int teacherId = 0;
            if (!getQueryValue(request, "teacher_id", teacherText) ||
                !parseInteger(teacherText, teacherId) ||
                (user->role == "teacher" && teacherId != user->teacherId)) {
                return messageResponse(403, false,
                    "Teachers can only request their own schedule suggestions.");
            }
            if (!state.storageReady) {
                return messageResponse(503, false, state.storageError);
            }
            return getSuggestions(request, state);
        });

    CROW_ROUTE(app, "/api/bookings")
        .methods("POST"_method)([&state](const crow::request& request) {
            std::lock_guard<std::mutex> lock(state.mutex);
            const auto user = signedInUser(request, state);
            if (!user) return loginRequired();
            if (user->role != "teacher") return teacherRequired();
            const crow::json::rvalue body = crow::json::load(request.body);
            int teacherId = 0;
            if (!body || !readIntegerField(body, "teacher_id", teacherId) ||
                teacherId != user->teacherId) {
                return messageResponse(403, false,
                    "Teachers can only book lectures for themselves.");
            }
            return createBooking(request, state);
        });

    CROW_ROUTE(app, "/api/bookings/<int>")
        .methods("PUT"_method)([&state](const crow::request& request,
                                        int lectureId) {
            std::lock_guard<std::mutex> lock(state.mutex);
            const auto user = signedInUser(request, state);
            if (!user) return loginRequired();
            if (user->role != "teacher") return teacherRequired();
            const auto& lectures = state.bookingManager.getLectures();
            const auto found = std::find_if(lectures.begin(), lectures.end(),
                [lectureId](const Lecture& lecture) {
                    return lecture.getId() == lectureId;
                });
            if (found == lectures.end()) {
                return messageResponse(404, false, "Lecture was not found.");
            }
            if (found->getTeacherId() != user->teacherId) {
                return messageResponse(403, false,
                    "Teachers can only reschedule their own lectures.");
            }
            return updateBooking(lectureId, request, state);
        });

    std::string address = "127.0.0.1";
    if (const char* bindAddress = std::getenv("SARS_BIND_ADDRESS")) {
        address = bindAddress;
    }
    if (address != "127.0.0.1" && address != "localhost" &&
        !state.readOnly) {
        std::cerr << "External access requires SARS_READ_ONLY=1.\n";
        return 1;
    }
    if (address == "127.0.0.1" || address == "localhost") {
        std::cout << "\nSARS demo login credentials (local only):\n";
        for (const DemoAccount& account : state.auth.getDemoAccounts()) {
            std::cout << "  " << account.user.username << "  "
                      << account.password << "  ("
                      << account.user.role << ")\n";
        }
        std::cout << "Credentials change whenever the server restarts.\n\n";
    }
    std::cout << "SARS server running at http://" << address << ":"
              << port << "\n";
    app.bindaddr(address).port(port).multithreaded().run();
}
