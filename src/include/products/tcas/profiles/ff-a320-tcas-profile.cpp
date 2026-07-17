#include "ff-a320-tcas-profile.h"

#include "appstate.h"
#include "dataref.h"
#include "ff-a320-tcas-logic.h"
#include "product-tcas.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace {
    constexpr const char *kATCSystem = "a320/Pedestal/ATC_System";
    constexpr const char *kATCMode = "a320/Pedestal/ATC_Mode";
    constexpr const char *kATCAltitude = "a320/Pedestal/ATC_Alt";
    constexpr const char *kTCASShow = "a320/Pedestal/TCAS_Show";
    constexpr const char *kTCASTraffic = "a320/Pedestal/TCAS_Traffic";
    constexpr std::array<const char *, 5> kFFSelectors = {kATCSystem, kATCMode, kATCAltitude, kTCASShow, kTCASTraffic};
    constexpr const char *kTransponderCode = "sim/cockpit2/radios/actuators/transponder_code";
    constexpr const char *kTransponderBrightness = "sim/cockpit/radios/transponder_brightness";
    constexpr const char *kFFPedestalBrightness = "a320/Pedestal/LightInteg";
    constexpr const char *kAvionicsPower = "sim/cockpit/electrical/avionics_on";
    constexpr std::array<const char *, 4> kFFCodeDigitStates = {
        "a320/Aircraft/Cockpit/Pedestal/ATC_CodeDigit1/State",
        "a320/Aircraft/Cockpit/Pedestal/ATC_CodeDigit2/State",
        "a320/Aircraft/Cockpit/Pedestal/ATC_CodeDigit3/State",
        "a320/Aircraft/Cockpit/Pedestal/ATC_CodeDigit4/State",
    };

    bool selectorCommands(
        const std::string &dataref,
        std::string_view &incrementCommand,
        std::string_view &decrementCommand) {
        if (dataref == kATCSystem) {
            incrementCommand = "a320/Pedestal/ATC_System_switch+";
            decrementCommand = "a320/Pedestal/ATC_System_switch-";
        } else if (dataref == kATCMode) {
            incrementCommand = "a320/Pedestal/ATC_Mode_switch+";
            decrementCommand = "a320/Pedestal/ATC_Mode_switch-";
        } else if (dataref == kATCAltitude) {
            incrementCommand = "a320/Pedestal/ATC_Alt_switch+";
            decrementCommand = "a320/Pedestal/ATC_Alt_switch-";
        } else if (dataref == kTCASShow) {
            incrementCommand = "a320/Pedestal/TCAS_Show_switch+";
            decrementCommand = "a320/Pedestal/TCAS_Show_switch-";
        } else if (dataref == kTCASTraffic) {
            incrementCommand = "a320/Pedestal/TCAS_Traffic_switch+";
            decrementCommand = "a320/Pedestal/TCAS_Traffic_switch-";
        } else {
            return false;
        }
        return true;
    }
}

FFA320TCASProfile::FFA320TCASProfile(ProductTCAS *product) : TCASAircraftProfile(product) {
    buttons = {
        {0, {"Keypad 1", "a320/Pedestal/ATC_Num1_button"}},
        {1, {"Keypad 2", "a320/Pedestal/ATC_Num2_button"}},
        {2, {"Keypad 3", "a320/Pedestal/ATC_Num3_button"}},
        {3, {"Keypad 4", "a320/Pedestal/ATC_Num4_button"}},
        {4, {"Keypad 5", "a320/Pedestal/ATC_Num5_button"}},
        {5, {"Keypad 6", "a320/Pedestal/ATC_Num6_button"}},
        {6, {"Keypad 7", "a320/Pedestal/ATC_Num7_button"}},
        {7, {"Keypad 0", "a320/Pedestal/ATC_Num8_button"}},
        {8, {"Keypad CLR", "a320/Pedestal/ATC_Num9_button"}},
        {9, {"Ident", "a320/Pedestal/ATC_Ident_button"}},
        {10, {"XPDR STBY", kATCMode, TCASDatarefType::SET_VALUE, 0}},
        {11, {"XPDR AUTO", kATCMode, TCASDatarefType::SET_VALUE, 1}},
        {12, {"XPDR ON", kATCMode, TCASDatarefType::SET_VALUE, 2}},
        {13, {"XPDR Unit 1", kATCSystem, TCASDatarefType::SET_VALUE, 0}},
        {14, {"XPDR Unit 2", kATCSystem, TCASDatarefType::SET_VALUE, 1}},
        {15, {"ALT RPTG OFF", kATCAltitude, TCASDatarefType::SET_VALUE, 0}},
        {16, {"ALT RPTG ON", kATCAltitude, TCASDatarefType::SET_VALUE, 1}},
        {17, {"TCAS TFC THRT", kTCASShow, TCASDatarefType::SET_VALUE, 0}},
        {18, {"TCAS TFC ALL", kTCASShow, TCASDatarefType::SET_VALUE, 1}},
        {19, {"TCAS TFC ABV", kTCASShow, TCASDatarefType::SET_VALUE, 2}},
        {20, {"TCAS TFC BLW", kTCASShow, TCASDatarefType::SET_VALUE, 3}},
        {21, {"TCAS MODE STBY", kTCASTraffic, TCASDatarefType::SET_VALUE, 0}},
        {22, {"TCAS MODE TA", kTCASTraffic, TCASDatarefType::SET_VALUE, 1}},
        {23, {"TCAS MODE TA/RA", kTCASTraffic, TCASDatarefType::SET_VALUE, 2}},
    };

    auto datarefs = Dataref::getInstance();
    datarefs->monitorExistingDataref<float>(kTransponderBrightness, [this](float) {
        updateLighting();
    },
        this);
    datarefs->monitorExistingDataref<bool>(kAvionicsPower, [this](bool) {
        updateLighting();
    },
        this);

    for (const char *selector : kFFSelectors) {
        datarefs->monitorExistingDataref<float>(selector, [this, selector](float current) {
            auto target = selectorTargets.find(selector);
            if (target != selectorTargets.end()) {
                reconcileSelector(selector, static_cast<int>(std::lround(current)), target->second);
            }
        },
            this);
    }
    updateLighting();
    bindFFBrightnessWhenAvailable();
    bindFFDisplayWhenAvailable();
    syncSelectorsFromHardwareWhenReady();
}

