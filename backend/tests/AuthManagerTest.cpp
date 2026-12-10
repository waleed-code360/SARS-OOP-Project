#include <iostream>
#include <set>
#include <string>
#include "../include/AuthManager.h"

int main() {
    AuthManager auth;
    int passed = 0;
    int failed = 0;
    const auto check = [&](bool ok, const std::string& label) {
        std::cout << (ok ? "PASS: " : "FAIL: ") << label << "\n";
        if (ok) ++passed;
        else ++failed;
    };

    const auto& accounts = auth.getDemoAccounts();
    check(accounts.size() == 6, "six demo accounts created");
    std::set<std::string> passwords;
    for (const auto& account : accounts) passwords.insert(account.password);
    check(passwords.size() == 6, "each account has a different password");
    check(auth.signIn("teacher101", "wrong").empty(), "wrong password rejected");
    check(auth.signIn("unknown", "password").empty(), "unknown user rejected");

    const std::string teacherToken = auth.signIn(accounts[0].user.username,
                                                 accounts[0].password);
    const auto teacher = auth.getUser(teacherToken);
    check(teacher && teacher->role == "teacher" && teacher->teacherId == 101,
          "teacher login has correct identity");
    check(teacher && teacher->sectionId == 0, "teacher has no student section");

    const std::string studentToken = auth.signIn(accounts[3].user.username,
                                                 accounts[3].password);
    const auto student = auth.getUser(studentToken);
    check(student && student->role == "student" && student->sectionId == 1,
          "student login has correct section");
    check(student && student->teacherId == 0, "student has no teacher ID");
    check(!auth.getUser("invalid-token"), "unknown session rejected");
    check(teacherToken != studentToken, "tokens are unique");
    auth.signOut(studentToken);
    check(!auth.getUser(studentToken), "logout revokes student session");
    check(auth.getUser(teacherToken).has_value(), "other session remains active");

    std::cout << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
