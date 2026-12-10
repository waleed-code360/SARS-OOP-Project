#include "../include/AuthManager.h"
#include <array>
#include <random>

std::string AuthManager::randomToken() {
    static const char digits[] = "0123456789abcdef";
    std::random_device random;
    std::array<unsigned char, 24> bytes{};
    for (unsigned char& byte : bytes) {
        byte = static_cast<unsigned char>(random());
    }
    std::string token;
    token.reserve(bytes.size() * 2);
    for (unsigned char byte : bytes) {
        token += digits[byte >> 4];
        token += digits[byte & 15];
    }
    return token;
}

AuthManager::AuthManager() {
    const std::string teacherNames[] = {
        "Dr. Ada Lovelace", "Dr. Alan Turing", "Prof. Grace Hopper"
    };
    const std::string sectionNames[] = {"CS-A", "CS-B", "CS-C"};
    for (int id = 101; id <= 103; ++id) {
        UserIdentity user;
        user.username = "teacher" + std::to_string(id);
        user.displayName = teacherNames[id - 101];
        user.role = "teacher";
        user.teacherId = id;
        accounts.push_back({user, randomToken().substr(0, 16)});
    }
    for (int id = 1; id <= 3; ++id) {
        UserIdentity user;
        user.username = "student" + std::to_string(id);
        user.displayName = "Student " + sectionNames[id - 1];
        user.role = "student";
        user.sectionId = id;
        accounts.push_back({user, randomToken().substr(0, 16)});
    }
}

const std::vector<DemoAccount>& AuthManager::getDemoAccounts() const {
    return accounts;
}

std::string AuthManager::signIn(const std::string& username,
                                const std::string& password) {
    for (const DemoAccount& account : accounts) {
        if (account.user.username == username &&
            account.password == password) {
            const std::string token = randomToken();
            sessions[token] = {account.user,
                std::chrono::steady_clock::now() + std::chrono::hours(1)};
            return token;
        }
    }
    return "";
}

std::optional<UserIdentity> AuthManager::getUser(const std::string& token) {
    const auto it = sessions.find(token);
    if (it == sessions.end()) {
        return std::nullopt;
    }
    if (std::chrono::steady_clock::now() >= it->second.expiresAt) {
        sessions.erase(it);
        return std::nullopt;
    }
    return it->second.user;
}

void AuthManager::signOut(const std::string& token) {
    sessions.erase(token);
}
