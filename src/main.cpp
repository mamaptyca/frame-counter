#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include <cmath>
#include <deque>
#include <map>
#include <string>

using namespace geode::prelude;

namespace {
    constexpr double TPS = 240.0; // физических кадров в секунду
    constexpr size_t MAX_LINES = 8;

    std::deque<std::string> g_lines;
    std::map<int, int> g_held; // игрок+кнопка -> кадр нажатия
    int g_lastPress = -1;
    int g_clicks = 0;
    CCLabelBMFont* g_label = nullptr;

    void refresh() {
        if (!g_label) return;
        std::string text = fmt::format("Clicks: {}", g_clicks);
        for (auto const& line : g_lines) {
            text += "\n" + line;
        }
        g_label->setString(text.c_str());
    }

    void clearData() {
        g_lines.clear();
        g_held.clear();
        g_lastPress = -1;
        g_clicks = 0;
        refresh();
    }
}

class $modify(FrameInputLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        GJBaseGameLayer::handleButton(down, button, isPlayer1);

        if (!g_label || static_cast<GJBaseGameLayer*>(PlayLayer::get()) != this) return;

        int frame = static_cast<int>(std::llround(m_gameState.m_levelTime * TPS));
        int key = button * 2 + (isPlayer1 ? 0 : 1);
        char const* name = button == 2 ? "L" : button == 3 ? "R" : "J";
        char const* player = isPlayer1 ? "P1" : "P2";

        if (down) {
            if (g_held.contains(key)) return; // повтор без отпускания
            g_held[key] = frame;
            ++g_clicks;
            std::string gap = g_lastPress < 0 ? "-" : std::to_string(frame - g_lastPress);
            g_lines.push_back(fmt::format("{} {} down f{} (gap {})", player, name, frame, gap));
            g_lastPress = frame;
        } else {
            auto it = g_held.find(key);
            if (it == g_held.end()) return;
            g_lines.push_back(fmt::format("{} {} up f{} (hold {})", player, name, frame, frame - it->second));
            g_held.erase(it);
        }

        while (g_lines.size() > MAX_LINES) g_lines.pop_front();
        refresh();
    }
};

class $modify(FramePlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        g_label = nullptr;
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;

        if (Mod::get()->getSettingValue<bool>("enabled")) {
            auto size = CCDirector::get()->getWinSize();
            g_label = CCLabelBMFont::create("Clicks: 0", "chatFont.fnt");
            g_label->setAnchorPoint({0.f, 1.f});
            g_label->setPosition({5.f, size.height - 20.f});
            g_label->setScale(0.6f);
            g_label->setOpacity(200);
            m_uiLayer->addChild(g_label, 1000);
            clearData();
        }
        return true;
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        clearData();
    }

    void onQuit() {
        g_label = nullptr;
        PlayLayer::onQuit();
    }
};
