#include <httplib.h>
#include <iostream>
int main() { httplib::Client cli("https://archive.org"); cli.set_connection_timeout(12); auto res = cli.Get("/metadata/nasa"); if (res) std::cout << "Status: " << res->status << " Body len: " << res->body.size() << std::endl; else std::cout << "Error: " << httplib::to_string(res.error()) << std::endl; return 0; }
