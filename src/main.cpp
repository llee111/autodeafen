#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

#ifdef GEODE_IS_WINDOWS
#include <Windows.h>
#endif

using namespace geode::prelude;

namespace {
#ifdef GEODE_IS_WINDOWS
    WORD parseKey(std::string const& s) {
        if (s.empty()) return 0;
        // Function keys: F1..F24
        if ((s[0] == 'F' || s[0] == 'f') && s.size() >= 2) {
            int n = std::atoi(s.c_str() + 1);
            if (n >= 1 && n <= 24) return static_cast<WORD>(VK_F1 + (n - 1));
        }
        SHORT vk = VkKeyScanA(s[0]);
        return vk == -1 ? 0 : static_cast<WORD>(vk & 0xFF);
    }

    INPUT makeKey(WORD vk, bool up) {
        INPUT in{};
        in.type = INPUT_KEYBOARD;
        in.ki.wVk = vk;
        in.ki.wScan = static_cast<WORD>(MapVirtualKeyA(vk, MAPVK_VK_TO_VSC));
        in.ki.dwFlags = up ? KEYEVENTF_KEYUP : 0;
        return in;
    }

    void pressHotkey() {
        auto mod = Mod::get();
        WORD key = parseKey(mod->getSettingValue<std::string>("key"));
        if (!key) {
            log::warn("Auto Deafen: invalid key setting");
            return;
        }

        std::vector<WORD> mods;
        if (mod->getSettingValue<bool>("ctrl"))  mods.push_back(VK_CONTROL);
        if (mod->getSettingValue<bool>("shift")) mods.push_back(VK_SHIFT);
        if (mod->getSettingValue<bool>("alt"))   mods.push_back(VK_MENU);

        std::vector<INPUT> inputs;
        for (auto m : mods) inputs.push_back(makeKey(m, false));
        inputs.push_back(makeKey(key, false));
        inputs.push_back(makeKey(key, true));
        for (auto it = mods.rbegin(); it != mods.rend(); ++it) {
            inputs.push_back(makeKey(*it, true));
        }

        SendInput(static_cast<UINT>(inputs.size()), inputs.data(), sizeof(INPUT));
    }
#else
    void pressHotkey() {
        log::warn("Auto Deafen: this platform isn't supported yet");
    }
#endif

    // Tracks whether *we* toggled deafen, so we only ever undo our own toggle.
    bool g_deafened = false;

    void deafen() {
        if (g_deafened) return;
        g_deafened = true;
        pressHotkey();
    }

    void undeafen() {
        if (!g_deafened) return;
        g_deafened = false;
        pressHotkey();
    }
}

class $modify(AutoDeafenPlayLayer, PlayLayer) {
    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        auto mod = Mod::get();
        if (!mod->getSettingValue<bool>("enabled")) return;
        if (g_deafened || m_player1->m_isDead) return;
        if (m_isPracticeMode && !mod->getSettingValue<bool>("practice")) return;

        if (this->getCurrentPercent() >= static_cast<float>(mod->getSettingValue<int64_t>("percent"))) {
            deafen();
        }
    }

    void destroyPlayer(PlayerObject* player, GameObject* obj) {
        PlayLayer::destroyPlayer(player, obj);
        // Only undeafen if the death actually registered (noclip-safe).
        if (m_player1 && m_player1->m_isDead) undeafen();
    }

    void resetLevel() {
        undeafen();
        PlayLayer::resetLevel();
    }

    void levelComplete() {
        PlayLayer::levelComplete();
        undeafen();
    }

    void onQuit() {
        undeafen();
        PlayLayer::onQuit();
    }
};
