#ifndef FF_A320_TCAS_PROFILE_H
#define FF_A320_TCAS_PROFILE_H

#include "tcas-aircraft-profile.h"

#include <unordered_map>

class FFA320TCASProfile : public TCASAircraftProfile {
    private:
        std::unordered_map<uint16_t, TCASButtonDef> buttons;
        std::unordered_map<std::string, int> selectorTargets;
        bool ffBrightnessBound = false;
        void bindFFBrightnessWhenAvailable();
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
