#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/CCKeyboardDispatcher.hpp>
#include <Geode/ui/Popup.hpp>

using namespace geode::prelude;

struct UVState {
    bool noclip = false;
    bool practiceMusic = true;
    bool safeMode = true;
    bool cheatIndicator = true;
    float speed = 1.0f;

    bool isCheating() const {
        return noclip || std::abs(speed - 1.0f) > 0.01f;
    }
} g_uv;

void applySpeedhack() {
    CCDirector::sharedDirector()->getScheduler()->setTimeScale(g_uv.speed);
    if (auto engine = FMODAudioEngine::sharedEngine()) {
        if (engine->m_backgroundMusicChannel) {
            engine->m_backgroundMusicChannel->setPitch(g_uv.speed);
        }
    }
}

class UltraVioletPopup : public geode::Popup {
protected:
    CCLabelBMFont* m_speedLabel = nullptr;

    CCMenuItemToggler* makeToggle(const char* text, bool initial, SEL_MenuHandler cb, float y) {
        auto win = m_mainLayer->getContentSize();
        auto label = CCLabelBMFont::create(text, "bigFont.fnt");
        label->setScale(0.45f);
        label->setAnchorPoint({0.f, 0.5f});
        label->setPosition({35.f, y});
        m_mainLayer->addChild(label);

        auto toggler = CCMenuItemToggler::createWithStandardSprites(this, cb, 0.7f);
        toggler->toggle(initial);
        toggler->setPosition({win.width - 45.f, y});
        return toggler;
    }

    void updateSpeedLabel() {
        if (m_speedLabel) {
            m_speedLabel->setString(fmt::format("Speedhack: {:.2f}x", g_uv.speed).c_str());
        }
    }

    bool init() {
        if (!Popup::init(340.f, 240.f)) return false;
        this->setTitle("UltraViolet v1.0.0");

        auto win = m_mainLayer->getContentSize();
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(menu);

        menu->addChild(makeToggle("NoClip", g_uv.noclip, menu_selector(UltraVioletPopup::onToggleNoclip), 175.f));
        menu->addChild(makeToggle("Practice Music", g_uv.practiceMusic, menu_selector(UltraVioletPopup::onToggleMusic), 140.f));
        menu->addChild(makeToggle("Auto Safe Mode", g_uv.safeMode, menu_selector(UltraVioletPopup::onToggleSafe), 105.f));
        menu->addChild(makeToggle("Cheat Indicator", g_uv.cheatIndicator, menu_selector(UltraVioletPopup::onToggleInd), 70.f));

        m_speedLabel = CCLabelBMFont::create("", "goldFont.fnt");
        m_speedLabel->setScale(0.55f);
        m_speedLabel->setPosition({win.width / 2.f, 32.f});
        m_mainLayer->addChild(m_speedLabel);

        auto leftSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        leftSpr->setScale(0.6f);
        auto leftBtn = CCMenuItemSpriteExtra::create(leftSpr, this, menu_selector(UltraVioletPopup::onSpeedDown));
        leftBtn->setPosition({55.f, 32.f});
        menu->addChild(leftBtn);

        auto rightSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        rightSpr->setFlipX(true);
        rightSpr->setScale(0.6f);
        auto rightBtn = CCMenuItemSpriteExtra::create(rightSpr, this, menu_selector(UltraVioletPopup::onSpeedUp));
        rightBtn->setPosition({win.width - 55.f, 32.f});
        menu->addChild(rightBtn);

        updateSpeedLabel();
        this->setID("ultraviolet-popup");
        return true;
    }

    void onToggleNoclip(CCObject* sender) {
        g_uv.noclip = !static_cast<CCMenuItemToggler*>(sender)->isToggled();
    }
    void onToggleMusic(CCObject* sender) {
        g_uv.practiceMusic = !static_cast<CCMenuItemToggler*>(sender)->isToggled();
    }
    void onToggleSafe(CCObject* sender) {
        g_uv.safeMode = !static_cast<CCMenuItemToggler*>(sender)->isToggled();
    }
    void onToggleInd(CCObject* sender) {
        g_uv.cheatIndicator = !static_cast<CCMenuItemToggler*>(sender)->isToggled();
    }
    void onSpeedDown(CCObject*) {
        if (g_uv.speed > 0.25f) g_uv.speed = std::round((g_uv.speed - 0.25f) * 100.f) / 100.f;
        applySpeedhack();
        updateSpeedLabel();
    }
    void onSpeedUp(CCObject*) {
        if (g_uv.speed < 2.0f) g_uv.speed = std::round((g_uv.speed + 0.25f) * 100.f) / 100.f;
        applySpeedhack();
        updateSpeedLabel();
    }

public:
    static UltraVioletPopup* create() {
        auto ret = new UltraVioletPopup();
        if (ret && ret->init()) { ret->autorelease(); return ret; }
        delete ret;
        return nullptr;
    }
};

class $modify(UVKeyboardDispatcher, CCKeyboardDispatcher) {
    bool dispatchKeyboardMSG(enumKeyCodes key, bool down, bool repeat, double timestamp) {
        if (down && !repeat && key == enumKeyCodes::KEY_Tab) {
            if (auto scene = CCDirector::sharedDirector()->getRunningScene()) {
                if (auto existing = scene->getChildByID("ultraviolet-popup")) {
                    existing->removeFromParent();
                } else if (auto popup = UltraVioletPopup::create()) {
                    popup->show();
                }
            }
            return true;
        }
        return CCKeyboardDispatcher::dispatchKeyboardMSG(key, down, repeat, timestamp);
    }
};

class $modify(UVPlayLayer, PlayLayer) {
    struct Fields {
        CCDrawNode* m_indicator = nullptr;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
        if (g_uv.cheatIndicator) {
            auto win = CCDirector::sharedDirector()->getWinSize();
            auto dot = CCDrawNode::create();
            ccColor4F col = g_uv.isCheating() ? ccColor4F{1.f, 0.2f, 0.2f, 1.f} : ccColor4F{0.2f, 1.f, 0.3f, 1.f};
            dot->drawDot({12.f, win.height - 12.f}, 4.5f, col);
            this->addChild(dot, 100);
            m_fields->m_indicator = dot;
        }
        return true;
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        if (m_fields->m_indicator) {
            auto win = CCDirector::sharedDirector()->getWinSize();
            m_fields->m_indicator->clear();
            ccColor4F col = g_uv.isCheating() ? ccColor4F{1.f, 0.2f, 0.2f, 1.f} : ccColor4F{0.2f, 1.f, 0.3f, 1.f};
            m_fields->m_indicator->drawDot({12.f, win.height - 12.f}, 4.5f, col);
        }
    }

    void destroyPlayer(PlayerObject* player, GameObject* obj) {
        if (g_uv.noclip && obj != m_anticheatSpike) return;
        PlayLayer::destroyPlayer(player, obj);
    }

    void startMusic() {
        bool wasPractice = m_isPracticeMode;
        if (g_uv.practiceMusic) m_isPracticeMode = false;
        PlayLayer::startMusic();
        m_isPracticeMode = wasPractice;
    }

    void levelComplete() {
        if (g_uv.safeMode && g_uv.isCheating()) {
            this->resetLevel();
            return;
        }
        PlayLayer::levelComplete();
    }

    void showNewBest(bool newReward, int orbs, int diamonds, bool demonKey, bool noRetry, bool noTitle) {
        if (g_uv.safeMode && g_uv.isCheating()) return;
        PlayLayer::showNewBest(newReward, orbs, diamonds, demonKey, noRetry, noTitle);
    }
};
