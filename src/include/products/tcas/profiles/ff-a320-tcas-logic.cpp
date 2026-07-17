#include "ff-a320-tcas-logic.h"

#include <algorithm>
#include <cstdlib>
#include <iomanip>
#include <sstream>

std::string formatFFA320SquawkCode(int code) {
    std::ostringstream output;
    output << std::setfill('0') << std::setw(4) << std::clamp(code, 0, 7777);
    return output.str();
}

std::string formatFFA320DisplayStates(const std::array<int, 4> &states) {
    std::string display;
    for (int state : states) {
        if (state >= 1 && state <= 8) {
            display.push_back(static_cast<char>('0' + state - 1));
        }
    }
    return display;
}

bool isFFA320Aircraft(std::string_view author, std::string_view icao) {
    return author.starts_with("FlightFactor") && icao == "A320";
}

std::string updateFFA320PendingCode(
    std::string current,
    std::optional<char> digit,
    std::optional<std::string_view> initialCode,
    bool clearAll) {
    if (current.empty() && initialCode) {
        current = *initialCode;
    }
    if (!digit) {
        if (clearAll) {
            current.clear();
            return current;
        }
        if (!current.empty()) {
            current.pop_back();
        }
        return current;
    }

    if (current.size() >= 4) {
        current.clear();
    }
    current.push_back(*digit);
    return current;
}

std::vector<FFA320SelectorCommand> planFFA320SelectorMove(
    int current,
    int target,
    std::string_view incrementCommand,
    std::string_view decrementCommand) {
    std::vector<FFA320SelectorCommand> commands;
    int delta = target - current;
    commands.reserve(static_cast<size_t>(std::abs(delta)));
    while (delta > 0) {
        commands.push_back({incrementCommand});
        --delta;
    }
    while (delta < 0) {
        commands.push_back({decrementCommand});
        ++delta;
    }
    return commands;
}
