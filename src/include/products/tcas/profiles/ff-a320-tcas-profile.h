#ifndef FF_A320_TCAS_PROFILE_H
#define FF_A320_TCAS_PROFILE_H

#include "tcas-aircraft-profile.h"

#include <cstdint>
#include <unordered_map>

class FFA320TCASProfile : public TCASAircraftProfile {
    private:
        std::unordered_map<uint16_t, TCASButtonDef> buttons;
        std::unordered_map<std::string, int> selectorTargets;
        std::string pendingCode;
        bool codeEntryActive = false;
        bool previousKeypadWasClear = false;
        uint64_t codeEntryGeneration = 0;
        bool ffBrightnessBound = false;
        bool ffDisplayBound = false;
        bool startupSelectorsSynchronized = false;
        void bindFFBrightnessWhenAvailable();
        void bindFFDisplayWhenAvailable();
        void syncSelectorsFromHardwareWhenReady();
        void updateLighting();
        void reconcileSelector(const std::string &dataref, int current, int target);

    public:
        explicit FFA320TCASProfile(ProductTCAS *product);

        static bool IsEligible();
        const std::vector<std::string> &displayDatarefs() const override;
        const std::unordered_map<uint16_t, TCASButtonDef> &buttonDefs() const override;
        void buttonPressed(const TCASButtonDef *button, XPLMCommandPhase phase) override;
        void updateDisplays() override;
};

#endif
