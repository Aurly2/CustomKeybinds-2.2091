#include "EscapeState.hpp"

#include <Geode/Enums.hpp>
#include <Geode/binding/CCMenuItemSpriteExtra.hpp>
#include <Geode/binding/FLAlertLayer.hpp>
#include <Geode/binding/GameManager.hpp>
#include <Geode/binding/GJDropDownLayer.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/binding/PlayLayer.hpp>
#include <Geode/loader/ModEvent.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/UILayer.hpp>
#include <Geode/ui/Label.hpp>
#include <Geode/ui/SimpleAxisLayout.hpp>
#include <Geode/utils/cocos.hpp>

using namespace geode::prelude;

$on_mod(Loaded) {
    KeyboardInputEvent().listen([](KeyboardInputData& data) {
        g_isEscapeKey = (data.key == enumKeyCodes::KEY_Escape);
        return ListenerResult::Propagate;
    }, Priority::VeryLate).leak();
}

static void addBindSprites(CCNodeRGBA* target, const char* action) {
    if (target == nullptr) return;
    target->removeAllChildren();

    auto bindContainer = CCNode::create();
    bool first = true;
    for (auto& bind : Mod::get()->getSettingValue<std::vector<Keybind>>(action)) {
        if (!first) {
            auto separator = Label::create("/", "bigFont.fnt");
            separator->setScale(.8f);
            separator->setOpacity(target->getOpacity());
            bindContainer->addChild(separator);
        }
        first = false;
        auto label = bind.createNode();
        if (auto text = typeinfo_cast<Label*>(label)) {
            text->setFont("bigFont.fnt");
        }
        label->setScale(.8f);
        if (auto rgba = typeinfo_cast<CCRGBAProtocol*>(label)) {
            rgba->setOpacity(target->getOpacity());
        }
        bindContainer->addChild(label);
    }
    bindContainer->setID("binds"_spr);
    bindContainer->setContentSize({
        target->getScaledContentWidth(), 40.f
    });
    bindContainer->setLayout(SimpleRowLayout::create()->setMainAxisScaling(AxisScaling::ScaleDown));
    bindContainer->setAnchorPoint({ .5f, .5f });
    bindContainer->setPosition(target->getContentWidth() / 2, -1.f);
    target->addChild(bindContainer);
}

struct $modify(PauseLayer) {
    static inline bool s_allowActionThrough = false;

    static void onModify(auto& self) {
        (void)self.setHookPriority("PauseLayer::handleAction", Priority::Late);
        (void)self.setHookPriority("PauseLayer::keyDown", Priority::Late);
    }

    void customSetup() {
        PauseLayer::customSetup();

        this->addEventListener(
            KeybindSettingPressedEventV3(Mod::get(), "unpause-level"),
            [this](Keybind const& keybind, bool down, bool repeat, double timestamp) {
                auto ref = Ref(this);

                if (repeat || !down) {
                    return ListenerResult::Propagate;
                }

                // Remove any popups (looking at you, confirm exit)
                if (CCScene* active = CCDirector::sharedDirector()->getRunningScene()) {
                    if (active->getChildByType<FLAlertLayer>(0)) {
                        return ListenerResult::Propagate;
                    }
                }
                this->onResume(nullptr);

                return ListenerResult::Stop;
            }
        );

        this->addEventListener(
            KeybindSettingPressedEventV3(Mod::get(), "exit-level"),
            [this](Keybind const& keybind, bool down, bool repeat, double timestamp) {
                auto ref = Ref(this);

                if (!repeat && down) {
                    this->onQuit(nullptr);
                    return ListenerResult::Stop;
                }
                return ListenerResult::Propagate;
            }
        );

        this->addEventListener(
            KeybindSettingPressedEventV3(Mod::get(), "practice-level"),
            [this](Keybind const& keybind, bool down, bool repeat, double timestamp) {
                auto ref = Ref(this);

                if (!repeat && down) {
                    if (PlayLayer::get() && PlayLayer::get()->m_isPracticeMode) {
                        this->onNormalMode(nullptr);
                    } else {
                        this->onPracticeMode(nullptr);
                    }
                    return ListenerResult::Stop;
                }
                return ListenerResult::Propagate;
            }
        );
    }