bool FFA320TCASProfile::IsEligible() {
    auto datarefs = Dataref::getInstance();
    std::string author = datarefs->get<std::string>("sim/aircraft/view/acf_author");
    std::string icao = datarefs->get<std::string>("sim/aircraft/view/acf_ICAO");
    return isFFA320Aircraft(author, icao);
}

const std::vector<std::string> &FFA320TCASProfile::displayDatarefs() const {
    static const std::vector<std::string> datarefs = {kTransponderCode, kAvionicsPower};
    return datarefs;
}

const std::unordered_map<uint16_t, TCASButtonDef> &FFA320TCASProfile::buttonDefs() const {
    return buttons;
}

void FFA320TCASProfile::buttonPressed(const TCASButtonDef *button, XPLMCommandPhase phase) {
    if (!button || button->dataref.empty() || phase == xplm_CommandContinue) {
        return;
    }

    auto datarefs = Dataref::getInstance();
    if (phase == xplm_CommandBegin && button->name.starts_with("Keypad ")) {
        ++codeEntryGeneration;
        bool startingEntry = !codeEntryActive;
        codeEntryActive = true;
        std::optional<char> digit;
        if (button->name != "Keypad CLR") {
            digit = button->name.back();
        }
        bool clearAll = !digit && previousKeypadWasClear;
        previousKeypadWasClear = !digit;
        std::optional<std::string_view> initialCode;
        std::string committedCode;
        if (startingEntry && !digit) {
            committedCode = formatFFA320SquawkCode(datarefs->get<int>(kTransponderCode));
            initialCode = committedCode;
        }
        pendingCode = updateFFA320PendingCode(std::move(pendingCode), digit, initialCode, clearAll);
        product->setLCDText(pendingCode);
        if (pendingCode.size() == 4) {
            uint64_t completedGeneration = codeEntryGeneration;
            AppState::getInstance()->executeAfter(250, product, [this, completedGeneration]() {
                if (codeEntryGeneration == completedGeneration) {
                    pendingCode.clear();
                    codeEntryActive = false;
                    previousKeypadWasClear = false;
                    updateDisplays();
                }
            });
        }
    }

    if (button->datarefType == TCASDatarefType::SET_VALUE) {
        if (phase != xplm_CommandBegin) {
            return;
        }

        int current = static_cast<int>(std::lround(datarefs->get<float>(button->dataref.c_str())));
        int target = static_cast<int>(button->value);
        selectorTargets[button->dataref] = target;
        reconcileSelector(button->dataref, current, target);
        return;
    }

    datarefs->executeCommand(button->dataref.c_str(), phase);
}

void FFA320TCASProfile::reconcileSelector(const std::string &dataref, int current, int target) {
    std::string_view incrementCommand;
    std::string_view decrementCommand;
    if (!selectorCommands(dataref, incrementCommand, decrementCommand)) {
        return;
    }

    for (const auto &move : planFFA320SelectorMove(current, target, incrementCommand, decrementCommand)) {
        Dataref::getInstance()->executeCommand(move.command.data());
    }
}

