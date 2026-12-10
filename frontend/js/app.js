const statusMessage = document.getElementById("connection-status");
const actionMessage = document.getElementById("action-message");
const currentBookings = [];
let latestSuggestions = [];
let currentUser = null;
const loginPanel = document.getElementById("login-panel");
const authenticatedView = document.getElementById("authenticated-view");
const teacherTools = document.getElementById("teacher-tools");

function today() {
    const now = new Date();
    const year = now.getFullYear();
    const month = String(now.getMonth() + 1).padStart(2, "0");
    const day = String(now.getDate()).padStart(2, "0");
    return `${year}-${month}-${day}`;
}

function escapeHtml(value) {
    return String(value).replace(/[&<>"']/g, (character) => ({
        "&": "&amp;",
        "<": "&lt;",
        ">": "&gt;",
        "\"": "&quot;",
        "'": "&#39;",
    })[character]);
}

async function requestJson(url, options = {}) {
    const response = await fetch(url, {
        ...options,
        headers: {
            "Content-Type": "application/json",
            ...(options.headers || {}),
        },
    });
    const result = await response.json();
    if (!response.ok) {
        throw new Error(result.message || `Request failed (${response.status})`);
    }
    return result;
}

function showActionMessage(message, isError = false) {
    actionMessage.textContent = message;
    actionMessage.classList.toggle("error", isError);
}

function fillSelect(selectId, items, valueFor, labelFor) {
    const select = document.getElementById(selectId);
    select.replaceChildren();
    for (const item of items) {
        const option = document.createElement("option");
        option.value = valueFor(item);
        option.textContent = labelFor(item);
        select.append(option);
    }
}

function renderLectures(containerId, lectures, emptyMessage) {
    const container = document.getElementById(containerId);
    if (lectures.length === 0) {
        container.innerHTML = `<p class="muted">${escapeHtml(emptyMessage)}</p>`;
        return;
    }

    const rows = lectures.map((lecture) => `
        <tr>
            <td>${escapeHtml(lecture.date)}</td>
            <td>${escapeHtml(lecture.start_time)}–${escapeHtml(lecture.end_time)}</td>
            <td>${escapeHtml(lecture.subject)}</td>
            <td>${escapeHtml(lecture.session_type || "Theory")}</td>
            <td>${escapeHtml(lecture.teacher_name)}</td>
            <td>${escapeHtml(lecture.section_name)}</td>
            <td>${escapeHtml(lecture.room_name)}</td>
        </tr>`).join("");

    container.innerHTML = `
        <table>
            <thead>
                <tr>
                    <th>Date</th><th>Time</th><th>Subject</th><th>Type</th>
                    <th>Teacher</th><th>Section</th><th>Room</th>
                </tr>
            </thead>
            <tbody>${rows}</tbody>
        </table>`;
}

function updateRescheduleFields() {
    const lectureId = Number(document.getElementById("reschedule-lecture").value);
    const lecture = currentBookings.find((item) => item.id === lectureId);
    if (!lecture) {
        return;
    }

    document.getElementById("reschedule-room").value = lecture.room_name;
    document.getElementById("reschedule-date").value = lecture.date;
    document.getElementById("reschedule-start").value = lecture.start_time;
    document.getElementById("reschedule-end").value = lecture.end_time;
}

async function loadBookings() {
    const result = await requestJson("/api/bookings");
    currentBookings.splice(0, currentBookings.length, ...result.lectures);
    renderLectures("bookings-results", currentBookings, "No lectures are booked.");
    fillSelect(
        "reschedule-lecture",
        currentBookings,
        (lecture) => lecture.id,
        (lecture) => `#${lecture.id} · ${lecture.subject} · ${lecture.section_name} · ${lecture.date} ${lecture.start_time}`,
    );
    if (currentBookings.length === 0) {
        document.getElementById("reschedule-lecture").innerHTML =
            "<option value=\"\">No bookings to reschedule</option>";
    } else {
        updateRescheduleFields();
    }
}

async function loadTimetable() {
    const sectionId = document.getElementById("timetable-section").value;
    if (!sectionId) {
        return;
    }
    const result = await requestJson(
        `/api/timetable?section_id=${encodeURIComponent(sectionId)}`,
    );
    renderLectures(
        "timetable-results",
        result.lectures,
        `No lectures are scheduled for ${result.section_name}.`,
    );
}