    bool handleAction(int action, bool down, double timestamp) {
        if (s_allowActionThrough) {
            s_allowActionThrough = false;
            return PauseLayer::handleAction(action, down, timestamp);
        }
        if (action == static_cast<int>(GJActionID::Pause) && g_isEscapeKey) {
            return PauseLayer::handleAction(action, down, timestamp);
        }
        return false;
    }

    void keyDown(enumKeyCodes key, double timestamp) {
        if (key == enumKeyCodes::KEY_Escape) {
            bool prev = s_allowActionThrough;
            s_allowActionThrough = true;
            PauseLayer::keyDown(key, timestamp);
            s_allowActionThrough = prev;
        }
    }
};

struct $modify(UILayer) {
    static inline bool s_allowActionThrough = false;

    static void onModify(auto& self) {
        (void)self.setHookPriority("UILayer::handleAction", Priority::Late);
        (void)self.setHookPriority("UILayer::keyDown", Priority::Late);
    }

    static inline int platformButton() {
        return 1;
    }

    bool isPaused() {
        return !this->isCurrentPlayLayer()
            || PlayLayer::get()->getParent()->getChildByType<PauseLayer>(0) != nullptr
            || PlayLayer::get()->getChildByType<GJDropDownLayer>(0) != nullptr;
    }

    bool isEditorPlaytest() {
        auto lel = LevelEditorLayer::get();
        if (!lel) return false;
        return lel->m_playbackMode == PlaybackMode::Playing;
    }

    bool isCurrentPlayLayer() {
        auto playLayer = CCScene::get()->getChildByType<PlayLayer>(0);
        return playLayer != nullptr && playLayer == PlayLayer::get() && playLayer->getChildByType<UILayer>(0) == this;
    }

    void pressActionFallthrough(GJActionID action, bool down, double timestamp) {
        if (this->isPaused())
            return;

        // enable quick keys - this mildly diverts from vanilla behavior
        // because some keybinds are only supposed to work with that option enabled
        // however we do provide our own way to disable them
        // so requiring them both to be enabled just ended up confusing users
        auto GM = GameManager::sharedState();
        auto quickKeys = GM->getGameVariable("0163");
        GM->setGameVariable("0163", true);

        bool prev = s_allowActionThrough;
        s_allowActionThrough = true;
        this->handleAction(static_cast<int>(action), down, timestamp);
        s_allowActionThrough = prev;

        // disable quick keys to restore previous state
        GM->setGameVariable("0163", quickKeys);
    }

