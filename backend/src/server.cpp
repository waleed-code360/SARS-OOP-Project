#include <crow.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#ifndef SARS_FRONTEND_DIR
#define SARS_FRONTEND_DIR "frontend"
#endif

namespace {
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
}

int main() {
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

    CROW_ROUTE(app, "/api/health")([] {
        crow::json::wvalue health;
        health["status"] = "ok";
        health["message"] = "C++ backend connected";
        return health;
    });

    std::cout << "SARS server running at http://127.0.0.1:18080\n";
    app.bindaddr("127.0.0.1").port(18080).multithreaded().run();
}
