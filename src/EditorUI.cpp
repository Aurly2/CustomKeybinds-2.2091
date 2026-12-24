#include "EscapeState.hpp"

#include <Geode/Enums.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/cocos/text_input_node/CCIMEDispatcher.h>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/GeodeUI.hpp>

using namespace geode::prelude;

struct $modify(EditorPauseLayer) {
    static void onModify(auto& self) {
        (void)self.setHookPriority("EditorPauseLayer::keyDown", Priority::Late);
    }

    void customSetup() {
        EditorPauseLayer::customSetup();

        this->addEventListener(
            KeybindSettingPressedEventV3(Mod::get(), "unpause-level"),
            [this](Keybind const& id, bool down, bool repeat, double timestamp) {
                // fix for spacebar crash on mac (robtop use after free)
                auto ref = Ref(this);
                if (!repeat && down) {
                    this->onResume(nullptr);
                    return ListenerResult::Stop;
                }
                return ListenerResult::Propagate;
            }
        );
    }

    void keyDown(enumKeyCodes key, double timestamp) {
        if (key == enumKeyCodes::KEY_Escape) {
            EditorPauseLayer::keyDown(key, timestamp);
        }
    }
};

struct $modify(EditorUI) {
    static inline bool s_allowActionThrough = false;
    static inline bool s_allowPassThrough = false;

    static void onModify(auto& self) {
        (void)self.setHookPriority("EditorUI::handleAction", Priority::Replace);
        (void)self.setHookPriority("EditorUI::keyDown", Priority::Replace);
        (void)self.setHookPriority("EditorUI::keyUp", Priority::Late);
    }

