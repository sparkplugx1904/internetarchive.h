#include <nlohmann/json.hpp>
#include <httplib.h>
#include <iostream>

int main() {
    httplib::Server svr;

    // Membuat endpoint API /tes
    svr.Get("/tes", [](const httplib::Request&, httplib::Response& res) {
        nlohmann::json j;
        j["status"] = "sukses";
        j["pesan"] = "nlohmann-json dan cpp-httplib berhasil terintegrasi!";
        j["runtime"] = "MSYS2 UCRT64";
        
        res.set_content(j.dump(), "application/json");
    });

    std::cout << "Server berjalan di http://localhost:8080/tes" << std::endl;
    svr.listen("0.0.0.0", 8080);
    return 0;
}