void FFA320TCASProfile::bindFFBrightnessWhenAvailable() {
    if (ffBrightnessBound) {
        return;
    }

    auto datarefs = Dataref::getInstance();
    if (datarefs->exists(kFFPedestalBrightness)) {
        ffBrightnessBound = true;
        datarefs->monitorExistingDataref<float>(kFFPedestalBrightness, [this](float) {
            updateLighting();
        },
            this);
        updateLighting();
        return;
    }

    AppState::getInstance()->executeAfter(250, product, [this]() {
        bindFFBrightnessWhenAvailable();
    });
}

void FFA320TCASProfile::bindFFDisplayWhenAvailable() {
    if (ffDisplayBound) {
        return;
    }

    auto datarefs = Dataref::getInstance();
    if (std::ranges::all_of(kFFCodeDigitStates, [datarefs](const char *dataref) {
            return datarefs->exists(dataref);
        })) {
        ffDisplayBound = true;
        for (const char *digitState : kFFCodeDigitStates) {
            datarefs->monitorExistingDataref<float>(digitState, [this](float) {
                updateDisplays();
            },
                this);
        }
        updateDisplays();
        return;
    }

    AppState::getInstance()->executeAfter(250, product, [this]() {
        bindFFDisplayWhenAvailable();
    });
}

void FFA320TCASProfile::syncSelectorsFromHardwareWhenReady() {
    if (startupSelectorsSynchronized) {
        return;
    }

    auto datarefs = Dataref::getInstance();
    bool selectorsReady = std::ranges::all_of(kFFSelectors, [datarefs](const char *dataref) {
        std::string_view incrementCommand;
        std::string_view decrementCommand;
        return selectorCommands(dataref, incrementCommand, decrementCommand) && datarefs->exists(dataref) &&
               datarefs->commandExists(incrementCommand.data()) && datarefs->commandExists(decrementCommand.data());
    });
    if (product->hasHardwareButtonState() && selectorsReady) {
        for (const auto &[hardwareButtonIndex, button] : buttons) {
            if (button.datarefType != TCASDatarefType::SET_VALUE || !product->isHardwareButtonActive(hardwareButtonIndex)) {
                continue;
            }

            int current = static_cast<int>(std::lround(datarefs->get<float>(button.dataref.c_str())));
            int target = static_cast<int>(button.value);
            selectorTargets[button.dataref] = target;
            reconcileSelector(button.dataref, current, target);
        }
        startupSelectorsSynchronized = true;
        return;
    }

    AppState::getInstance()->executeAfter(250, product, [this]() {
        syncSelectorsFromHardwareWhenReady();
    });
}

void FFA320TCASProfile::updateLighting() {
    auto datarefs = Dataref::getInstance();
    bool hasPower = datarefs->get<bool>(kAvionicsPower);
    float brightness = ffBrightnessBound
                         ? datarefs->get<float>(kFFPedestalBrightness) / 100.0f
                         : datarefs->get<float>(kTransponderBrightness);
    uint8_t backlight = hasPower ? static_cast<uint8_t>(std::clamp(brightness, 0.0f, 1.0f) * 255.0f) : 0;
    product->setLedBrightness(TCASLed::BACKLIGHT, backlight);
    product->setLedBrightness(TCASLed::LCD_BRIGHTNESS, hasPower ? 255 : 0);
    product->setLedBrightness(TCASLed::OVERALL_LEDS_BRIGHTNESS, hasPower ? 255 : 0);
    product->setLedBrightness(TCASLed::ATC_FAIL, 0);
}

void FFA320TCASProfile::updateDisplays() {
    if (!product) {
        return;
    }

    auto datarefs = Dataref::getInstance();
    if (!datarefs->getCached<bool>(kAvionicsPower)) {
        ++codeEntryGeneration;
        pendingCode.clear();
        codeEntryActive = false;
        previousKeypadWasClear = false;
        product->setLCDText("");
        return;
    }

    if (ffDisplayBound) {
        std::array<int, 4> states;
        std::ranges::transform(kFFCodeDigitStates, states.begin(), [datarefs](const char *digitState) {
            return static_cast<int>(std::lround(datarefs->getCached<float>(digitState)));
        });
        product->setLCDText(formatFFA320DisplayStates(states));
        return;
    }

    std::string committedCode = formatFFA320SquawkCode(datarefs->getCached<int>(kTransponderCode));
    if (codeEntryActive) {
        if (pendingCode.size() == 4 && pendingCode == committedCode) {
            ++codeEntryGeneration;
            pendingCode.clear();
            codeEntryActive = false;
            previousKeypadWasClear = false;
        } else {
            product->setLCDText(pendingCode);
            return;
        }
    }

    product->setLCDText(committedCode);
}