    bool init(LevelEditorLayer* lel) {
        if (!EditorUI::init(lel))
            return false;

        Loader::get()->queueInMainThread([this, self = Ref(this), lel = Ref(lel)] {
            if (!LevelEditorLayer::get()) return;

            this->defineKeybind("move-left-p1", [lel](bool down, bool repeat, double timestamp) {
                if (!repeat && lel->m_playbackMode == PlaybackMode::Playing) {
                    lel->queueButton(static_cast<int>(PlayerButton::Left), down, false, timestamp);
                    return ListenerResult::Stop;
                }
                return ListenerResult::Propagate;
            });
            this->defineKeybind("move-right-p1", [lel](bool down, bool repeat, double timestamp) {
                if (!repeat && lel->m_playbackMode == PlaybackMode::Playing) {
                    lel->queueButton(static_cast<int>(PlayerButton::Right), down, false, timestamp);
                    return ListenerResult::Stop;
                }
                return ListenerResult::Propagate;
            });
            this->defineKeybind("move-left-p2", [lel](bool down, bool repeat, double timestamp) {
                if (!repeat && lel->m_playbackMode == PlaybackMode::Playing) {
                    lel->queueButton(static_cast<int>(PlayerButton::Left), down, true, timestamp);
                    return ListenerResult::Stop;
                }
                return ListenerResult::Propagate;
            });
            this->defineKeybind("move-right-p2", [lel](bool down, bool repeat, double timestamp) {
                if (!repeat && lel->m_playbackMode == PlaybackMode::Playing) {
                    lel->queueButton(static_cast<int>(PlayerButton::Right), down, true, timestamp);
                    return ListenerResult::Stop;
                }
                return ListenerResult::Propagate;
            });
            this->defineKeybind("build-mode", [this](double timestamp) {
                this->passThroughAction(GJActionID::CreateMode, true, timestamp);
            });
            this->defineKeybind("edit-mode", [this](double timestamp) {
                this->passThroughAction(GJActionID::EditMode, true, timestamp);
            });
            this->defineKeybind("delete-mode", [this](double timestamp) {
                this->passThroughAction(GJActionID::DeleteMode, true, timestamp);
            });
            this->defineKeybind("rotate-ccw", [this](bool repeat, double timestamp) {
                this->passThroughAction(GJActionID::RotateCCW, true, timestamp);
            });
            this->defineKeybind("rotate-cw", [this](bool repeat, double timestamp) {
                this->passThroughAction(GJActionID::RotateCW, true, timestamp);
            });
            this->defineKeybind("flip-x", [this](bool repeat, double timestamp) {
                this->passThroughAction(GJActionID::FlipX, true, timestamp);
            });
            this->defineKeybind("flip-y", [this](bool repeat, double timestamp) {
                this->passThroughAction(GJActionID::FlipY, true, timestamp);
            });
            this->defineKeybind("delete", [this](double timestamp) {
                this->passThroughAction(GJActionID::DeleteSelected, true, timestamp);
            });
            this->defineKeybind("undo", [this](bool repeat, double timestamp) {
                this->passThroughAction(GJActionID::Undo, true, timestamp);
            });
            this->defineKeybind("redo", [this](bool repeat, double timestamp) {
                this->passThroughAction(GJActionID::Redo, true, timestamp);
            });
            this->defineKeybind("deselect-all", [this](double timestamp) {
                this->passThroughAction(GJActionID::DeselectAll, true, timestamp);
            });
            this->defineKeybind("copy", [this](double timestamp) {
                this->passThroughAction(GJActionID::Copy, true, timestamp);
            });
            this->defineKeybind("paste", [this](bool repeat, double timestamp) {
                this->passThroughAction(GJActionID::Paste, true, timestamp);
            });
            this->defineKeybind("copy-paste", [this](bool repeat, double timestamp) {
                this->passThroughAction(GJActionID::Duplicate, true, timestamp);
            });
            this->defineKeybind("toggle-rotate", [this](double timestamp) {
                this->passThroughAction(GJActionID::Rotate, true, timestamp);
            });
            this->defineKeybind("toggle-transform", [this](double timestamp) {
                this->passThroughAction(GJActionID::Transform, true, timestamp);
            });
            this->defineKeybind("toggle-free-move", [this](double timestamp) {
                this->passThroughAction(GJActionID::FreeMove, true, timestamp);
            });
            this->defineKeybind("toggle-swipe", [this](double timestamp) {
                this->passThroughAction(GJActionID::Swipe, true, timestamp);
            });
            this->defineKeybind("toggle-snap", [this](double timestamp) {
                this->passThroughAction(GJActionID::Snap, true, timestamp);
            });
            this->defineKeybind("playtest", [this](double timestamp) {
                this->passThroughAction(GJActionID::Playtest, true, timestamp);
            });
            this->defineKeybind("playback-music", [this](double timestamp) {
                EditorUI::onPlayback(nullptr);
            });
            this->defineKeybind("prev-build-tab", [this](bool repeat, double timestamp) {
                // not passthrough because this is different from vanilla
                auto t = m_selectedTab - 1;
                if (t < 0) {
                    t = m_tabsArray->count() - 1;
                }
                this->selectBuildTab(t);
            });
            this->defineKeybind("next-build-tab", [this](bool repeat, double timestamp) {
                // not passthrough because this is different from vanilla
                auto t = m_selectedTab + 1;
                if (t > static_cast<int>(m_tabsArray->count() - 1)) {
                    t = 0;
                }
                this->selectBuildTab(t);
            });
            this->defineKeybind("next-layer", [this](bool repeat, double timestamp) {
                this->passThroughAction(GJActionID::GroupUp, true, timestamp);
            });
            this->defineKeybind("prev-layer", [this](bool repeat, double timestamp) {
                this->passThroughAction(GJActionID::GroupDown, true, timestamp);
            });
            this->defineKeybind("scroll-up", [this](bool repeat, double timestamp) {
                this->moveGamelayer({ .0f, 10.f });
            });
            this->defineKeybind("scroll-down", [this](bool repeat, double timestamp) {
                this->moveGamelayer({ .0f, -10.f });
            });
            this->defineKeybind("zoom-in", [this](bool repeat, double timestamp) {
                this->zoomIn(nullptr);
            });
            this->defineKeybind("zoom-out", [this](bool repeat, double timestamp) {
                this->zoomOut(nullptr);
            });
            this->defineKeybind("move-obj-left", [this](bool repeat, double timestamp) {
                this->passThroughAction(GJActionID::MoveLeft, true, timestamp);
            });
            this->defineKeybind("move-obj-right", [this](bool repeat, double timestamp) {
                this->passThroughAction(GJActionID::MoveRight, true, timestamp);
            });
            this->defineKeybind("move-obj-up", [this](bool repeat, double timestamp) {
                this->passThroughAction(GJActionID::MoveUp, true, timestamp);
            });
            this->defineKeybind("move-obj-down", [this](bool repeat, double timestamp) {
                this->passThroughAction(GJActionID::MoveDown, true, timestamp);
            });
            this->defineKeybind("move-obj-left-small", [this](bool repeat, double timestamp) {
                this->passThroughAction(GJActionID::MoveLeftSmall, true, timestamp);
            });
            this->defineKeybind("move-obj-right-small", [this](bool repeat, double timestamp) {
                this->passThroughAction(GJActionID::MoveRightSmall, true, timestamp);
            });
            this->defineKeybind("move-obj-up-small", [this](bool repeat, double timestamp) {
                this->passThroughAction(GJActionID::MoveUpSmall, true, timestamp);
            });
            this->defineKeybind("move-obj-down-small", [this](bool repeat, double timestamp) {
                this->passThroughAction(GJActionID::MoveDownSmall, true, timestamp);
            });
            this->defineKeybind("lock-preview", [this](double timestamp) {
                this->passThroughAction(GJActionID::PreviewLock, true, timestamp);
            });
            this->defineKeybind("unlock-preview", [this](double timestamp) {
                this->passThroughAction(GJActionID::PreviewUnlock, true, timestamp);
            });
            this->defineKeybind("toggle-preview-mode", [this](double timestamp) {
                this->passThroughAction(GJActionID::PreviewMode, true, timestamp);
            });
            this->defineKeybind("toggle-particle-icons", [this](double timestamp) {
                this->passThroughAction(GJActionID::ParticleIcons, true, timestamp);
            });
            this->defineKeybind("toggle-editor-hitboxes", [this](double timestamp) {
                this->passThroughAction(GJActionID::ShowHitboxes, true, timestamp);
            });
            this->defineKeybind("toggle-hide-invisible", [this](double timestamp) {
                this->passThroughAction(GJActionID::HideInvisible, true, timestamp);
            });
            this->defineKeybind("toggle-link-controls", [this](double timestamp) {
                this->passThroughAction(GJActionID::LinkMode, true, timestamp);
            });
            this->defineKeybind("toggle-trace-in", [this](double timestamp) {
                this->passThroughAction(GJActionID::TraceIn, true, timestamp);
            });
            this->defineKeybind("toggle-trace-out", [this](double timestamp) {
                this->passThroughAction(GJActionID::TraceOut, true, timestamp);
            });
            for (int i = 0; i < 10; i += 1) {
                auto saveAction = static_cast<GJActionID>(static_cast<int>(GJActionID::SavePos0) + i);
                auto loadAction = static_cast<GJActionID>(static_cast<int>(GJActionID::LoadPos0) + i);
                this->defineKeybind(fmt::format("save-editor-position-{}", i), [this, saveAction](double timestamp) {
                    this->passThroughAction(saveAction, true, timestamp);
                });
                this->defineKeybind(fmt::format("load-editor-position-{}", i), [this, loadAction](double timestamp) {
                    this->passThroughAction(loadAction, true, timestamp);
                });
            }
            this->defineKeybind("pan-editor", [this, lel](bool down, bool repeat, double timestamp) {
                if (!repeat && lel->m_playbackMode != PlaybackMode::Playing) {
                    this->passThroughAction(GJActionID::Spacebar, down, timestamp);
                    return ListenerResult::Stop;
                }
                return ListenerResult::Propagate;
            });
        });

        return true;
    }

