#include <cstdlib>
#include <iostream>
#include <string>

#define REQUIRE(cond)                                                            \
    do {                                                                         \
        if (!(cond)) {                                                           \
            std::cerr << "[FAIL] Line " << __LINE__ << ": " #cond << std::endl;  \
            return 1;                                                            \
        }                                                                        \
    } while (0)

#ifndef ARYO_CENTURY_BIN
#define ARYO_CENTURY_BIN "./aryo-century"
#endif

int main() {
    const std::string bin = ARYO_CENTURY_BIN;
    REQUIRE(std::system((bin + " --plugin-desc > /dev/null").c_str()) == 0);
    REQUIRE(std::system((bin + " stats > /dev/null").c_str()) == 0);
    REQUIRE(std::system((bin + " list --host ics-guard > /dev/null").c_str()) == 0);
    REQUIRE(std::system((bin + " list --priority P0 > /dev/null").c_str()) == 0);
    REQUIRE(std::system((bin + " info P41 > /dev/null").c_str()) == 0);
    REQUIRE(std::system((bin + " info P999 > /dev/null 2>&1").c_str()) != 0);
    REQUIRE(std::system((bin + " verify > /dev/null").c_str()) == 0);
    REQUIRE(std::system((bin + " audit-all /usr/local/lib/blackbox > /dev/null").c_str()) == 0);
    std::cout << "[PASS] aryo-century 5-cartridge ownership, verify & audit-all CLI contract verified.\n";
    return 0;
}