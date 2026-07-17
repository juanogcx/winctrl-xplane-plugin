#ifndef FF_A320_TCAS_LOGIC_H
#define FF_A320_TCAS_LOGIC_H

#include <optional>
#include <string>
#include <string_view>
#include <vector>

struct FFA320SelectorCommand {
        std::string_view command;
};

std::string formatFFA320SquawkCode(int code);
bool isFFA320Aircraft(std::string_view author, std::string_view icao);
std::string updateFFA320PendingCode(
    std::string current,
    std::optional<char> digit,
    std::optional<std::string_view> initialCode = std::nullopt,
    bool clearAll = false);
std::vector<FFA320SelectorCommand> planFFA320SelectorMove(
    int current,
    int target,
    std::string_view incrementCommand,
    std::string_view decrementCommand);

#endif
