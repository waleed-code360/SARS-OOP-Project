#pragma once
#include <chrono>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

struct UserIdentity {
    std::string username;
    std::string displayName;
    std::string role;
    int teacherId = 0;
    int sectionId = 0;
};

struct DemoAccount {
    UserIdentity user;
    std::string password;
};

class AuthManager {
private:
    struct Session {
        UserIdentity user;
        std::chrono::steady_clock::time_point expiresAt;
    };

    std::vector<DemoAccount> accounts;
    std::unordered_map<std::string, Session> sessions;

    static std::string randomToken();

public:
    AuthManager();

    const std::vector<DemoAccount>& getDemoAccounts() const;
    std::string signIn(const std::string& username, const std::string& password);
    std::optional<UserIdentity> getUser(const std::string& token);
    void signOut(const std::string& token);
};