async function loadInitialData() {
    const [health, sections] = await Promise.all([
        requestJson("/api/health"),
        requestJson("/api/sections"),
    ]);
    statusMessage.textContent = health.read_only
        ? "C++ backend connected · Read-only demonstration"
        : health.message;
    fillSelect("timetable-section", sections.sections,
        (section) => section.id, (section) => section.name);

    if (currentUser.role === "student") {
        await loadTimetable();
        return;
    }

    const [rooms, teachers] = await Promise.all([
        requestJson("/api/rooms"),
        requestJson("/api/teachers"),
    ]);
    fillSelect("booking-room", rooms.rooms, (room) => room.name,
        (room) => `${room.name} · ${room.room_type} · ${room.capacity} seats`);
    fillSelect("reschedule-room", rooms.rooms, (room) => room.name,
        (room) => `${room.name} · ${room.room_type} · ${room.capacity} seats`);
    fillSelect("booking-teacher", teachers.teachers,
        (teacher) => teacher.id, (teacher) => teacher.name);
    fillSelect("booking-section", sections.sections,
        (section) => section.id,
        (section) => `${section.name} · ${section.student_count} students`);
    await Promise.all([loadTimetable(), loadBookings()]);
    if (health.read_only) {
        document.querySelector('#booking-form button[type="submit"]').disabled = true;
        for (const element of document.querySelectorAll(
            "#reschedule-form input, #reschedule-form select, #reschedule-form button"
        )) {
            element.disabled = true;
        }
        showActionMessage("Read-only demo: bookings cannot be changed.");
    }
}

function showLogin() {
    currentUser = null;
    loginPanel.hidden = false;
    authenticatedView.hidden = true;
    teacherTools.hidden = true;
    document.getElementById("login-password").value = "";
    document.getElementById("dashboard-title").textContent = "Dashboard";
}

async function showDashboard(user) {
    currentUser = user;
    loginPanel.hidden = true;
    authenticatedView.hidden = false;
    teacherTools.hidden = user.role === "student";
    document.getElementById("dashboard-title").textContent =
        user.role === "teacher" ? "Teacher Dashboard" :
        user.role === "student" ? "Student Dashboard" : "Public Demo";
    document.getElementById("account-description").textContent =
        user.role === "teacher"
            ? `${user.display_name} · Book and reschedule only your lectures.`
            : user.role === "student"
                ? `${user.display_name} · View your section timetable (read-only).`
                : "Read-only demonstration · No bookings can be changed.";
    document.getElementById("logout-button").hidden = user.role === "guest";
    document.getElementById("login-error").textContent = "";
    try {
        await loadInitialData();
    } catch (error) {
        showActionMessage(`Could not load dashboard: ${error.message}`, true);
    }
}

async function startApplication() {
    try {
        const result = await requestJson("/api/auth/me");
        await showDashboard(result.user);
    } catch (error) {
        showLogin();
        const health = await requestJson("/api/health");
        statusMessage.textContent = health.message;
    }
}

document.getElementById("login-form").addEventListener("submit", async (event) => {
    event.preventDefault();
    const button = event.currentTarget.querySelector('button[type="submit"]');
    button.disabled = true;
    try {
        const result = await requestJson("/api/auth/login", {
            method: "POST",
            body: JSON.stringify({
                username: document.getElementById("login-username").value,
                password: document.getElementById("login-password").value,
            }),
        });
        await showDashboard(result.user);
        showActionMessage("Signed in successfully.");
    } catch (error) {
        document.getElementById("login-error").textContent = error.message;
    } finally {
        button.disabled = false;
    }
});

document.getElementById("logout-button").addEventListener("click", async () => {
    try {
        await requestJson("/api/auth/logout", { method: "POST" });
        currentBookings.length = 0;
        showActionMessage("Signed out.");
        showLogin();
    } catch (error) {
        showActionMessage(error.message, true);
    }
});

document.getElementById("timetable-form").addEventListener("submit", async (event) => {
    event.preventDefault();
    try {
        await loadTimetable();
        showActionMessage("Timetable loaded.");
    } catch (error) {
        showActionMessage(error.message, true);
    }
});

document.getElementById("availability-form").addEventListener("submit", async (event) => {
    event.preventDefault();
    const params = new URLSearchParams({
        date: document.getElementById("availability-date").value,
        start_time: document.getElementById("availability-start").value,
        end_time: document.getElementById("availability-end").value,
        student_count: document.getElementById("availability-count").value,
        session_type: document.getElementById("availability-type").value,
    });
    try {
        const result = await requestJson(`/api/availability?${params}`);
        const rows = result.rooms.map((room) => `
            <tr>
                <td>${escapeHtml(room.name)}</td>
                <td>${escapeHtml(room.capacity)}</td>
                <td>${escapeHtml(room.room_type)}</td>
                <td class="${room.available ? "availability-yes" : "availability-no"}">
                    ${room.available ? "Available" : "Unavailable"}
                </td>
                <td>${escapeHtml(room.reason)}</td>
            </tr>`).join("");
        document.getElementById("availability-results").innerHTML = `
            <table>
                <thead><tr><th>Room</th><th>Capacity</th><th>Type</th><th>Status</th><th>Reason</th></tr></thead>
                <tbody>${rows}</tbody>
            </table>`;
        showActionMessage("Room availability checked.");
    } catch (error) {
        showActionMessage(error.message, true);
    }
});

