#include "ff-a320-tcas-logic.h"

#include <fstream>
#include <iostream>
#include <sstream>
#include <string_view>

namespace {
    int failures = 0;

    void check(bool condition, std::string_view message) {
        if (!condition) {
            std::cerr << "FAIL: " << message << '\n';
            ++failures;
        }
    }

    std::string readFile(const char *path) {
        std::ifstream input(path);
        std::ostringstream content;
        content << input.rdbuf();
        return content.str();
    }
}

int main(int argc, char **argv) {
    check(formatFFA320SquawkCode(42) == "0042", "squawk code preserves leading zeroes");
    check(formatFFA320SquawkCode(7000) == "7000", "squawk code preserves four digits");
    check(formatFFA320SquawkCode(-1) == "0000", "negative squawk code clamps to zero");
    check(formatFFA320SquawkCode(9999) == "7777", "invalid high squawk code clamps to 7777");
    check(isFFA320Aircraft("FlightFactor", "A320"), "FlightFactor A320 is eligible");
    check(isFFA320Aircraft("FlightFactor Aero", "A320"), "FlightFactor author prefix is eligible");
    check(!isFFA320Aircraft("FlightFactor", "B752"), "other FlightFactor aircraft are rejected");
    check(!isFFA320Aircraft("Other", "A320"), "other A320 authors are rejected");

    auto unchanged = planFFA320SelectorMove(1, 1, "selector+", "selector-");
    check(unchanged.empty(), "unchanged selector emits no command");

    auto increments = planFFA320SelectorMove(0, 2, "selector+", "selector-");
    check(increments.size() == 2, "selector emits one increment per position");
    check(increments.size() >= 2 && increments[0].command == "selector+" && increments[1].command == "selector+", "selector uses increment command");

    auto decrements = planFFA320SelectorMove(3, 0, "selector+", "selector-");
    check(decrements.size() == 3, "selector emits one decrement per position");
    check(decrements.size() >= 3 && decrements[0].command == "selector-" && decrements[1].command == "selector-" && decrements[2].command == "selector-", "selector uses decrement command");

    if (argc == 3) {
        std::string profile = readFile(argv[1]);
        std::string product = readFile(argv[2]);
        for (int index = 0; index < 24; ++index) {
            check(profile.find("{" + std::to_string(index) + ",") != std::string::npos, "profile contains hardware index " + std::to_string(index));
        }
        check(profile.find("a320/Pedestal/ATC_Num8_button") != std::string::npos, "Num8 maps keypad zero");
        check(profile.find("a320/Pedestal/ATC_Num9_button") != std::string::npos, "Num9 maps keypad clear");
        check(profile.find("isFFA320Aircraft(author, icao)") != std::string::npos, "profile uses tested identity predicate");
        size_t ffProfile = product.find("FFA320TCASProfile::IsEligible");
        size_t tolissProfile = product.find("TolissTCASProfile::IsEligible");
        check(ffProfile != std::string::npos && tolissProfile != std::string::npos && ffProfile < tolissProfile, "FF A320 profile is registered before ToLiss");
    } else {
        std::cerr << "FAIL: expected profile and product source paths\n";
        ++failures;
    }

    return failures == 0 ? 0 : 1;
}
