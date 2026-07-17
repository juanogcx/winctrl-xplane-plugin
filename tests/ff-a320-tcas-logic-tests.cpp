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

    check(updateFFA320PendingCode("", '1') == "1", "first digit is shown without padding");
    check(updateFFA320PendingCode("1", '2') == "12", "digits append during entry");
    check(updateFFA320PendingCode("12", std::nullopt) == "1", "clear removes the last digit");
    check(updateFFA320PendingCode("1", std::nullopt).empty(), "clear removes the only digit");
    check(updateFFA320PendingCode("", std::nullopt).empty(), "clear keeps an empty entry blank");
    check(updateFFA320PendingCode("", std::nullopt, "1234") == "123", "first clear backspaces the committed code");
    check(updateFFA320PendingCode("123", std::nullopt, std::nullopt, true).empty(), "second consecutive clear wipes the entry");
    check(updateFFA320PendingCode("1234", '5') == "5", "digit after a complete code starts a new entry");
    check(formatFFA320DisplayStates({2, 3, 0, 0}) == "12", "published digit states render partial entry");
    check(formatFFA320DisplayStates({1, 8, 1, 1}) == "0700", "published digit states decode zero through seven");
    check(formatFFA320DisplayStates({0, 0, 0, 0}).empty(), "blank published digit states render blank");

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
        check(profile.find("updateFFA320PendingCode") != std::string::npos, "profile renders pending keypad entry");
        check(profile.find("codeEntryGeneration") != std::string::npos && profile.find("executeAfter(250") != std::string::npos, "complete entry expires even when committed code is unchanged");
        check(profile.find("if (!datarefs->getCached<bool>(kAvionicsPower))") != std::string::npos && profile.find("codeEntryActive = false") != std::string::npos, "power loss clears pending entry");
        check(profile.find("syncSelectorsFromHardwareWhenReady") != std::string::npos, "FF profile schedules startup selector synchronization");
        check(profile.find("hasHardwareButtonState") != std::string::npos && profile.find("TCASDatarefType::SET_VALUE") != std::string::npos, "startup synchronization uses active selector definitions only");
        check(profile.find("commandExists(incrementCommand.data())") != std::string::npos && profile.find("commandExists(decrementCommand.data())") != std::string::npos, "startup synchronization waits for FlightFactor selector commands");
        check(profile.find("isFFA320Aircraft(author, icao)") != std::string::npos, "profile uses tested identity predicate");
        size_t ffProfile = product.find("FFA320TCASProfile::IsEligible");
        size_t tolissProfile = product.find("TolissTCASProfile::IsEligible");
        check(ffProfile != std::string::npos && tolissProfile != std::string::npos && ffProfile < tolissProfile, "FF A320 profile is registered before ToLiss");
        check(product.find("hardwareButtonStateReceived = true") != std::string::npos, "TCAS records the initial hardware snapshot");
        check(product.find("isHardwareButtonActive") != std::string::npos, "TCAS exposes physical button positions");
        check(product.find("void ProductTCAS::forceStateSync()") != std::string::npos && product.find("USBDevice::forceStateSync()") != std::string::npos, "TCAS explicitly queries current hardware switch positions");
        check(product.find("capturingHardwareState") != std::string::npos, "initial hardware query suppresses normal button actions");
    } else {
        std::cerr << "FAIL: expected profile and product source paths\n";
        ++failures;
    }

    return failures == 0 ? 0 : 1;
}