    bool init(GJBaseGameLayer* layer) {
        if (!UILayer::init(layer))
            return false;

        // delay by a single frame
        geode::Loader::get()->queueInMainThread([this, self = Ref(this)] {
            if (!GJBaseGameLayer::get()) return;

            this->defineKeybind("jump-p1", [this](bool down, bool repeat, double timestamp) {
                if (repeat || (this->isPaused() && !this->isEditorPlaytest())) {
                    return ListenerResult::Propagate;
                }

                GJBaseGameLayer::get()->queueButton(1, down, false, timestamp);
                m_p1Jumping = down;
                return ListenerResult::Stop;
            });
            this->defineKeybind("jump-p2", [this](bool down, bool repeat, double timestamp) {
                if (repeat || (this->isPaused() && !this->isEditorPlaytest())) {
                    return ListenerResult::Propagate;
                }

                GJBaseGameLayer::get()->queueButton(1, down, true, timestamp);
                m_p2Jumping = down;
                return ListenerResult::Stop;
            });

            // do not do anything else in the editor
            if (!PlayLayer::get()) return;

            this->defineKeybind("place-checkpoint", [this](bool down, bool repeat, double timestamp) {
                if (repeat || this->isPaused()) {
                    return ListenerResult::Propagate;
                }
                this->pressActionFallthrough(GJActionID::PlaceCheckpoint, down, timestamp);
                return ListenerResult::Stop;
            });
            this->defineKeybind("delete-checkpoint", [this](bool down, bool repeat, double timestamp) {
                if (repeat || this->isPaused()) {
                    return ListenerResult::Propagate;
                }
                this->pressActionFallthrough(GJActionID::DeleteCheckpoint, down, timestamp);
                return ListenerResult::Stop;
            });
            this->defineKeybind("pause-level", [this](bool down, bool repeat, double timestamp) {
                if (!repeat && down && this->isCurrentPlayLayer() && !this->isPaused()) {
                    PlayLayer::get()->pauseGame(true);
                    return ListenerResult::Stop;
                }
                return ListenerResult::Propagate;
            });
            this->defineKeybind("restart-level", [this](bool down, bool repeat, double timestamp) {
                if (repeat || this->isPaused() || !this->isCurrentPlayLayer()) {
                    return ListenerResult::Propagate;
                }
                this->pressActionFallthrough(GJActionID::Retry, down, timestamp);
                return ListenerResult::Stop;
            });
            this->defineKeybind("full-restart-level", [this](bool down, bool repeat, double timestamp) {
                if (repeat || this->isPaused() || !this->isCurrentPlayLayer()) {
                    return ListenerResult::Propagate;
                }
                this->pressActionFallthrough(GJActionID::FullReset, down, timestamp);
                return ListenerResult::Stop;
            });
            this->defineKeybind("move-left-p1", [this](bool down, bool repeat, double timestamp) {
                if (repeat || this->isPaused()) {
                    return ListenerResult::Propagate;
                }
                this->pressActionFallthrough(GJActionID::Player1Left, down, timestamp);
                return ListenerResult::Stop;
            });
            this->defineKeybind("move-right-p1", [this](bool down, bool repeat, double timestamp) {
                if (repeat || this->isPaused()) {
                    return ListenerResult::Propagate;
                }
                this->pressActionFallthrough(GJActionID::Player1Right, down, timestamp);
                return ListenerResult::Stop;
            });
            this->defineKeybind("move-left-p2", [this](bool down, bool repeat, double timestamp) {
                if (repeat || this->isPaused()) {
                    return ListenerResult::Propagate;
                }
                this->pressActionFallthrough(GJActionID::Player2Left, down, timestamp);
                return ListenerResult::Stop;
            });
            this->defineKeybind("move-right-p2", [this](bool down, bool repeat, double timestamp) {
                if (repeat || this->isPaused()) {
                    return ListenerResult::Propagate;
                }
                this->pressActionFallthrough(GJActionID::Player2Right, down, timestamp);
                return ListenerResult::Stop;
            });
            this->defineKeybind("toggle-hitboxes", [this](bool down, bool repeat, double timestamp) {
                if (!repeat && down && this->isCurrentPlayLayer() && !this->isPaused()) {
                    this->pressActionFallthrough(GJActionID::TogglePracticeHitboxes, down, timestamp);
                    return ListenerResult::Stop;
                }
                return ListenerResult::Propagate;
            });

            // display practice mode button keybinds
            if (auto menu = this->getChildByID("checkpoint-menu")) {
                if (auto add = typeinfo_cast<CCMenuItemSpriteExtra*>(menu->getChildByID("add-checkpoint-button"))) {
                    addBindSprites(
                        typeinfo_cast<CCNodeRGBA*>(add->getNormalImage()),
                        "place-checkpoint"
                    );
                }
                if (auto rem = typeinfo_cast<CCMenuItemSpriteExtra*>(menu->getChildByID("remove-checkpoint-button"))) {
                    addBindSprites(
                        typeinfo_cast<CCNodeRGBA*>(rem->getNormalImage()),
                        "delete-checkpoint"
                    );
                }
            }
        });

        return true;
    }

    void defineKeybind(std::string id, CopyableFunction<bool(bool, bool, double)> callback) {
        // adding the events to GJBaseGameLayer instead
        GJBaseGameLayer::get()->addEventListener(
            KeybindSettingPressedEventV3(Mod::get(), std::move(id)),
            [callback = std::move(callback)](Keybind const& keybind, bool down, bool repeat, double timestamp) {
                return callback(down, repeat, timestamp);
            }
        );
    }

    bool handleAction(int action, bool down, double timestamp) {
        if (s_allowActionThrough) {
            s_allowActionThrough = false;
            return UILayer::handleAction(action, down, timestamp);
        }
        if (action == static_cast<int>(GJActionID::Pause) && g_isEscapeKey) {
            return UILayer::handleAction(action, down, timestamp);
        }
        return false;
    }

    void keyDown(cocos2d::enumKeyCodes key, double timestamp) {
        if (key == enumKeyCodes::KEY_Escape) {
            bool prev = s_allowActionThrough;
            s_allowActionThrough = true;
            UILayer::keyDown(key, timestamp);
            s_allowActionThrough = prev;
        }
    }
};