    // popups are frequently in use, and we don't want keybinds to interfere with them
    bool isTopLevel() {
        if (CCIMEDispatcher::sharedDispatcher()->hasDelegate()) return false;

        if (auto handlers = CCKeyboardDispatcher::get()->m_pHandlers; handlers && handlers->count() > 0) {
            if (auto handler = static_cast<CCKeyboardHandler*>(handlers->lastObject())) {
                return static_cast<CCKeyboardDelegate*>(this) == handler->m_pDelegate;
            }
        }

        return true;
    }

    void defineKeybind(std::string id, CopyableFunction<bool(bool, bool, double)> callback) {
        this->addEventListener(
            KeybindSettingPressedEventV3(Mod::get(), std::move(id)),
            [callback = std::move(callback), this](Keybind const& keybind, bool down, bool repeat, double timestamp) {
                if (!isTopLevel()) return ListenerResult::Propagate;
                return callback(down, repeat, timestamp);
            }
        );
    }

    void defineKeybind(std::string id, CopyableFunction<void(bool, double)> callback) {
        this->addEventListener(
            KeybindSettingPressedEventV3(Mod::get(), std::move(id)),
            [callback = std::move(callback), this](Keybind const& keybind, bool down, bool repeat, double timestamp) {
                if (down) {
                    if (!isTopLevel()) return ListenerResult::Propagate;

                    callback(repeat, timestamp);
                    return ListenerResult::Stop;
                }
                return ListenerResult::Propagate;
            }
        );
    }

    void defineKeybind(std::string id, CopyableFunction<void(double)> callback) {
        this->addEventListener(
            KeybindSettingPressedEventV3(Mod::get(), std::move(id)),
            [callback = std::move(callback), this](Keybind const& keybind, bool down, bool repeat, double timestamp) {
                if (!repeat && down) {
                    if (!isTopLevel()) return ListenerResult::Propagate;

                    callback(timestamp);
                    return ListenerResult::Stop;
                }
                return ListenerResult::Propagate;
            }
        );
    }

    void passThroughAction(GJActionID action, bool down, double timestamp) {
        bool prev = s_allowActionThrough;
        s_allowActionThrough = true;
        this->handleAction(static_cast<int>(action), down, timestamp);
        s_allowActionThrough = prev;
    }

    bool handleAction(int action, bool down, double timestamp) {
        if (s_allowActionThrough) {
            s_allowActionThrough = false;
            return EditorUI::handleAction(action, down, timestamp);
        }
        if (action == static_cast<int>(GJActionID::EditorPause) && g_isEscapeKey) {
            return EditorUI::handleAction(action, down, timestamp);
        }
        return false;
    }

    void keyDown(enumKeyCodes key, double timestamp) {
        if (key == enumKeyCodes::KEY_Escape) {
            bool prev = s_allowActionThrough;
            s_allowActionThrough = true;
            EditorUI::keyDown(key, timestamp);
            s_allowActionThrough = prev;
        }
        else if (s_allowPassThrough) {
            s_allowPassThrough = false;
            EditorUI::keyDown(key, timestamp);
        }
    }

    void keyUp(enumKeyCodes key, double timestamp) {
        if (s_allowPassThrough) {
            s_allowPassThrough = false;
            EditorUI::keyUp(key, timestamp);
        }
    }
};
