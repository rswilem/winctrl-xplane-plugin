#ifndef BACKLIGHT_OVERRIDE_H
#define BACKLIGHT_OVERRIDE_H

#include "plugins-menu.h"

#include <cstdint>
#include <functional>
#include <map>
#include <string>

class BacklightOverride {
    private:
        std::string preferenceKey;
        int level = -1;
        std::map<int, uint8_t> requestedLevels;

    public:
        explicit BacklightOverride(uint16_t productId);

        uint8_t resolve(int channel, uint8_t requested);
        uint8_t requested(int channel) const;
        void release();
        MenuItem menuItem(const std::function<void()> &reapply);
};

#endif