document.getElementById("booking-form").addEventListener("submit", async (event) => {
    event.preventDefault();
    const booking = {
        subject: document.getElementById("booking-subject").value.trim(),
        session_type: document.getElementById("booking-type").value,
        teacher_id: Number(document.getElementById("booking-teacher").value),
        section_id: Number(document.getElementById("booking-section").value),
        room_name: document.getElementById("booking-room").value,
        date: document.getElementById("booking-date").value,
        start_time: document.getElementById("booking-start").value,
        end_time: document.getElementById("booking-end").value,
    };
    try {
        const result = await requestJson("/api/bookings", {
            method: "POST",
            body: JSON.stringify(booking),
        });
        showActionMessage(`${result.message} Booking ID: ${result.lecture_id}.`);
        document.getElementById("booking-subject").value = "";
        document.getElementById("suggestion-results").replaceChildren();
        await Promise.all([loadBookings(), loadTimetable()]);
    } catch (error) {
        showActionMessage(error.message, true);
    }
});

document.getElementById("suggest-button").addEventListener("click", async () => {
    const params = new URLSearchParams({
        date: document.getElementById("booking-date").value,
        start_time: document.getElementById("booking-start").value,
        end_time: document.getElementById("booking-end").value,
        session_type: document.getElementById("booking-type").value,
        teacher_id: document.getElementById("booking-teacher").value,
        section_id: document.getElementById("booking-section").value,
    });
    try {
        const result = await requestJson(`/api/suggestions?${params}`);
        latestSuggestions = result.suggestions;
        const container = document.getElementById("suggestion-results");
        if (latestSuggestions.length === 0) {
            container.innerHTML = '<p class="muted">No free alternatives found in the next three days.</p>';
            return;
        }
        const rows = latestSuggestions.map((slot, index) => `
            <tr>
                <td>${escapeHtml(slot.date)}</td>
                <td>${escapeHtml(slot.start_time)}–${escapeHtml(slot.end_time)}</td>
                <td>${escapeHtml(slot.room_name)}</td>
                <td>${escapeHtml(slot.capacity)}</td>
                <td><button class="button-small" data-slot-index="${index}" type="button">Use slot</button></td>
            </tr>`).join("");
        container.innerHTML = `
            <h3>Suggested available slots</h3>
            <table>
                <thead><tr><th>Date</th><th>Time</th><th>Room</th><th>Capacity</th><th>Action</th></tr></thead>
                <tbody>${rows}</tbody>
            </table>`;
        showActionMessage(`${latestSuggestions.length} available options found by C++.`);
    } catch (error) {
        showActionMessage(error.message, true);
    }
});

document.getElementById("suggestion-results").addEventListener("click", (event) => {
    const button = event.target.closest("button[data-slot-index]");
    if (!button) {
        return;
    }
    const slot = latestSuggestions[Number(button.dataset.slotIndex)];
    if (!slot) {
        return;
    }
    document.getElementById("booking-room").value = slot.room_name;
    document.getElementById("booking-date").value = slot.date;
    document.getElementById("booking-start").value = slot.start_time;
    document.getElementById("booking-end").value = slot.end_time;
    showActionMessage("Suggested slot selected. Click Book Lecture to confirm.");
});

document.getElementById("reschedule-form").addEventListener("submit", async (event) => {
    event.preventDefault();
    const lectureId = document.getElementById("reschedule-lecture").value;
    if (!lectureId) {
        showActionMessage("Choose a lecture to reschedule.", true);
        return;
    }

    const changes = {
        room_name: document.getElementById("reschedule-room").value,
        date: document.getElementById("reschedule-date").value,
        start_time: document.getElementById("reschedule-start").value,
        end_time: document.getElementById("reschedule-end").value,
    };
    try {
        const result = await requestJson(`/api/bookings/${lectureId}`, {
            method: "PUT",
            body: JSON.stringify(changes),
        });
        showActionMessage(result.message);
        await Promise.all([loadBookings(), loadTimetable()]);
    } catch (error) {
        showActionMessage(error.message, true);
    }
});

document.getElementById("reschedule-lecture").addEventListener(
    "change",
    updateRescheduleFields,
);

for (const id of ["availability-date", "booking-date", "reschedule-date"]) {
    document.getElementById(id).value = today();
}
document.getElementById("availability-start").value = "13:00";
document.getElementById("availability-end").value = "14:00";
document.getElementById("booking-start").value = "13:00";
document.getElementById("booking-end").value = "14:00";
document.getElementById("reschedule-start").value = "13:00";
document.getElementById("reschedule-end").value = "14:00";

startApplication().catch((error) => {
    statusMessage.textContent = `Backend connection failed: ${error.message}`;
    showActionMessage(error.message, true);
});
