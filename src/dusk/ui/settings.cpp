#include "dusk/legacy_practice.h"
#include "settings.hpp"

#include "bool_button.hpp"
#include "color_input.hpp"
#include "controller_config.hpp"
#include "dusk/io.hpp"
#include "dusk/main.h"
#include "graphics_tuner.hpp"
#include "menu_bar.hpp"
#include "modal.hpp"
#include "number_button.hpp"
#include "pane.hpp"
#include "prelaunch.hpp"
#include "saves_window.hpp"
#include "slide_message_editor.hpp"
#include "touch_controls_editor.hpp"
#include "touch_controls_common.hpp"
#include "ui.hpp"

#include <dolphin/vi.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_scancode.h>
#include "dusk/app_info.hpp"
#include "dusk/audio/DuskAudioSystem.h"
#include "dusk/audio/DuskDsp.hpp"
#include "dusk/config.hpp"
#include "dusk/data.hpp"
#include "dusk/discord_presence.hpp"
#include "dusk/hotkeys.h"
#include "dusk/imgui/ImGuiEngine.hpp"
#include "dusk/language.hpp"
#include "dusk/livesplit.h"
#include "dusk/presentation.hpp"
#include "dusk/speedrun.h"

#include <aurora/gfx.h>
#include <aurora/lib/window.hpp>
#include <borealis/file_select.hpp>
#include <borealis/io.hpp>
#if BOREALIS_HAS_SENTRY
#include <borealis/sentry.hpp>
#endif
#include <fmt/format.h>
#include <SDL3/SDL_filesystem.h>

#include <algorithm>
#include <filesystem>
#include <memory>
#include <optional>

#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif

#if defined(TARGET_ANDROID) || defined(__ANDROID__) ||                                             \
    (defined(__APPLE__) && TARGET_OS_IOS && !TARGET_OS_MACCATALYST)
#define TOUCH_CONTROLS_AVAILABLE true
#else
#define TOUCH_CONTROLS_AVAILABLE false
#endif

namespace dusk::ui {
namespace {

constexpr std::array kCardFileTypes = {
    "Card Image",
    "GCI Folder",
};

constexpr std::array kFpsOverlayCornerNames = {
    "Top Left",
    "Top Right",
    "Bottom Left",
    "Bottom Right",
};

constexpr std::array kInterpolationModes = {
    "Off",
    "Capped",
    "Unlimited",
};

constexpr std::array kAudioOutputModeNames = {
    "Stereo (Speakers)",
    "Stereo (Headphones)",
    "5.1 Surround",
    "7.1 Surround",
};

constexpr std::array kLetterboxModes = {
    "Off",
    "On",
    "Only During Gameplay",
    "Only During Cutscenes",
};

constexpr std::array kTouchTargetingLabels = {
    "Hybrid",
    "Hold",
    "Switch",
};

constexpr std::array kTouchTargetingDescriptions = {
    "Tap once to lock on when a target is found. Double-tap when none is found to hold L.",
    "L stays held only while your finger is on the button.",
    "Tap L to keep it held. Tap again to release it.",
};

constexpr std::array kGyroInputModeLabels = {
    "Sensor",
    "Mouse",
};

constexpr std::array kRupeeSlideOverlayModes = {
    "ImGui",
    "In-game",
    "Both",
};

constexpr std::array kRupeeSlideMessagePositions = {
    "Normal",
    "Top Left",
    "Top Right",
    "Bottom Left",
    "Bottom Center",
    "Bottom Right",
    "Custom",
};

constexpr std::array kRupeeSlideDriftOverrideModes = {
    "Off",
    "Forward",
    "Backward",
    "Left",
    "Right",
    "Forward-left",
    "Forward-right",
    "Backward-left",
    "Backward-right",
    "Custom angle",
};

constexpr std::array kRupeeSlideDriftDistanceModes = {
    "0 (stopped)",
    "0.0001 units / cycle",
    "0.0005 units / cycle",
    "0.001 units / cycle",
    "0.0025 units / cycle",
    "0.005 units / cycle",
    "0.01 units / cycle",
    "0.025 units / cycle",
    "0.05 units / cycle",
    "0.1 units / cycle",
    "0.25 units / cycle",
    "0.5 units / cycle",
    "1 unit / cycle",
};

constexpr std::array kRupeeSlideRupeeAttachmentModes = {
    "Vanilla position",
    "Link's left hand",
    "Link's right hand",
    "Above Link's head",
    "Fixed world position",
};

constexpr std::array kRupeeSlideRupeeModelModes = {
    "Original pickup color",
    "Green rupee",
    "Blue rupee",
    "Yellow rupee",
    "Red rupee",
    "Purple rupee",
    "Orange rupee",
    "Silver rupee",
};

constexpr std::array kRupeeSlidePickupAnimationModes = {
    "Vanilla rupee hold",
    "Idle",
    "Attention left",
    "Attention right",
    "Alternate get-item hold",
    "6-7 gesture",
    "Alternate idle",
    "Tired stance",
    "Crouch",
    "Guard left",
    "Guard right",
    "Small guard",
    "Tired guard",
    "Defensive crouch",
    "Push/pull ready",
    "Crawl",
    "Service wait",
    "Carry pose",
    "Talk",
    "Holdout",
    "Sit",
    "Walk",
    "Run",
    "Step turn",
    "Front roll",
    "Backflip",
    "Jump",
    "Jump land",
    "Shield attack",
    "Guard break",
    "Push",
    "Pull",
    "Throw",
    "Heavy throw",
    "Large pickup",
    "Boomerang catch",
    "Slide forward",
    "Slide backward",
    "Get-item start",
    "Turn back",
    "Pick up",
    "Roll jump",
    "Wind idle",
    "Bottle drink",
    "Bottle pour",
    "Grass whistle",
    "Hawk wait",
    "Goat stroke",
    "Fall",
    "Heavy boots",
    "Sumo stance",
    "Sumo win",
    "Sumo shiko",
    "Ball and chain idle",
    "Dominion Rod swing",
    "Alternate wait",
    "Electric stun",
    "Key catch",
    "Insect wait",
    "Trade-item wait",
    "Demo stance",
    "Dive",
    "Surprised",
    "Look down",
    "Swim idle",
    "Side jump left",
    "Side jump right",
    "Back jump",
    "Roll crash",
    "Crouch start",
    "Jump start",
    "Crawl start",
    "Light push",
    "Light pull",
    "Side roll left",
    "Side roll right",
    "Bottle open",
    "Lantern swing",
    "Grass whistle start",
    "Hawk catch",
    "Entrance",
    "Appearance",
};

enum class HotkeyAction {
    ToggleImGuiMenu,
    ToggleThirtyFps,
    TurboSpeed,
    ToggleFullscreen,
    HideShowImGuiMenu,
    ProcessManagement,
    DebugOverlay,
    HeapViewer,
    PlayerInfo,
    SaveEditor,
    StateShare,
    DebugCamera,
    CaptureCameraKeyframe,
    AudioDebug,
    UseTexturePack,
    GyroAim,
    ShowInputViewer,
    MoveLink,
    CycleBloomMode,
    ToggleDiscLoadingDelay,
};

struct HotkeyEntry {
    HotkeyAction action;
    const char* label;
    const char* helpText;
};

constexpr std::array kHotkeyEntries = {
    HotkeyEntry{HotkeyAction::ToggleImGuiMenu, "Toggle ImGui Menu", "Show or hide the ImGui menu bar."},
    HotkeyEntry{HotkeyAction::ToggleThirtyFps, "Toggle 30 FPS Cap", "Force 30 FPS mode until toggled again."},
    HotkeyEntry{HotkeyAction::TurboSpeed, "Turbo Speed Key", "Hold to use turbo frame pacing."},
    HotkeyEntry{HotkeyAction::ToggleFullscreen, "Toggle Fullscreen", "Switch between windowed and fullscreen."},
    HotkeyEntry{HotkeyAction::HideShowImGuiMenu, "Hide/Show ImGui Menu", "Alternate shortcut for showing or hiding the ImGui menu bar."},
    HotkeyEntry{HotkeyAction::ProcessManagement, "Process Management", "Show process and task information."},
    HotkeyEntry{HotkeyAction::DebugOverlay, "Debug Overlay", "Show frame, backend, and renderer statistics."},
    HotkeyEntry{HotkeyAction::HeapViewer, "Heap Viewer", "Show memory heap information."},
    HotkeyEntry{HotkeyAction::PlayerInfo, "Player Info", "Show Link and Epona position, angle, and speed."},
    HotkeyEntry{HotkeyAction::SaveEditor, "Save Editor", "Open the save editor."},
    HotkeyEntry{HotkeyAction::StateShare, "State Share", "Open the state share window."},
    HotkeyEntry{HotkeyAction::DebugCamera, "Debug Camera", "Show the developer camera tools."},
    HotkeyEntry{HotkeyAction::CaptureCameraKeyframe, "Capture Camera Keyframe", "Capture the current Fly Mode camera transform."},
    HotkeyEntry{HotkeyAction::AudioDebug, "Audio Debug", "Open the audio debug window."},
    HotkeyEntry{HotkeyAction::UseTexturePack, "Use Texture Pack", "Enable or disable texture replacements."},
    HotkeyEntry{HotkeyAction::GyroAim, "Gyro Aim", "Enable or disable gyro aiming for supported actions."},
    HotkeyEntry{HotkeyAction::ShowInputViewer, "Show Input Viewer", "Show or hide the controller input overlay."},
    HotkeyEntry{HotkeyAction::MoveLink, "Move Link", "Allow or block the Move Link activation combo."},
    HotkeyEntry{HotkeyAction::CycleBloomMode, "Cycle Bloom Mode", "Cycle through Off, Classic, Dusklight, and Legacy bloom modes."},
    HotkeyEntry{HotkeyAction::ToggleDiscLoadingDelay, "Toggle Disc Loading Delay", "Toggle the disc loading delay master switch."},
};

UserSettings::HotkeyBinding& hotkey_binding(HotkeyAction action) {
    auto& hotkeys = getSettings().hotkeys;
    switch (action) {
    case HotkeyAction::ToggleImGuiMenu: return hotkeys.toggleImGuiMenu;
    case HotkeyAction::ToggleThirtyFps: return hotkeys.toggleThirtyFps;
    case HotkeyAction::TurboSpeed: return hotkeys.turboSpeed;
    case HotkeyAction::ToggleFullscreen: return hotkeys.toggleFullscreen;
    case HotkeyAction::HideShowImGuiMenu: return hotkeys.hideShowImGuiMenu;
    case HotkeyAction::ProcessManagement: return hotkeys.processManagement;
    case HotkeyAction::DebugOverlay: return hotkeys.debugOverlay;
    case HotkeyAction::HeapViewer: return hotkeys.heapViewer;
    case HotkeyAction::PlayerInfo: return hotkeys.playerInfo;
    case HotkeyAction::SaveEditor: return hotkeys.saveEditor;
    case HotkeyAction::StateShare: return hotkeys.stateShare;
    case HotkeyAction::DebugCamera: return hotkeys.debugCamera;
    case HotkeyAction::CaptureCameraKeyframe: return hotkeys.captureCameraKeyframe;
    case HotkeyAction::AudioDebug: return hotkeys.audioDebug;
    case HotkeyAction::UseTexturePack: return hotkeys.useTexturePack;
    case HotkeyAction::GyroAim: return hotkeys.gyroAim;
    case HotkeyAction::ShowInputViewer: return hotkeys.showInputViewer;
    case HotkeyAction::MoveLink: return hotkeys.moveLink;
    case HotkeyAction::CycleBloomMode: return hotkeys.cycleBloomMode;
    case HotkeyAction::ToggleDiscLoadingDelay: return hotkeys.toggleDiscLoadingDelay;
    }
    return hotkeys.toggleImGuiMenu;
}

int current_hotkey_modifiers() {
    int keyCount = 0;
    const bool* keys = SDL_GetKeyboardState(&keyCount);
    int modifiers = HOTKEY_MOD_NONE;
    if (keys == nullptr) return modifiers;
    if ((SDL_SCANCODE_LCTRL < keyCount && keys[SDL_SCANCODE_LCTRL]) ||
        (SDL_SCANCODE_RCTRL < keyCount && keys[SDL_SCANCODE_RCTRL])) modifiers |= HOTKEY_MOD_CTRL;
    if ((SDL_SCANCODE_LSHIFT < keyCount && keys[SDL_SCANCODE_LSHIFT]) ||
        (SDL_SCANCODE_RSHIFT < keyCount && keys[SDL_SCANCODE_RSHIFT])) modifiers |= HOTKEY_MOD_SHIFT;
    if ((SDL_SCANCODE_LALT < keyCount && keys[SDL_SCANCODE_LALT]) ||
        (SDL_SCANCODE_RALT < keyCount && keys[SDL_SCANCODE_RALT])) modifiers |= HOTKEY_MOD_ALT;
    return modifiers;
}

bool is_modifier_scancode(int scancode) {
    return scancode == SDL_SCANCODE_LCTRL || scancode == SDL_SCANCODE_RCTRL ||
           scancode == SDL_SCANCODE_LSHIFT || scancode == SDL_SCANCODE_RSHIFT ||
           scancode == SDL_SCANCODE_LALT || scancode == SDL_SCANCODE_RALT;
}

bool hotkey_input_neutral() {
    int keyCount = 0;
    const bool* keys = SDL_GetKeyboardState(&keyCount);
    if (keys != nullptr) {
        for (int i = 0; i < keyCount; ++i) if (keys[i]) return false;
    }
    for (int port = PAD_CHAN0; port < PAD_CHANMAX; ++port) {
        if (PADGetNativeButtonPressed(port) != -1) return false;
    }
    return true;
}

int keyboard_key_pressed() {
    int keyCount = 0;
    const bool* keys = SDL_GetKeyboardState(&keyCount);
    if (keys == nullptr) return SDL_SCANCODE_UNKNOWN;
    for (int i = 1; i < keyCount; ++i) if (keys[i] && !is_modifier_scancode(i)) return i;
    return SDL_SCANCODE_UNKNOWN;
}

int controller_button_pressed() {
    for (int port = PAD_CHAN0; port < PAD_CHANMAX; ++port) {
        const int button = PADGetNativeButtonPressed(port);
        if (button != -1) return button;
    }
    return static_cast<int>(PAD_NATIVE_BUTTON_INVALID);
}

void clear_hotkey_binding(UserSettings::HotkeyBinding& binding) {
    binding.key.setValue(SDL_SCANCODE_UNKNOWN);
    binding.modifiers.setValue(HOTKEY_MOD_NONE);
    binding.controllerButton.setValue(PAD_NATIVE_BUTTON_INVALID);
}

Rml::String hotkey_binding_name(const UserSettings::HotkeyBinding& binding) {
    const int scancode = binding.key.getValue();
    const int controllerButton = binding.controllerButton.getValue();
    if (scancode == SDL_SCANCODE_UNKNOWN &&
        static_cast<u32>(controllerButton) == PAD_NATIVE_BUTTON_INVALID) return "Unbound";
    Rml::String out;
    if (scancode != SDL_SCANCODE_UNKNOWN) {
        const int modifiers = binding.modifiers.getValue();
        if (modifiers & HOTKEY_MOD_CTRL) out += "Ctrl+";
        if (modifiers & HOTKEY_MOD_SHIFT) out += "Shift+";
        if (modifiers & HOTKEY_MOD_ALT) out += "Alt+";
        const char* name = scancode >= 0 && scancode < SDL_SCANCODE_COUNT
                               ? SDL_GetScancodeName(static_cast<SDL_Scancode>(scancode))
                               : nullptr;
        out += name != nullptr && name[0] != '\0' ? name : "Unknown";
    }
    if (static_cast<u32>(controllerButton) != PAD_NATIVE_BUTTON_INVALID) {
        if (!out.empty()) out += " / ";
        out += native_button_name(nullptr, static_cast<u32>(controllerButton));
    }
    return out;
}

class HotkeyConfigWindow : public Window {
public:
    HotkeyConfigWindow() {
        add_tab("Configure Hotkeys", [this](Rml::Element* content) {
            auto& leftPane = add_child<Pane>(content, Pane::Type::Controlled);
            auto& rightPane = add_child<Pane>(content, Pane::Type::Uncontrolled);
            leftPane.add_section("Hotkeys");
            for (const auto& entry : kHotkeyEntries) {
                auto& button = leftPane.add_select_button({
                    .key = entry.label,
                    .getValue = [this, action = entry.action] {
                        return mPendingHotkey == action ? Rml::String{"Press key..."}
                                                        : hotkey_binding_name(hotkey_binding(action));
                    },
                    .isDisabled = [action = entry.action] {
                        return action == HotkeyAction::ToggleDiscLoadingDelay &&
                               dusk::speedrun::isActive();
                    },
                    .isModified = [action = entry.action] {
                        const auto& binding = hotkey_binding(action);
                        return binding.key.getValue() != binding.key.getDefaultValue() ||
                               binding.modifiers.getValue() != binding.modifiers.getDefaultValue() ||
                               binding.controllerButton.getValue() !=
                                   binding.controllerButton.getDefaultValue();
                    },
                });
                button.on_pressed([this, action = entry.action] {
                    mPendingHotkey = action;
                    mSuppressCaptureUntilNeutral = true;
                });
                leftPane.register_control(button, rightPane,
                    [helpText = entry.helpText](Pane& pane) {
                        pane.add_text(helpText);
                        pane.add_rml("<br/>Press A/Enter to bind a key or controller button. "
                                     "Press Escape while binding to clear it.");
                    });
            }
        });
    }

    void update() override {
        if (mPendingHotkey.has_value()) {
            if (mSuppressCaptureUntilNeutral) {
                if (hotkey_input_neutral()) mSuppressCaptureUntilNeutral = false;
            } else {
                int keyCount = 0;
                const bool* keys = SDL_GetKeyboardState(&keyCount);
                auto& binding = hotkey_binding(*mPendingHotkey);
                if (keys != nullptr && SDL_SCANCODE_ESCAPE < keyCount &&
                    keys[SDL_SCANCODE_ESCAPE]) {
                    clear_hotkey_binding(binding);
                    config::save();
                    mPendingHotkey.reset();
                } else if (const int button = controller_button_pressed();
                           static_cast<u32>(button) != PAD_NATIVE_BUTTON_INVALID) {
                    binding.key.setValue(SDL_SCANCODE_UNKNOWN);
                    binding.modifiers.setValue(HOTKEY_MOD_NONE);
                    binding.controllerButton.setValue(button);
                    config::save();
                    mPendingHotkey.reset();
                } else if (const int scancode = keyboard_key_pressed();
                           scancode != SDL_SCANCODE_UNKNOWN) {
                    binding.key.setValue(scancode);
                    binding.modifiers.setValue(current_hotkey_modifiers());
                    binding.controllerButton.setValue(PAD_NATIVE_BUTTON_INVALID);
                    config::save();
                    mPendingHotkey.reset();
                }
            }
        }
        Window::update();
    }

private:
    std::optional<HotkeyAction> mPendingHotkey;
    bool mSuppressCaptureUntilNeutral = false;
};

constexpr std::array kMenuScalingModeLabels = {
    "GameCube",
    "Wii",
    "Dusklight",
};

constexpr std::array kAlwaysGreatspinModes = {
    "Off",
    "After Learning Skill",
    "Always",
};

constexpr std::array kMagicArmorModes = {
    "Normal",
    "On Damage",
    "Double Defense",
    "Invincible",
    "Cosmetic",
};

constexpr std::array kFrameRateLimitValues = {30, 60, 120, 240, 360, 480, 0};
constexpr std::array kFrameRateLimitNames = {
    "30 FPS", "60 FPS", "120 FPS", "240 FPS", "360 FPS", "480 FPS", "Unlocked"};

constexpr std::array kAspectRatioModeNames = {"Off", "4:3", "3:2", "16:9", "21:9"};

constexpr std::array kDiscLoadingDelayModes = {"Off", "On", "Timed"};

void apply_aspect_ratio_settings() {
    switch (getSettings().video.forcedAspectRatio.getValue()) {
    case AspectRatioMode::Ratio16x9:
        AuroraSetViewportPolicy(AURORA_VIEWPORT_STRETCH);
        VILockAspectRatio(16, 9);
        break;
    case AspectRatioMode::Ratio21x9:
        AuroraSetViewportPolicy(AURORA_VIEWPORT_STRETCH);
        VILockAspectRatio(43, 18);
        break;
    case AspectRatioMode::Ratio3x2:
        AuroraSetViewportPolicy(AURORA_VIEWPORT_STRETCH);
        VILockAspectRatio(3, 2);
        break;
    case AspectRatioMode::Off:
    default:
        VIUnlockAspectRatio();
        AuroraSetViewportPolicy(getSettings().video.lockAspectRatio.getValue()
                                    ? AURORA_VIEWPORT_FIT
                                    : AURORA_VIEWPORT_STRETCH);
        break;
    }
}

int aspect_ratio_mode_index() {
    switch (getSettings().video.forcedAspectRatio.getValue()) {
    case AspectRatioMode::Ratio3x2:
        return 2;
    case AspectRatioMode::Ratio16x9:
        return 3;
    case AspectRatioMode::Ratio21x9:
        return 4;
    default:
        return getSettings().video.lockAspectRatio.getValue() ? 1 : 0;
    }
}

void set_aspect_ratio_mode_index(int index) {
    index = std::clamp(index, 0, static_cast<int>(kAspectRatioModeNames.size()) - 1);
    getSettings().video.lockAspectRatio.setValue(index == 1);
    getSettings().video.forcedAspectRatio.setValue(
        index == 2 ? AspectRatioMode::Ratio3x2
                   : index == 3 ? AspectRatioMode::Ratio16x9
                                : index == 4 ? AspectRatioMode::Ratio21x9
                                             : AspectRatioMode::Off);
    apply_aspect_ratio_settings();
    config::save();
}

int frame_rate_limit_index() {
    if (getSettings().game.enableFrameInterpolation.getValue() == FrameInterpMode::Off) {
        return 0;
    }
    const int limit = getSettings().game.frameRateLimit.getValue();
    for (int i = 1; i < static_cast<int>(kFrameRateLimitValues.size()); ++i) {
        if (kFrameRateLimitValues[i] == limit) {
            return i;
        }
    }
    return static_cast<int>(kFrameRateLimitValues.size()) - 1;
}

void set_frame_rate_limit_index(int index) {
    index = std::clamp(index, 0, static_cast<int>(kFrameRateLimitValues.size()) - 1);
    getSettings().game.enableFrameInterpolation.setValue(
        index == 0 ? FrameInterpMode::Off
                   : kFrameRateLimitValues[index] == 0 ? FrameInterpMode::Unlimited
                                                       : FrameInterpMode::Capped);
    getSettings().game.frameRateLimit.setValue(index == 0 ? 0 : kFrameRateLimitValues[index]);
    if (index > 0 && kFrameRateLimitValues[index] > 0) {
        getSettings().video.maxFrameRate.setValue(kFrameRateLimitValues[index]);
    }
    presentation::update_frame_rate_preference();
    config::save();
}

bool try_parse_backend(std::string_view backend, AuroraBackend& outBackend) {
    if (backend == "auto") {
        outBackend = BACKEND_AUTO;
        return true;
    }
    if (backend == "d3d11") {
        outBackend = BACKEND_D3D11;
        return true;
    }
    if (backend == "d3d12") {
        outBackend = BACKEND_D3D12;
        return true;
    }
    if (backend == "metal") {
        outBackend = BACKEND_METAL;
        return true;
    }
    if (backend == "vulkan") {
        outBackend = BACKEND_VULKAN;
        return true;
    }
    if (backend == "opengl") {
        outBackend = BACKEND_OPENGL;
        return true;
    }
    if (backend == "opengles") {
        outBackend = BACKEND_OPENGLES;
        return true;
    }
    if (backend == "webgpu") {
        outBackend = BACKEND_WEBGPU;
        return true;
    }
    if (backend == "null") {
        outBackend = BACKEND_NULL;
        return true;
    }

    return false;
}

std::string_view backend_name(AuroraBackend backend) {
    switch (backend) {
    default:
        return "Auto";
    case BACKEND_D3D12:
        return "D3D12";
    case BACKEND_D3D11:
        return "D3D11";
    case BACKEND_METAL:
        return "Metal";
    case BACKEND_VULKAN:
        return "Vulkan";
    case BACKEND_OPENGL:
        return "OpenGL";
    case BACKEND_OPENGLES:
        return "OpenGL ES";
    case BACKEND_WEBGPU:
        return "WebGPU";
    case BACKEND_NULL:
        return "Null";
    }
}

std::string_view backend_id(AuroraBackend backend) {
    switch (backend) {
    default:
        return "auto";
    case BACKEND_D3D12:
        return "d3d12";
    case BACKEND_D3D11:
        return "d3d11";
    case BACKEND_METAL:
        return "metal";
    case BACKEND_VULKAN:
        return "vulkan";
    case BACKEND_OPENGL:
        return "opengl";
    case BACKEND_OPENGLES:
        return "opengles";
    case BACKEND_WEBGPU:
        return "webgpu";
    case BACKEND_NULL:
        return "null";
    }
}

std::vector<AuroraBackend> available_backends() {
    std::vector<AuroraBackend> backends;
    backends.emplace_back(BACKEND_AUTO);
    size_t backendCount = 0;
    const AuroraBackend* raw = aurora_get_available_backends(&backendCount);
    for (size_t i = 0; i < backendCount; ++i) {
        // Do not expose NULL
        if (raw[i] != BACKEND_NULL) {
            backends.emplace_back(raw[i]);
        }
    }
    return backends;
}

AuroraBackend configured_backend() {
    AuroraBackend configuredBackend = BACKEND_AUTO;
    const auto configuredId = getSettings().backend.graphicsBackend.getValue();
    if (!try_parse_backend(configuredId, configuredBackend)) {
        configuredBackend = BACKEND_AUTO;
    }
    return configuredBackend;
}

bool is_graphics_backend_restart_pending() {
    return getSettings().backend.graphicsBackend.getValue() !=
           prelaunch_state().initialGraphicsBackend;
}

Rml::String graphics_backend_display_name() {
    if (is_graphics_backend_restart_pending()) {
        return Rml::String{backend_name(configured_backend())};
    }
    return Rml::String{backend_name(aurora_get_backend())};
}

Rml::String configured_data_path_display_name() {
    const auto path = data::abbreviated_path_string(data::configured_data_path());
    if (path.empty()) {
        return "(none)";
    }

    auto display = borealis::io::display_name(path);
    if (display.empty()) {
        return path;
    }
    return display;
}

class DataFolderPathText : public Component {
public:
    explicit DataFolderPathText(Rml::Element* parent)
        : Component(append(parent, "data-folder-path")) {
        append_text_element(mRoot, "small", "Current data folder:");
        mPath = append(mRoot, "file-path");
    }

    void update() override {
        const Rml::String path = data::abbreviated_path_string(data::configured_data_path());
        if (path != mCurrentPath) {
            set_text_content(mPath, path);
            mCurrentPath = path;
        }
        Component::update();
    }

private:
    Rml::Element* mPath = nullptr;
    Rml::String mCurrentPath;
};

void show_data_folder_error_modal(std::string_view message) {
    auto dismiss = [](Modal& modal) {
        mDoAud_seStartMenu(kSoundWindowClose);
        modal.pop();
    };
    push_document(std::make_unique<Modal>(Modal::Props{
        .title = "Data Folder Not Changed",
        .bodyText = Rml::String{message},
        .actions =
            {
                ModalAction{
                    .label = "OK",
                    .onPressed = dismiss,
                },
            },
        .onDismiss = dismiss,
        .icon = "warning",
    }));
    if (auto* doc = top_document()) {
        doc->focus();
    }
}

void data_folder_dialog_callback(borealis::file_select::Result result) {
    if (result.status == borealis::file_select::Status::Canceled) {
        return;
    }
    if (result.status != borealis::file_select::Status::Selected || result.locations.empty()) {
        show_data_folder_error_modal("Dusklight could not open the folder picker.");
        return;
    }

    std::string dataPathError;
    if (data::set_custom_data_path(result.locations.front(), &dataPathError)) {
        mDoAud_seStartMenu(kSoundItemChange);
        return;
    }

    if (dataPathError.empty()) {
        dataPathError =
            fmt::format("{} could not use the selected folder as its data folder.", AppName);
    }
    show_data_folder_error_modal(dataPathError);
}

const Rml::String kInternalResolutionHelpText =
    "Configure the resolution used for rendering the game. Higher values are more demanding on "
    "your graphics hardware.";
const Rml::String kShadowResolutionHelpText =
    "Configure the shadow-map resolution. Higher values improve shadow quality but increase GPU "
    "and memory usage.";
const Rml::String kResamplerHelpText =
    "Configure the sampling method used when scaling the internal resolution for final presentation.";
const Rml::String kBloomHelpText =
    "Configure the post-processing bloom effect. Classic uses the original bloom pass; Dusklight uses "
    "a higher-quality bloom pass.";
const Rml::String kBloomBrightnessHelpText =
    "Configure bloom intensity. Higher values make bright areas glow more strongly.";
const Rml::String kDepthOfFieldHelpText =
    "Configure the post-processing depth-of-field effect. Classic uses the original depth-of-field pass;"
    " Dusklight uses a higher-quality depth-of-field pass.";
const Rml::String kUnlockFramerateHelpText =
    "<br/>Uses inter-frame interpolation to enable higher frame rates.<br/><br/>May introduce minor "
    "visual artifacts or animation glitches.";
const Rml::String kTextureReplacementHelpText =
    "Enable installed texture replacements.";

int float_setting_percent(ConfigVar<float>& var) {
    return static_cast<int>(var.getValue() * 100.0f + 0.5f);
}

bool gyro_enabled() {
    return getSettings().game.enableGyroAim || getSettings().game.enableGyroRollgoal;
}

Rml::String touch_targeting_label(TouchTargeting targeting) {
    const auto index = static_cast<size_t>(targeting);
    if (index >= kTouchTargetingLabels.size()) {
        return "Unknown";
    }
    return kTouchTargetingLabels[index];
}

struct FavoriteEntry {
    std::string id;
    Rml::String label;
    std::function<Rml::String()> value;
    std::function<void(Pane&)> details;
    std::function<bool()> isDisabled;
    std::function<void()> activate;
};

class FavoritesPane;
FavoritesPane* sFavoritesPane = nullptr;
SettingsWindow* sActiveSettingsWindow = nullptr;
std::vector<FavoriteEntry> sFavoriteEntries;

FavoriteEntry* find_favorite_entry(std::string_view id) {
    const auto it = std::find_if(sFavoriteEntries.begin(), sFavoriteEntries.end(),
        [id](const FavoriteEntry& entry) { return entry.id == id; });
    return it == sFavoriteEntries.end() ? nullptr : &*it;
}

std::vector<std::string> favorite_ids() {
    const std::string& serialized = getSettings().ui.settingsFavorites.getValue();
    std::vector<std::string> ids;
    size_t start = 0;
    while (start <= serialized.size()) {
        const size_t end = serialized.find('\n', start);
        const std::string id = serialized.substr(
            start, end == std::string::npos ? std::string::npos : end - start);
        if (!id.empty() && std::find(ids.begin(), ids.end(), id) == ids.end()) {
            ids.emplace_back(id);
        }
        if (end == std::string::npos) break;
        start = end + 1;
    }
    return ids;
}

void mark_favorites_dirty();

void set_favorite(std::string id, bool favorite) {
    auto ids = favorite_ids();
    std::erase(ids, id);
    if (favorite) ids.emplace_back(std::move(id));
    std::string serialized;
    for (const auto& value : ids) {
        if (!serialized.empty()) serialized += '\n';
        serialized += value;
    }
    getSettings().ui.settingsFavorites.setValue(std::move(serialized));
    config::save();
    mark_favorites_dirty();
}

bool is_favorite(std::string_view id) {
    const auto ids = favorite_ids();
    return std::find(ids.begin(), ids.end(), id) != ids.end();
}

void register_favorite(FavoriteEntry entry, config::ConfigVarBase& var) {
    entry.id = var.getName();
    if (find_favorite_entry(entry.id) == nullptr) {
        sFavoriteEntries.emplace_back(std::move(entry));
    }
}

template <typename T>
T& add_favorite_star(T& component, std::string id) {
    auto* root = component.root();
    root->SetClass("has-favorite-star", true);
    if (root->GetTagName() == "button") {
        const Rml::String labelRml = root->GetInnerRML();
        root->SetInnerRML("");
        auto* label = append(root, "favorite-label");
        label->SetInnerRML(labelRml);
    }
    auto* star = append(root, "favorite-star");
    const auto refreshStar = [star, id] {
        const bool favorite = is_favorite(id);
        star->SetInnerRML(favorite ? "&#xe838;" : "&#xe83a;");
        star->SetClass("selected", favorite);
    };
    refreshStar();
    const auto toggle = [id = std::move(id), refreshStar] {
        set_favorite(id, !is_favorite(id));
        refreshStar();
    };
    auto& base = static_cast<Component&>(component);
    base.listen(star, Rml::EventId::Click,
        [toggle](Rml::Event& event) {
            toggle();
            event.StopImmediatePropagation();
        }, true);
    base.listen(root, "favoritetoggle",
        [toggle](Rml::Event& event) {
            toggle();
            event.StopImmediatePropagation();
        }, true);
    return component;
}

class FavoritesPane final : public Pane {
public:
    explicit FavoritesPane(Rml::Element* parent) : Pane(parent, Type::Controlled) {
        mDetails = std::make_unique<Pane>(parent, Type::Uncontrolled);
        sFavoritesPane = this;
    }

    ~FavoritesPane() override {
        if (sFavoritesPane == this) sFavoritesPane = nullptr;
    }

    void refresh() { mDirty = true; }

    void update() override {
        if (mDirty) {
            clear();
            mDetails->clear();
            while (root()->GetNumChildren() != 0) root()->RemoveChild(root()->GetFirstChild());
            add_section("Favorites");
            bool any = false;
            for (const auto& id : favorite_ids()) {
                auto* entry = find_favorite_entry(id);
                if (entry == nullptr) continue;
                any = true;
                auto& button = add_select_button({
                    .key = entry->label,
                    .getValue = [id] {
                        auto* favorite = find_favorite_entry(id);
                        return favorite != nullptr && favorite->value ? favorite->value()
                                                                        : Rml::String{};
                    },
                    .isDisabled = [id] {
                        auto* favorite = find_favorite_entry(id);
                        return favorite != nullptr && favorite->isDisabled &&
                               favorite->isDisabled();
                    },
                    .submit = false,
                });
                button.on_nav_command([id](Rml::Event&, NavCommand cmd) {
                    if (cmd != NavCommand::Confirm) return false;
                    auto* favorite = find_favorite_entry(id);
                    if (favorite != nullptr && favorite->activate &&
                        !(favorite->isDisabled && favorite->isDisabled())) {
                        favorite->activate();
                    }
                    return true;
                });
                register_control(button, *mDetails, [id](Pane& pane) {
                    auto* favorite = find_favorite_entry(id);
                    if (favorite != nullptr && favorite->details) favorite->details(pane);
                });
            }
            if (!any) add_text("Select the star on a setting to add it here.");
            mDirty = false;
        }
        Pane::update();
    }

private:
    std::unique_ptr<Pane> mDetails;
    bool mDirty = true;
};

void mark_favorites_dirty() {
    if (sFavoritesPane != nullptr) sFavoritesPane->refresh();
}

struct ConfigBoolProps {
    Rml::String key;
    Rml::String icon;
    Rml::String helpText;
    std::function<void(bool)> onChange;
    std::function<bool()> isDisabled;
};

SelectButton& config_bool_select(
    Pane& leftPane, Pane& rightPane, ConfigVar<bool>& var, ConfigBoolProps props) {
    const std::string favoriteId = var.getName();
    auto onChange = std::make_shared<std::function<void(bool)>>(std::move(props.onChange));
    auto isDisabled = std::make_shared<std::function<bool()>>(std::move(props.isDisabled));
    register_favorite({
        .label = props.key,
        .value = [&var] { return var.getValue() ? Rml::String{"On"} : Rml::String{"Off"}; },
        .details = [helpText = props.helpText](Pane& pane) { pane.add_rml(helpText); },
        .isDisabled = [isDisabled] { return *isDisabled && (*isDisabled)(); },
        .activate = [&var, onChange] {
            const bool value = !var.getValue();
            var.setValue(value);
            config::save();
            if (*onChange) (*onChange)(value);
        },
    }, var);
    auto& button = leftPane.add_child<BoolButton>(BoolButton::Props{
        .key = std::move(props.key),
        .icon = std::move(props.icon),
        .getValue = [&var] { return var.getValue(); },
        .setValue =
            [&var, onChange](bool value) {
                if (value == var.getValue()) {
                    return;
                }
                var.setValue(value);
                config::save();
                if (*onChange) (*onChange)(value);
            },
        .isDisabled = [isDisabled] { return *isDisabled && (*isDisabled)(); },
        .isModified = [&var] { return var.getValue() != var.getDefaultValue(); },
    });
    add_favorite_star(button, favoriteId);
    leftPane.register_control(
        button, rightPane, [helpText = std::move(props.helpText)](Pane& pane) {
            pane.clear();
            pane.add_rml(helpText);
        });
    return button;
}

void add_speedrun_disabled_option(Pane& leftPane, Pane& rightPane, ConfigVar<bool>& var,
    const Rml::String& key, const Rml::String& helpText) {
    config_bool_select(leftPane, rightPane, var, {
        .key = key,
        .helpText = helpText,
        .isDisabled = [] { return speedrun::isActive(); },
    });
}

SelectButton& config_percent_select(Pane& leftPane, Pane& rightPane, ConfigVar<float>& var,
    Rml::String key, Rml::String helpText, int min, int max, int step = 5,
    std::function<bool()> isDisabled = {}) {
    const std::string favoriteId = var.getName();
    const Rml::String favoriteLabel = key;
    auto disabled = std::make_shared<std::function<bool()>>(std::move(isDisabled));
    register_favorite({
        .label = favoriteLabel,
        .value = [&var] { return fmt::format("{}%", float_setting_percent(var)); },
        .details = [helpText](Pane& pane) { pane.add_rml(helpText); },
        .isDisabled = [disabled] { return *disabled && (*disabled)(); },
        .activate = [&var, min, max, step] {
            var.setValue(std::clamp(float_setting_percent(var) + step, min, max) / 100.0f);
            config::save();
        },
    }, var);
    auto& button = leftPane.add_child<NumberButton>(NumberButton::Props{
        .key = std::move(key),
        .getValue = [&var] { return float_setting_percent(var); },
        .setValue =
            [&var, min, max](int value) {
                var.setValue(std::clamp(value, min, max) / 100.0f);
                config::save();
            },
        .isDisabled = [disabled] { return *disabled && (*disabled)(); },
        .isModified = [&var] { return var.getValue() != var.getDefaultValue(); },
        .min = min,
        .max = max,
        .step = step,
        .suffix = "%",
    });
    add_favorite_star(button, favoriteId);
    leftPane.register_control(button, rightPane, [helpText = std::move(helpText)](Pane& pane) {
        pane.clear();
        pane.add_rml(helpText);
    });
    return button;
}

SelectButton& config_int_select(Pane& leftPane, Pane& rightPane, ConfigVar<int>& var,
    Rml::String key, Rml::String helpText, int min, int max, int step = 5,
    std::function<bool()> isDisabled = {}, std::function<void(int)> onChange = {},
    std::string suffix = "") {
    const std::string favoriteId = var.getName();
    const Rml::String favoriteLabel = key;
    const std::string favoriteSuffix = suffix;
    auto disabled = std::make_shared<std::function<bool()>>(std::move(isDisabled));
    auto callback = std::make_shared<std::function<void(int)>>(std::move(onChange));
    register_favorite({
        .label = favoriteLabel,
        .value = [&var, favoriteSuffix] { return fmt::format("{}{}", var.getValue(), favoriteSuffix); },
        .details = [helpText](Pane& pane) { pane.add_text(helpText); },
        .isDisabled = [disabled] { return *disabled && (*disabled)(); },
        .activate = [&var, min, max, step, callback] {
            const int value = std::clamp(var.getValue() + step, min, max);
            var.setValue(value);
            config::save();
            if (*callback) (*callback)(value);
        },
    }, var);
    auto& button = leftPane.add_child<NumberButton>(NumberButton::Props{
        .key = std::move(key),
        .getValue = [&var] { return var.getValue(); },
        .setValue =
            [&var, min, max, callback](int value) {
                const int clampedValue = std::clamp(value, min, max);
                var.setValue(clampedValue);
                config::save();
                if (*callback) (*callback)(clampedValue);
            },
        .isDisabled = [disabled] { return *disabled && (*disabled)(); },
        .isModified = [&var] { return var.getValue() != var.getDefaultValue(); },
        .min = min,
        .max = max,
        .step = step,
        .suffix = suffix,
    });
    add_favorite_star(button, favoriteId);
    leftPane.register_control(button, rightPane, [helpText = std::move(helpText)](Pane& pane) {
        pane.clear();
        pane.add_text(helpText);
    });
    return button;
}

template <typename T, size_t N>
SelectButton& config_enum_select(Pane& leftPane, Pane& rightPane, ConfigVar<T>& var,
    Rml::String key, Rml::String helpText, const std::array<const char*, N>& labels,
    std::function<void(T)> onChange = {}, std::function<bool()> isDisabled = {}) {
    const std::string favoriteId = var.getName();
    const Rml::String favoriteLabel = key;
    auto callback = std::make_shared<std::function<void(T)>>(std::move(onChange));
    auto disabled = std::make_shared<std::function<bool()>>(std::move(isDisabled));
    register_favorite({
        .label = favoriteLabel,
        .value = [&var, &labels] {
            const int index = static_cast<int>(var.getValue());
            return Rml::String{index >= 0 && index < static_cast<int>(N) ? labels[index] : "Unknown"};
        },
        .details = [helpText](Pane& pane) { pane.add_text(helpText); },
        .isDisabled = [disabled] { return *disabled && (*disabled)(); },
        .activate = [&var, &labels, callback] {
            int index = static_cast<int>(var.getValue());
            index = index < 0 || index >= static_cast<int>(N) ? 0 : (index + 1) % static_cast<int>(N);
            var.setValue(static_cast<T>(index));
            config::save();
            if (*callback) (*callback)(static_cast<T>(index));
        },
    }, var);
    auto& button = leftPane.add_select_button({
        .key = std::move(key),
        .getValue = [&var, &labels] {
            const int index = static_cast<int>(var.getValue());
            return Rml::String{index >= 0 && index < static_cast<int>(N) ? labels[index]
                                                                            : "Unknown"};
        },
        .isDisabled = [disabled] { return *disabled && (*disabled)(); },
        .isModified = [&var] { return var.getValue() != var.getDefaultValue(); },
        .submit = true,
    });
    add_favorite_star(button, favoriteId);
    leftPane.register_control(button, rightPane,
        [&var, &labels, callback, helpText = std::move(helpText)](Pane& pane) {
            pane.clear();
            for (int i = 0; i < static_cast<int>(N); ++i) {
                pane.add_button({
                    .text = labels[i],
                    .isSelected = [&var, i] { return static_cast<int>(var.getValue()) == i; },
                }).on_pressed([&var, i, callback] {
                    mDoAud_seStartMenu(kSoundItemChange);
                    var.setValue(static_cast<T>(i));
                    config::save();
                    if (*callback) {
                        (*callback)(static_cast<T>(i));
                    }
                });
            }
            pane.add_text(helpText);
        });
    return button;
}

template <typename T>
void graphics_tuner_control(Window& window, Pane& leftPane, Pane& rightPane,
    ConfigVar<T>& var, const GraphicsTunerProps& props,
    std::function<bool()> isDisabled = {}) {
    const auto setting = GraphicsSetting::of(props.option);
    const std::string favoriteId = var.getName();
    auto disabled = std::make_shared<std::function<bool()>>(std::move(isDisabled));
    register_favorite({
        .label = props.title,
        .value = [setting] { return setting.text(); },
        .details = [helpText = props.helpText](Pane& pane) { pane.add_text(helpText); },
        .isDisabled = [disabled] { return *disabled && (*disabled)(); },
        .activate = [props, disabled] {
            if (sActiveSettingsWindow != nullptr && !(*disabled && (*disabled)())) {
                sActiveSettingsWindow->push(std::make_unique<GraphicsTuner>(props));
            }
        },
    }, var);
    auto& button = leftPane.add_select_button({
        .key = props.title,
        .getValue = [setting] { return setting.text(); },
        .isDisabled = [disabled] { return *disabled && (*disabled)(); },
        .isModified = [setting] { return setting.isModified(); },
        .submit = false,
    });
    add_favorite_star(button, favoriteId);
    leftPane.register_control(
        button
            .on_nav_command([&window, props](Rml::Event&, NavCommand cmd) {
                if (cmd == NavCommand::Confirm || cmd == NavCommand::Left ||
                    cmd == NavCommand::Right) {
                    window.push(std::make_unique<GraphicsTuner>(props));
                    return true;
                }
                return false;
            }),
        rightPane, [helpText = props.helpText](Pane& pane) {
            pane.clear();
            pane.add_text(helpText);
        });
}

void rupee_slide_animation_tuner_control(Window& window, Pane& leftPane, Pane& rightPane) {
    auto& var = getSettings().game.rupeeSlidePickupAnimation;
    auto& button = leftPane.add_select_button({
        .key = "Pickup Slide Animation",
        .getValue = [&var] {
            const int index = static_cast<int>(var.getValue());
            return Rml::String{index >= 0 &&
                                       index < static_cast<int>(kRupeeSlidePickupAnimationModes.size())
                                   ? kRupeeSlidePickupAnimationModes[index]
                                   : "Unknown"};
        },
        .isModified = [&var] { return var.getValue() != var.getDefaultValue(); },
        .submit = false,
    });
    leftPane.register_control(
        button.on_nav_command([&window](Rml::Event&, NavCommand cmd) {
            if (cmd == NavCommand::Confirm || cmd == NavCommand::Left ||
                cmd == NavCommand::Right)
            {
                window.push(std::make_unique<RupeeSlideAnimationTuner>());
                return true;
            }
            return false;
        }),
        rightPane, [](Pane& pane) {
            pane.clear();
            pane.add_text("Changes Link's holding pose during the pickup slide only. Vanilla "
                          "preserves the original rupee-holding animation.");
        });
}

Rml::String rupee_slide_rupee_value(RupeeSlideRupeeOption option) {
    switch (option) {
    case RupeeSlideRupeeOption::Model: {
        const auto value = getSettings().game.rupeeSlideRupeeModel.getValue();
        return kRupeeSlideRupeeModelModes[static_cast<int>(value)];
    }
    case RupeeSlideRupeeOption::Attachment: {
        const auto value = getSettings().game.rupeeSlideRupeeAttachment.getValue();
        return kRupeeSlideRupeeAttachmentModes[static_cast<int>(value)];
    }
    case RupeeSlideRupeeOption::OffsetX:
        return fmt::format("{} units", getSettings().game.rupeeSlideRupeeOffsetX.getValue());
    case RupeeSlideRupeeOption::OffsetY:
        return fmt::format("{} units", getSettings().game.rupeeSlideRupeeOffsetY.getValue());
    case RupeeSlideRupeeOption::OffsetZ:
        return fmt::format("{} units", getSettings().game.rupeeSlideRupeeOffsetZ.getValue());
    case RupeeSlideRupeeOption::RotationX:
        return fmt::format("{}°", getSettings().game.rupeeSlideRupeeRotationX.getValue());
    case RupeeSlideRupeeOption::RotationY:
        return fmt::format("{}°", getSettings().game.rupeeSlideRupeeRotationY.getValue());
    case RupeeSlideRupeeOption::RotationZ:
        return fmt::format("{}°", getSettings().game.rupeeSlideRupeeRotationZ.getValue());
    case RupeeSlideRupeeOption::Scale:
        return fmt::format("{}%", getSettings().game.rupeeSlideRupeeScale.getValue());
    case RupeeSlideRupeeOption::DuplicateModel: {
        const auto value = getSettings().game.rupeeSlideRupeeDuplicateModel.getValue();
        return kRupeeSlideRupeeModelModes[static_cast<int>(value)];
    }
    case RupeeSlideRupeeOption::DuplicateAttachment: {
        const auto value = getSettings().game.rupeeSlideRupeeDuplicateAttachment.getValue();
        return kRupeeSlideRupeeAttachmentModes[static_cast<int>(value)];
    }
    case RupeeSlideRupeeOption::DuplicateOffsetX:
        return fmt::format("{} units", getSettings().game.rupeeSlideRupeeDuplicateOffsetX.getValue());
    case RupeeSlideRupeeOption::DuplicateOffsetY:
        return fmt::format("{} units", getSettings().game.rupeeSlideRupeeDuplicateOffsetY.getValue());
    case RupeeSlideRupeeOption::DuplicateOffsetZ:
        return fmt::format("{} units", getSettings().game.rupeeSlideRupeeDuplicateOffsetZ.getValue());
    default:
        return "Unknown";
    }
}

template <typename T>
void rupee_slide_rupee_tuner_control(Document& window, Pane& leftPane, Pane& rightPane,
    ConfigVar<T>& var, RupeeSlideRupeeOption option, const char* key, const char* helpText,
    bool duplicateOffset = false) {
    auto disabled = [duplicateOffset] {
        return speedrun::isActive() || (duplicateOffset
                   ? !getSettings().game.rupeeSlideRupeeDuplicateEnabled.getValue()
                   : !getSettings().game.rupeeSlideRupeeTransformEnabled.getValue());
    };
    auto& button = leftPane.add_select_button({
        .key = key,
        .getValue = [option] { return rupee_slide_rupee_value(option); },
        .isDisabled = disabled,
        .isModified = [&var] { return var.getValue() != var.getDefaultValue(); },
        .submit = false,
    });
    button.root()->SetClass("compact", true);
    leftPane.register_control(
        button.on_nav_command([&window, option, disabled](Rml::Event&, NavCommand cmd) {
            if ((cmd == NavCommand::Confirm || cmd == NavCommand::Left ||
                    cmd == NavCommand::Right) &&
                !disabled()) {
                window.push(std::make_unique<RupeeSlideRupeeTuner>(option));
                return true;
            }
            return false;
        }),
        rightPane, [helpText](Pane& pane) {
            pane.clear();
            pane.add_text(helpText);
        });
}

const Rml::String kRupeeSlideRupeeSettingsDocumentSource = R"RML(
<rml>
<head>
    <link type="text/rcss" href="res/rml/theme.rcss" />
    <link type="text/rcss" href="res/rml/tuner.rcss" />
</head>
<body>
    <tuner-root id="root">
        <graphics-tuner>
            <tuner-header>
                <tuner-title id="title" />
            </tuner-header>
            <tuner-settings-list id="settings-list">
                <pane id="controls" />
            </tuner-settings-list>
            <tuner-description id="description">
                <pane id="details" />
            </tuner-description>
            <tuner-divider />
            <tuner-footer id="footer" />
        </graphics-tuner>
    </tuner-root>
</body>
</rml>
)RML";

class RupeeSlideRupeeSettingsWindow final : public Document {
public:
    enum class Group {
        Original,
        Duplicate,
    };

    explicit RupeeSlideRupeeSettingsWindow(Group group)
        : Document(kRupeeSlideRupeeSettingsDocumentSource, false,
              DocumentScope::RupeeSlideRupeeSettings),
          mGroup(group) {
        if (mDocument == nullptr) {
            return;
        }

        mRoot = mDocument->GetElementById("root");
        if (auto* title = mDocument->GetElementById("title")) {
            append_text(title, group == Group::Original ? "Pickup Rupee Settings"
                                                          : "Duplicate Rupee Settings");
        }

        if (auto* controls = mDocument->GetElementById("controls")) {
            mControls = &add_component<Pane>(controls, Pane::Type::Controlled);
        }
        if (auto* details = mDocument->GetElementById("details")) {
            mDetails = &add_component<Pane>(details, Pane::Type::Uncontrolled);
        }
        if (mControls != nullptr && mDetails != nullptr) {
            build_controls();
        }

        if (auto* footer = mDocument->GetElementById("footer")) {
            auto& returnButton = add_component<Button>(footer, "\xE2\x86\x90 Return",
                                           "footer-button")
                                     .on_pressed([this] { pop(); });
            returnButton.root()->SetClass("return", true);
            auto& resetButton =
                add_component<Button>(footer, "Reset to default", "footer-button")
                    .on_pressed([this] { reset_group(); });
            resetButton.root()->SetClass("reset", true);
        }

        listen(mRoot, Rml::EventId::Transitionend, [this](Rml::Event& event) {
            if (event.GetTargetElement() == mRoot && !mRoot->HasAttribute("open") &&
                Document::visible()) {
                Document::hide(mPendingClose);
            }
        });
    }

    void show() override {
        Document::show();
        if (mRoot != nullptr) {
            mRoot->SetAttribute("open", "");
        }
        mDoAud_seStartMenu(kSoundWindowOpen);
    }

    void hide(bool close) override {
        config::save();
        if (mRoot != nullptr) {
            mRoot->RemoveAttribute("open");
        }
        if (close) {
            mPendingClose = true;
            mDoAud_seStartMenu(kSoundWindowClose);
        }
    }

    void update() override {
        for (const auto& component : mComponents) {
            component->update();
        }
        Document::update();
    }

    bool focus() override {
        return mControls != nullptr && mControls->focus();
    }

    bool visible() const override {
        return mRoot != nullptr && mRoot->HasAttribute("open");
    }

protected:
    bool handle_nav_command(Rml::Event& event, NavCommand cmd) override {
        if (cmd == NavCommand::Cancel) {
            pop();
            return true;
        }
        return Document::handle_nav_command(event, cmd);
    }

private:
    template <typename T, typename... Args>
    requires std::is_base_of_v<Component, T> T& add_component(Args&&... args) {
        auto child = std::make_unique<T>(std::forward<Args>(args)...);
        T& ref = *child;
        mComponents.emplace_back(std::move(child));
        return ref;
    }

    void build_controls() {
        if (mGroup == Group::Original) {
            rupee_slide_rupee_tuner_control(*this, *mControls, *mDetails,
                getSettings().game.rupeeSlideRupeeModel, RupeeSlideRupeeOption::Model,
                "Rupee Model", "Selects the original pickup color or a native rupee model.");
            rupee_slide_rupee_tuner_control(*this, *mControls, *mDetails,
                getSettings().game.rupeeSlideRupeeAttachment, RupeeSlideRupeeOption::Attachment,
                "Rupee Attachment", "Chooses the rupee's anchor point.");
            rupee_slide_rupee_tuner_control(*this, *mControls, *mDetails,
                getSettings().game.rupeeSlideRupeeOffsetX, RupeeSlideRupeeOption::OffsetX,
                "Rupee X Offset", "Moves the pickup rupee on the world X axis.");
            rupee_slide_rupee_tuner_control(*this, *mControls, *mDetails,
                getSettings().game.rupeeSlideRupeeOffsetY, RupeeSlideRupeeOption::OffsetY,
                "Rupee Y Offset", "Moves the pickup rupee vertically.");
            rupee_slide_rupee_tuner_control(*this, *mControls, *mDetails,
                getSettings().game.rupeeSlideRupeeOffsetZ, RupeeSlideRupeeOption::OffsetZ,
                "Rupee Z Offset", "Moves the pickup rupee on the world Z axis.");
            rupee_slide_rupee_tuner_control(*this, *mControls, *mDetails,
                getSettings().game.rupeeSlideRupeeRotationX, RupeeSlideRupeeOption::RotationX,
                "Rupee X Rotation", "Adds rotation around the rupee's X axis.");
            rupee_slide_rupee_tuner_control(*this, *mControls, *mDetails,
                getSettings().game.rupeeSlideRupeeRotationY, RupeeSlideRupeeOption::RotationY,
                "Rupee Y Rotation", "Adds rotation around the rupee's spinning Y axis.");
            rupee_slide_rupee_tuner_control(*this, *mControls, *mDetails,
                getSettings().game.rupeeSlideRupeeRotationZ, RupeeSlideRupeeOption::RotationZ,
                "Rupee Z Rotation", "Adds rotation around the rupee's Z axis.");
            rupee_slide_rupee_tuner_control(*this, *mControls, *mDetails,
                getSettings().game.rupeeSlideRupeeScale, RupeeSlideRupeeOption::Scale,
                "Rupee Scale", "Scales the pickup rupee without changing Link or displacement.");
            return;
        }

        rupee_slide_rupee_tuner_control(*this, *mControls, *mDetails,
            getSettings().game.rupeeSlideRupeeDuplicateModel,
            RupeeSlideRupeeOption::DuplicateModel, "Duplicate Rupee Model",
            "Selects the duplicate's native rupee color independently.", true);
        rupee_slide_rupee_tuner_control(*this, *mControls, *mDetails,
            getSettings().game.rupeeSlideRupeeDuplicateAttachment,
            RupeeSlideRupeeOption::DuplicateAttachment, "Duplicate Rupee Attachment",
            "Chooses the duplicate's anchor independently.", true);
        rupee_slide_rupee_tuner_control(*this, *mControls, *mDetails,
            getSettings().game.rupeeSlideRupeeDuplicateOffsetX,
            RupeeSlideRupeeOption::DuplicateOffsetX, "Duplicate Rupee X Offset",
            "Moves the visual duplicate on the world X axis.", true);
        rupee_slide_rupee_tuner_control(*this, *mControls, *mDetails,
            getSettings().game.rupeeSlideRupeeDuplicateOffsetY,
            RupeeSlideRupeeOption::DuplicateOffsetY, "Duplicate Rupee Y Offset",
            "Moves the visual duplicate vertically.", true);
        rupee_slide_rupee_tuner_control(*this, *mControls, *mDetails,
            getSettings().game.rupeeSlideRupeeDuplicateOffsetZ,
            RupeeSlideRupeeOption::DuplicateOffsetZ, "Duplicate Rupee Z Offset",
            "Moves the visual duplicate on the world Z axis.", true);
    }

    void reset_group() {
        mDoAud_seStartMenu(kSoundItemChange);
        if (mGroup == Group::Original) {
            getSettings().game.rupeeSlideRupeeModel.setValue(
                getSettings().game.rupeeSlideRupeeModel.getDefaultValue());
            getSettings().game.rupeeSlideRupeeAttachment.setValue(
                getSettings().game.rupeeSlideRupeeAttachment.getDefaultValue());
            getSettings().game.rupeeSlideRupeeOffsetX.setValue(
                getSettings().game.rupeeSlideRupeeOffsetX.getDefaultValue());
            getSettings().game.rupeeSlideRupeeOffsetY.setValue(
                getSettings().game.rupeeSlideRupeeOffsetY.getDefaultValue());
            getSettings().game.rupeeSlideRupeeOffsetZ.setValue(
                getSettings().game.rupeeSlideRupeeOffsetZ.getDefaultValue());
            getSettings().game.rupeeSlideRupeeRotationX.setValue(
                getSettings().game.rupeeSlideRupeeRotationX.getDefaultValue());
            getSettings().game.rupeeSlideRupeeRotationY.setValue(
                getSettings().game.rupeeSlideRupeeRotationY.getDefaultValue());
            getSettings().game.rupeeSlideRupeeRotationZ.setValue(
                getSettings().game.rupeeSlideRupeeRotationZ.getDefaultValue());
            getSettings().game.rupeeSlideRupeeScale.setValue(
                getSettings().game.rupeeSlideRupeeScale.getDefaultValue());
        } else {
            getSettings().game.rupeeSlideRupeeDuplicateModel.setValue(
                getSettings().game.rupeeSlideRupeeDuplicateModel.getDefaultValue());
            getSettings().game.rupeeSlideRupeeDuplicateAttachment.setValue(
                getSettings().game.rupeeSlideRupeeDuplicateAttachment.getDefaultValue());
            getSettings().game.rupeeSlideRupeeDuplicateOffsetX.setValue(
                getSettings().game.rupeeSlideRupeeDuplicateOffsetX.getDefaultValue());
            getSettings().game.rupeeSlideRupeeDuplicateOffsetY.setValue(
                getSettings().game.rupeeSlideRupeeDuplicateOffsetY.getDefaultValue());
            getSettings().game.rupeeSlideRupeeDuplicateOffsetZ.setValue(
                getSettings().game.rupeeSlideRupeeDuplicateOffsetZ.getDefaultValue());
        }
    }

    Group mGroup;
    Rml::Element* mRoot = nullptr;
    Pane* mControls = nullptr;
    Pane* mDetails = nullptr;
    std::vector<std::unique_ptr<Component>> mComponents;
};

void rupee_slide_rupee_controls(Window& window, Pane& leftPane, Pane& rightPane) {
    add_speedrun_disabled_option(leftPane, rightPane,
        getSettings().game.rupeeSlideRupeeTransformEnabled, "Enable Rupee Transform",
        "Enables custom placement, rotation, and scale for the pickup rupee only. Off restores "
        "the original game behavior.");
    leftPane.register_control(
        leftPane.add_group_button({.text = "Pickup Rupee Settings"})
            .on_pressed([&window] {
                window.push(std::make_unique<RupeeSlideRupeeSettingsWindow>(
                    RupeeSlideRupeeSettingsWindow::Group::Original));
            }),
        rightPane, [](Pane& pane) {
            pane.clear();
            pane.add_text("Open the pickup rupee model, attachment, offset, rotation, and "
                          "scale controls.");
        });
    add_speedrun_disabled_option(leftPane, rightPane,
        getSettings().game.rupeeSlideRupeeDuplicateEnabled, "Duplicate Pickup Rupee",
        "Shows a second visual-only rupee during pickup slides. It cannot be collected and does not affect Link or slide displacement.");
    leftPane.register_control(
        leftPane.add_group_button({.text = "Duplicate Rupee Settings"})
            .on_pressed([&window] {
                window.push(std::make_unique<RupeeSlideRupeeSettingsWindow>(
                    RupeeSlideRupeeSettingsWindow::Group::Duplicate));
            }),
        rightPane, [](Pane& pane) {
            pane.clear();
            pane.add_text("Open the duplicate rupee model, attachment, and offset controls.");
        });

}

void confirm_return_to_startup() {
    auto dismiss = [](Modal& modal) {
        mDoAud_seStartMenu(kSoundWindowClose);
        modal.pop();
    };
    push_document(std::make_unique<Modal>(Modal::Props{
        .title = "Return to Startup Screen",
        .bodyRml = "Dusklight will restart and return to the startup screen, where you can change "
                   "your disc image, language, graphics backend, and other startup options."
                   "<br/><br/>Any unsaved progress will be lost.",
        .actions = {
            ModalAction{.label = "Cancel", .onPressed = dismiss},
            ModalAction{
                .label = "Restart",
                .onPressed = [](Modal&) { dusk::RequestReturnToPrelaunch(); },
            },
        },
        .onDismiss = dismiss,
        .icon = "warning",
    }));
    if (auto* doc = top_document()) doc->focus();
}

}  // namespace

SettingsWindow::SettingsWindow(bool prelaunch) : mPrelaunch(prelaunch) {
    sActiveSettingsWindow = this;
    if (prelaunch) {
        add_tab("Prelaunch", [this](Rml::Element* content) {
            auto& leftPane = add_child<Pane>(content, Pane::Type::Controlled);
            auto& rightPane = add_child<Pane>(content, Pane::Type::Uncontrolled);

            leftPane.register_control(
                leftPane
                    .add_select_button({
                        .key = "Disc Image",
                        .getValue =
                            [] {
                                const auto& path = prelaunch_state().configuredDiscPath;
                                std::string display;
                                if (path.empty()) {
                                    display = "(none)";
                                } else {
                                    display = borealis::io::display_name(path);
                                    if (display.empty()) {
                                        display = path;
                                    }
                                }
                                return display;
                            },
                        .isModified =
                            [] {
                                const auto& state = prelaunch_state();
                                const auto& active = state.activeDiscPath;
                                return !active.empty() && state.configuredDiscPath != active;
                            },
                    })
                    .on_pressed([] { open_iso_picker(); }),
                rightPane, [](Pane& pane) {
                    pane.add_rml("Set the disc image that Dusklight uses to launch the game.<br/><br/>"
                                 "Changes require a restart.");
                });
            if (data::manager().capabilities().canChangeLocation &&
                borealis::file_select::capabilities().canOpenFolder)
            {
                leftPane.register_control(
                    leftPane.add_select_button({
                        .key = "Data Folder",
                        .getValue = [] { return configured_data_path_display_name(); },
                        .isModified = [] { return data::is_data_path_restart_pending(); },
                    }),
                    rightPane, [](Pane& pane) {
                        pane.add_text("The data folder is where Dusklight stores settings, saves, "
                                      "logs, texture replacements, and other app data.");
                        pane.add_child<DataFolderPathText>();
#if DUSK_CAN_OPEN_DATA_FOLDER
                        pane.add_button("Open Data Folder").on_pressed([] {
                            if (data::open_data_path()) {
                                mDoAud_seStartMenu(kSoundClick);
                            }
                        });
#endif
                        pane.add_button("Change Data Folder").on_pressed([] {
                            const auto defaultLocation =
                                borealis::io::fs_path_to_string(data::configured_data_path());
                            borealis::file_select::open_folder(
                                {
                                    .parentWindow = aurora::window::get_sdl_window(),
                                    .defaultLocation = defaultLocation,
                                    .requireRealPath = true,
                                },
                                &data_folder_dialog_callback);
                        });
#if defined(_WIN32)
                        pane.add_button("Portable Mode").on_pressed([] {
                            if (data::set_portable_data_path()) {
                                mDoAud_seStartMenu(kSoundItemChange);
                            }
                        });
#endif
                        pane.add_button(
                                {
                                    .text = "Reset to Default",
                                    .isDisabled = [] { return data::is_default_data_path(); },
                                })
                            .on_pressed([] {
                                if (data::reset_data_path()) {
                                    mDoAud_seStartMenu(kSoundItemChange);
                                }
                            });
                        pane.add_rml("Data will be migrated automatically on restart.");
                    });
            }
            leftPane.register_control(
                leftPane.add_select_button({
                    .key = "Language",
                    .getValue =
                        [] {
                            return language::language_name(getSettings().game.language.getValue());
                        },
                    .isDisabled =
                        [] {
                            const auto& state = prelaunch_state();
                            if (!state.configuredDiscCanLaunch) {
                                return true;
                            }
                            return language::available_languages(state.configuredDiscInfo).size() <= 1;
                        },
                    .isModified =
                        [] {
                            return getSettings().game.language.getValue() !=
                                   prelaunch_state().initialLanguage;
                        },
                }),
                rightPane, [](Pane& pane) {
                    const auto& state = prelaunch_state();
                    const auto languages = state.configuredDiscCanLaunch
                                               ? language::available_languages(state.configuredDiscInfo)
                                               : language::available_languages({});
                    for (const GameLanguage language : languages) {
                        pane.add_button({
                                            .text = language::language_name(language),
                                            .isSelected =
                                                [language] {
                                                    return getSettings().game.language.getValue() ==
                                                           language;
                                                },
                                        })
                            .on_pressed([language] {
                                mDoAud_seStartMenu(kSoundItemChange);
                                getSettings().game.language.setValue(language);
                                config::save();
                            });
                    }
                    pane.add_rml("<br/>Changes require a restart.");
                });
            leftPane.register_control(
                leftPane.add_select_button({
                    .key = "Graphics Backend",
                    .getValue = [] { return graphics_backend_display_name(); },
                    .isModified = [] { return is_graphics_backend_restart_pending(); },
                }),
                rightPane, [](Pane& pane) {
                    const auto availableBackends = available_backends();
                    for (const auto backend : availableBackends) {
                        pane
                            .add_button({
                                .text = Rml::String{backend_name(backend)},
                                .isSelected = [backend] { return configured_backend() == backend; },
                            })
                            .on_pressed([backend] {
                                mDoAud_seStartMenu(kSoundItemChange);
                                getSettings().backend.graphicsBackend.setValue(
                                    std::string{backend_id(backend)});
                                config::save();
                            });
                    }
                    pane.add_rml("<br/>Changes require a restart.");
                });
            leftPane.register_control(
                leftPane.add_select_button({
                    .key = "Save File Type",
                    .getValue =
                        [] {
                            return kCardFileTypes[getSettings().backend.cardFileType.getValue()];
                        },
                    .isModified =
                        [] {
                            return getSettings().backend.cardFileType.getValue() !=
                                   prelaunch_state().initialCardFileType;
                        },
                }),
                rightPane, [](Pane& pane) {
                    for (int i = 0; i < kCardFileTypes.size(); i++) {
                        pane
                            .add_button({
                                .text = kCardFileTypes[i],
                                .isSelected =
                                    [i] {
                                        return getSettings().backend.cardFileType.getValue() == i;
                                    },
                            })
                            .on_pressed([i] {
                                mDoAud_seStartMenu(kSoundItemChange);
                                getSettings().backend.cardFileType.setValue(i);
                                config::save();
                            });
                    }
                });
            add_save_files_control(leftPane, rightPane);
        });
    }

    add_tab("Favorites", [this](Rml::Element* content) {
        add_child<FavoritesPane>(content);
    });

    add_tab("Video", [this](Rml::Element* content) {
        auto& leftPane = add_child<Pane>(content, Pane::Type::Controlled);
        auto& rightPane = add_child<Pane>(content, Pane::Type::Uncontrolled);

        leftPane.add_section("Display");

        leftPane.register_control(leftPane.add_button("Toggle Fullscreen").on_pressed([] {
            mDoAud_seStartMenu(kSoundItemChange);
            getSettings().video.enableFullscreen.setValue(!getSettings().video.enableFullscreen);
            VISetWindowFullscreen(getSettings().video.enableFullscreen);
            config::save();
        }),
            rightPane, [](Pane& pane) { pane.clear(); });
        leftPane.register_control(leftPane.add_button("Restore Default Window Size").on_pressed([] {
            mDoAud_seStartMenu(kSoundItemChange);
            getSettings().video.enableFullscreen.setValue(false);
            VISetWindowFullscreen(false);
            VISetWindowSize(FB_WIDTH * 2, FB_HEIGHT * 2);
            VICenterWindow();
        }),
            rightPane, [](Pane& pane) { pane.clear(); });
        leftPane.register_control(leftPane.add_button("Reset Dusk Menu Size").on_pressed([this] {
            auto& uiSettings = getSettings().ui;
            uiSettings.menuWidthDp.setValue(uiSettings.menuWidthDp.getDefaultValue());
            uiSettings.menuHeightDp.setValue(uiSettings.menuHeightDp.getDefaultValue());
            uiSettings.menuSizeCustomized.setValue(false);
            mPersistedSizeApplied = false;
            apply_persisted_size();
            config::save();
        }),
            rightPane, [](Pane& pane) {
                pane.clear();
                pane.add_text("Restore the Dusk menu to its original default size.");
            });
        config_bool_select(leftPane, rightPane, getSettings().video.enableVsync,
            {
                .key = "Enable VSync",
                .helpText = "Synchronizes the frame rate to your monitor's refresh rate.",
                .onChange = [](bool value) { aurora_enable_vsync(value); },
            });
        register_favorite({
            .label = "Aspect Ratio",
            .value = [] { return Rml::String{kAspectRatioModeNames[aspect_ratio_mode_index()]}; },
            .isDisabled = [] { return false; },
            .activate = [] {
                set_aspect_ratio_mode_index((aspect_ratio_mode_index() + 1) %
                    static_cast<int>(kAspectRatioModeNames.size()));
            },
        }, getSettings().video.lockAspectRatio);
        leftPane.register_control(
            add_favorite_star(leftPane.add_select_button({
                .key = "Aspect Ratio",
                .getValue = [] { return Rml::String{kAspectRatioModeNames[aspect_ratio_mode_index()]}; },
                .isModified = [] {
                    return getSettings().video.lockAspectRatio.getValue() !=
                               getSettings().video.lockAspectRatio.getDefaultValue() ||
                           getSettings().video.forcedAspectRatio.getValue() !=
                               getSettings().video.forcedAspectRatio.getDefaultValue();
                },
            }), getSettings().video.lockAspectRatio.getName()),
            rightPane, [](Pane& pane) {
                for (int i = 0; i < static_cast<int>(kAspectRatioModeNames.size()); ++i) {
                    pane.add_button({
                        .text = kAspectRatioModeNames[i],
                        .isSelected = [i] { return aspect_ratio_mode_index() == i; },
                    }).on_pressed([i] {
                        mDoAud_seStartMenu(kSoundItemChange);
                        set_aspect_ratio_mode_index(i);
                    });
                }
                pane.add_text("Choose the viewport aspect ratio. Off follows the window; 4:3 uses "
                              "the original presentation.");
            });
        config_bool_select(leftPane, rightPane, getSettings().game.pauseOnFocusLost,
            {
                .key = "Pause on Focus Lost",
                .helpText = "Pause the game when window focus is lost.",
                .isDisabled = [] { return IsMobile || speedrun::isActive(); },
            });
        leftPane.register_control(
            leftPane.add_select_button({
                .key = "Show FPS Counter",
                .getValue =
                    [] {
                        if (!getSettings().video.enableFpsOverlay.getValue()) {
                            return Rml::String{"Off"};
                        }
                        const int idx = getSettings().video.fpsOverlayCorner.getValue();
                        return Rml::String{kFpsOverlayCornerNames[idx]};
                    },
                .isModified =
                    [] {
                        const auto& enable = getSettings().video.enableFpsOverlay;
                        const auto& corner = getSettings().video.fpsOverlayCorner;
                        return enable.getValue() != enable.getDefaultValue() ||
                               (enable.getValue() && corner.getValue() != corner.getDefaultValue());
                    },
            }),
            rightPane, [](Pane& pane) {
                pane.add_button(
                        {
                            .text = "Off",
                            .isSelected =
                                [] { return !getSettings().video.enableFpsOverlay.getValue(); },
                        })
                    .on_pressed([] {
                        mDoAud_seStartMenu(kSoundItemChange);
                        getSettings().video.enableFpsOverlay.setValue(false);
                        config::save();
                    });
                for (int i = 0; i < static_cast<int>(kFpsOverlayCornerNames.size()); ++i) {
                    pane.add_button(
                            {
                                .text = kFpsOverlayCornerNames[i],
                                .isSelected =
                                    [i] {
                                        return getSettings().video.enableFpsOverlay.getValue() &&
                                               getSettings().video.fpsOverlayCorner.getValue() == i;
                                    },
                            })
                        .on_pressed([i] {
                            mDoAud_seStartMenu(kSoundItemChange);
                            getSettings().video.enableFpsOverlay.setValue(true);
                            getSettings().video.fpsOverlayCorner.setValue(i);
                            config::save();
                        });
                }
                pane.add_rml(
                    "<br/>Display the current framerate in a corner of the screen while playing.");
            });
        config_bool_select(leftPane, rightPane, getSettings().video.rememberWindowSize,
            {
                .key = "Remember Window Size",
                .helpText = "Save and restore the previous session's window size when opening Dusklight.",
                .onChange =
                    [](bool value) {
                        if (value && !getSettings().video.enableFullscreen) {
                            const auto windowSize = aurora::window::get_window_size();
                            getSettings().video.lastWindowWidth.setValue(windowSize.width);
                            getSettings().video.lastWindowHeight.setValue(windowSize.height);
                            config::save();
                        }
                    },
                .isDisabled = [] { return IsMobile; },
            });

        config_int_select(leftPane, rightPane, getSettings().video.uiScale,
            "UI Scale",
            "Scales the Dusklight interface relative to the display's DPI scale. Has no effect on the game's UI and HUD.",
            50, 200, 25, {}, {}, "%");

        leftPane.add_section("Resolution");
        graphics_tuner_control(*this, leftPane, rightPane,
            getSettings().game.internalResolutionScale,
            GraphicsTunerProps{
                .option = GraphicsOption::InternalResolution,
                .title = "Internal Resolution",
                .helpText = kInternalResolutionHelpText,
            });
        graphics_tuner_control(*this, leftPane, rightPane,
            getSettings().game.shadowResolutionMultiplier,
            GraphicsTunerProps{
                .option = GraphicsOption::ShadowResolution,
                .title = "Shadow Resolution",
                .helpText = kShadowResolutionHelpText,
            });
        graphics_tuner_control(*this, leftPane, rightPane,
            getSettings().game.resampler,
            GraphicsTunerProps{
                .option = GraphicsOption::Resampler,
                .title = "Output Resampling",
                .helpText = kResamplerHelpText,
            });

        leftPane.add_section("Post-Processing");
        graphics_tuner_control(*this, leftPane, rightPane,
            getSettings().game.bloomMode,
            GraphicsTunerProps{
                .option = GraphicsOption::BloomMode,
                .title = "Bloom",
                .helpText = kBloomHelpText,
            });
        graphics_tuner_control(*this, leftPane, rightPane,
            getSettings().game.bloomMultiplier,
            GraphicsTunerProps{
                .option = GraphicsOption::BloomMultiplier,
                .title = "Bloom Brightness",
                .helpText = kBloomBrightnessHelpText,
            });
        graphics_tuner_control(*this, leftPane, rightPane,
            getSettings().game.depthOfFieldMode,
            GraphicsTunerProps{
                .option = GraphicsOption::DepthOfFieldMode,
                .title = "Depth of Field",
                .helpText = kDepthOfFieldHelpText,
            });

        leftPane.add_section("Rendering");
        graphics_tuner_control(*this, leftPane, rightPane,
            getSettings().game.enableTextureReplacements,
            GraphicsTunerProps{
                .option = GraphicsOption::TextureReplacements,
                .title = "Enable Texture Replacements",
                .helpText = kTextureReplacementHelpText,
            });
        register_favorite({
            .label = "Frame Rate Limit",
            .value = [] { return Rml::String{kFrameRateLimitNames[frame_rate_limit_index()]}; },
            .isDisabled = [] { return false; },
            .activate = [] {
                set_frame_rate_limit_index((frame_rate_limit_index() + 1) %
                    static_cast<int>(kFrameRateLimitNames.size()));
            },
        }, getSettings().game.frameRateLimit);
        leftPane.register_control(
            add_favorite_star(leftPane.add_select_button({
                .key = "Frame Rate Limit",
                .getValue = [] { return Rml::String{kFrameRateLimitNames[frame_rate_limit_index()]}; },
                .isModified = [] {
                    return getSettings().game.enableFrameInterpolation.getValue() !=
                               getSettings().game.enableFrameInterpolation.getDefaultValue() ||
                           getSettings().game.frameRateLimit.getValue() !=
                           getSettings().game.frameRateLimit.getDefaultValue();
                },
            }), getSettings().game.frameRateLimit.getName()),
            rightPane, [](Pane& pane) {
                for (int i = 0; i < static_cast<int>(kFrameRateLimitNames.size()); ++i) {
                    pane.add_button({
                        .text = kFrameRateLimitNames[i],
                        .isSelected = [i] { return frame_rate_limit_index() == i; },
                    }).on_pressed([i] {
                        mDoAud_seStartMenu(kSoundItemChange);
                        set_frame_rate_limit_index(i);
                    });
                }
                pane.add_rml(kUnlockFramerateHelpText);
            });
        config_bool_select(leftPane, rightPane, getSettings().game.lowLatencyPresentation,
            {.key = "Low Latency Presentation",
                .helpText = "Reduces the extra presentation delay used by normal frame pacing. "
                            "Only available in 30 FPS mode.",
                .isDisabled = [] { return frame_rate_limit_index() != 0; }});
        config_int_select(leftPane, rightPane, getSettings().game.inputLagMs,
            "Video Latency", "Delay the rendered image without changing input simulation timing.",
            0, 150, 1, {}, {}, " ms");
        config_bool_select(leftPane, rightPane, getSettings().game.enableMapBackground,
            {
                .key = "Enable Mini-Map Shadows",
                .helpText = "Render a thick shadow around the mini-map. May impact performance."
            });
        config_bool_select(leftPane, rightPane, getSettings().game.disableCutscenePillarboxing,
            {
                .key = "Disable Cutscene Pillarboxing",
                .helpText = "Disable black bars on the left and right sides of the screen "
                            "during some cutscenes, particularly on ultra-wide displays. "
                            "Visuals beyond the original intended framing may appear buggy.",
            });
        leftPane.register_control(
            leftPane.add_select_button({
                .key = "Disable Letterboxing",
                .getValue =
                    [] {
                        return kLetterboxModes[static_cast<u8>(getSettings().game.disableLetterboxing.getValue())];
                    },
                .isModified =
                    [] {
                        return getSettings().game.disableLetterboxing.getValue() !=
                               getSettings().game.disableLetterboxing.getDefaultValue();
                    },
            }),
            rightPane, [](Pane& pane) {
                for (int i = 0; i < static_cast<int>(kLetterboxModes.size()); i++) {
                    pane.add_button({
                            .text = kLetterboxModes[i],
                            .isSelected =
                                [i] {
                                    return getSettings().game.disableLetterboxing.getValue() == static_cast<LetterboxMode>(i);
                                },
                        })
                        .on_pressed([i] {
                            mDoAud_seStartMenu(kSoundItemChange);
                            getSettings().game.disableLetterboxing.setValue(static_cast<LetterboxMode>(i));
                            config::save();
                        });
                }
                pane.add_rml(
                    "<br/>Disable the top and bottom black bars during L-targeting, aiming, "
                    "cutscenes, dialogue, etc.");
            });
    });

    add_tab("Input", [this](Rml::Element* content) {
        auto& leftPane = add_child<Pane>(content, Pane::Type::Controlled);
        auto& rightPane = add_child<Pane>(content, Pane::Type::Uncontrolled);

        auto addOption = [&](const Rml::String& key, ConfigVar<bool>& value,
                             const Rml::String& helpText, std::function<bool()> isDisabled = {}) {
            config_bool_select(leftPane, rightPane, value,
                {
                    .key = key,
                    .helpText = helpText,
                    .isDisabled = std::move(isDisabled),
                });
        };

        leftPane.add_section("Inputs");
        leftPane.register_control(
            leftPane.add_group_button({.text = "Configure Inputs"}).on_pressed([this] {
                push(std::make_unique<ControllerConfigWindow>());
            }),
            rightPane, [](Pane& pane) {
                pane.clear();
                pane.add_text("Open input binding configuration.");
            });
        leftPane.register_control(
            leftPane.add_button("Configure Hotkeys").on_pressed([this] {
                mDoAud_seStartMenu(kSoundClick);
                push(std::make_unique<HotkeyConfigWindow>());
            }),
            rightPane, [](Pane& pane) {
                pane.clear();
                pane.add_text("Configure MFB keyboard and controller shortcuts.");
            });
        config_bool_select(leftPane, rightPane, getSettings().game.allowBackgroundInput,
            {
                .key = "Allow Background Inputs",
                .helpText = "Allow inputs even when the game window is not focused.",
                .onChange = [](bool value) { aurora_set_background_input(value); },
            });

#if TOUCH_CONTROLS_AVAILABLE
        leftPane.add_section("Touch");
        addOption("Touch Controls", getSettings().game.enableTouchControls,
            "Enables controls overlay for touch screens.<br/><br/>Press and drag on the left side "
            "of the screen to move, and on the right side of the screen to control the camera.");
        auto& customizeTouchLayout = leftPane.add_group_button(GroupButton::Props{
            .text = "Customize Layout",
            .isDisabled = [] { return !getSettings().game.enableTouchControls; },
        });
        leftPane.register_control(customizeTouchLayout.on_pressed(
                                      [this] { push(std::make_unique<TouchControlsEditor>()); }),
            rightPane, [](Pane& pane) {
                pane.clear();
                pane.add_text("Open the touch controls layout editor.");
            });
        leftPane.register_control(
            leftPane.add_select_button({
                .key = "Touch Targeting",
                .getValue =
                    [] {
                        return touch_targeting_label(getSettings().game.touchTargeting.getValue());
                    },
                .isDisabled = [] { return !getSettings().game.enableTouchControls; },
                .isModified =
                    [] {
                        const auto& targeting = getSettings().game.touchTargeting;
                        return targeting.getValue() != targeting.getDefaultValue();
                    },
            }),
            rightPane, [](Pane& pane) {
                pane.clear();
                for (int i = 0; i < static_cast<int>(kTouchTargetingLabels.size()); ++i) {
                    pane.add_button({
                            .text = kTouchTargetingLabels[i],
                            .isSelected =
                                [i] {
                                    return getSettings().game.touchTargeting.getValue() ==
                                           static_cast<TouchTargeting>(i);
                                },
                        })
                        .on_pressed([i] {
                            mDoAud_seStartMenu(kSoundItemChange);
                            getSettings().game.touchTargeting.setValue(
                                static_cast<TouchTargeting>(i));
                            config::save();
                        });
                }
                pane.add_rml(fmt::format("<br/>Hybrid: {}<br/>Hold: {}<br/>Switch: {}",
                    kTouchTargetingDescriptions[0], kTouchTargetingDescriptions[1],
                    kTouchTargetingDescriptions[2]));
            });
        config_percent_select(leftPane, rightPane, getSettings().game.touchCameraXSensitivity,
            "Touch Camera X Sensitivity",
            "Adjusts touch camera horizontal sensitivity.<br/><br/>Applies to touch input only.",
            25, 400, 5, [] { return !getSettings().game.enableTouchControls; });
        config_percent_select(leftPane, rightPane, getSettings().game.touchCameraYSensitivity,
            "Touch Camera Y Sensitivity",
            "Adjusts touch camera vertical sensitivity.<br/><br/>Applies to touch input only.", 25,
            400, 5, [] { return !getSettings().game.enableTouchControls; });
#endif

        leftPane.add_section("Camera");
        addOption("Free Camera", getSettings().game.freeCamera,
            "Enables free camera control, letting you control the camera fully with the C-Stick.");
        config_percent_select(leftPane, rightPane, getSettings().game.freeCameraXSensitivity,
            "Free Camera X Sensitivity",
            "Adjusts horizontal free camera sensitivity.<br/><br/>Applies to the control stick only.",
            50, 200, 5, [] { return !getSettings().game.freeCamera; });
        config_percent_select(leftPane, rightPane, getSettings().game.freeCameraYSensitivity,
            "Free Camera Y Sensitivity",
            "Adjusts vertical free camera sensitivity.<br/><br/>Applies to the control stick only.",
            50, 200, 5, [] { return !getSettings().game.freeCamera; });
        addOption("Invert Camera X Axis", getSettings().game.invertCameraXAxis,
            "Invert horizontal camera movement.<br/><br/>Applies to the control stick only.");
        addOption("Invert Camera Y Axis", getSettings().game.invertCameraYAxis,
            "Invert vertical camera movement.<br/><br/>Applies to the control stick only.",
            [] { return !getSettings().game.freeCamera; });
        addOption("Custom Camera Speeds", getSettings().game.enableCameraSpeedControls,
            "Enable separate regular, freecam, and aiming camera speed controls.");
        config_percent_select(leftPane, rightPane,
            getSettings().game.regularCameraSensitivityLevel, "Camera Speed",
            "Adjust horizontal C-Stick camera rotation speed. 100% is the original speed.",
            100, 1000, 10, [] {
                return !getSettings().game.enableCameraSpeedControls ||
                       getSettings().game.freeCamera;
            });
        config_percent_select(leftPane, rightPane,
            getSettings().game.freeCameraSensitivityLevel, "Freecam Speed",
            "Adjust free camera movement speed. 100% is the original speed.", 100, 1000, 10,
            [] {
                return !getSettings().game.enableCameraSpeedControls ||
                       !getSettings().game.freeCamera;
            });
        config_percent_select(leftPane, rightPane,
            getSettings().game.aimingCameraSensitivityLevel, "Aiming Speed",
            "Adjust stick and gyro sensitivity while aiming or using first-person camera. "
            "100% is the original speed.",
            100, 1000, 10,
            [] { return !getSettings().game.enableCameraSpeedControls; });
        addOption("Invert First Person X Axis", getSettings().game.invertFirstPersonXAxis,
            "Invert horizontal movement while aiming with items or first person camera.<br/><br/>Applies to the control stick only.");
        addOption("Invert First Person Y Axis", getSettings().game.invertFirstPersonYAxis,
            "Invert vertical movement while aiming with items or first person camera.<br/><br/>Applies to the control stick only.");

        leftPane.add_section("Gyro");
        addOption("Gyro Aim", getSettings().game.enableGyroAim,
            "Enables gyro controls while in look mode, aiming a hawk, and aiming "
            "supported items.<br/><br/>Supported items include the Slingshot, Gale Boomerang, "
            "Hero's Bow, Clawshot(s), Ball and Chain, and Dominion Rod.");
        addOption("Gyro Rollgoal", getSettings().game.enableGyroRollgoal,
            "Enables gyro controls for Rollgoal in Hena's Cabin.");
        config_percent_select(leftPane, rightPane, getSettings().game.gyroSensitivityY,
            "Gyro Pitch Sensitivity", "Controls vertical gyro aiming sensitivity.", 25, 400, 5,
            [] { return !gyro_enabled(); });
        config_percent_select(leftPane, rightPane, getSettings().game.gyroSensitivityX,
            "Gyro Yaw Sensitivity", "Controls horizontal gyro aiming sensitivity.", 25, 400, 5,
            [] { return !gyro_enabled(); });
        config_percent_select(leftPane, rightPane, getSettings().game.gyroSensitivityRollgoal,
            "Rollgoal Sensitivity", "Controls how strongly gyro input tilts the Rollgoal table.",
            25, 400, 5,
            [] { return !getSettings().game.enableGyroRollgoal; });
        config_percent_select(leftPane, rightPane, getSettings().game.gyroDeadband, "Gyro Deadband",
            "Ignores small gyro movement to reduce drift and jitter.", 0, 50, 1,
            [] { return !gyro_enabled(); });
        config_percent_select(leftPane, rightPane, getSettings().game.gyroSmoothing,
            "Gyro Smoothing", "Higher values smooth gyro input over time.", 0, 100, 1,
            [] { return !gyro_enabled(); });
        addOption("Invert Gyro Pitch", getSettings().game.gyroInvertPitch,
            "Invert vertical gyro aiming.", [] { return !gyro_enabled(); });
        addOption("Invert Gyro Yaw", getSettings().game.gyroInvertYaw,
            "Invert horizontal gyro aiming.", [] { return !gyro_enabled(); });

        leftPane.add_section("Mouse");
        addOption("Mouse Aim", getSettings().game.enableMouseAim,
            "Enables mouse input while in look mode, aiming a hawk, and aiming "
            "supported items.<br/><br/>Supported items include the Slingshot, Gale Boomerang, "
            "Hero's Bow, Clawshot(s), Ball and Chain, and Dominion Rod.");
        addOption("Mouse Camera", getSettings().game.enableMouseCamera,
            "Enables mouse input for controlling the third-person camera.");
        config_percent_select(leftPane, rightPane, getSettings().game.mouseAimSensitivity,
            "Mouse Aim Sensitivity", "Controls mouse aim sensitivity.", 25, 400, 5,
            [] { return !getSettings().game.enableMouseAim; });
        config_percent_select(leftPane, rightPane, getSettings().game.mouseCameraSensitivity,
            "Mouse Camera Sensitivity", "Controls mouse camera sensitivity.", 25, 400, 5,
            [] { return !getSettings().game.enableMouseCamera; });
        addOption("Invert Mouse Y", getSettings().game.invertMouseY,
            "Invert vertical mouse control for both aiming and camera.",
            [] { return !getSettings().game.enableMouseAim || !getSettings().game.enableMouseCamera; });

        leftPane.add_section("Gameplay");
        addOption("Mouse/Touch in Menus", getSettings().game.enableMenuPointer,
            "Enables mouse and touch input for supported in-game menus.");
        addOption("Invert Air/Swim X Axis", getSettings().game.invertAirSwimX,
            "Invert horizontal movement while flying or swimming.");
        addOption("Invert Air/Swim Y Axis", getSettings().game.invertAirSwimY,
            "Invert vertical movement while flying or swimming.");
        addOption("Swap Direct Select Input", getSettings().game.swapDirectSelect,
            "Swap the controls for using Direct Select on the item wheel, making Direct Select the default and holding L to scroll the wheel.");

        leftPane.add_section("Tools");
        addOption("Turbo Key", getSettings().game.enableTurboKeybind,
            "Enable Tab to increase game speed by up to 4x.",
            [] { return speedrun::isActive(); });
        addOption("Turbo Toggle Mode", getSettings().game.turboToggleMode,
            "Press Tab to toggle turbo speed instead of holding it.",
            [] { return speedrun::isActive() || !getSettings().game.enableTurboKeybind.getValue(); });
        addOption("Reset Key (" + Rml::String{hotkeys::DO_RESET} + ")",
            getSettings().game.enableResetKeybind,
            "Press " + Rml::String{hotkeys::DO_RESET} + " to reset the game.");
    });

    add_tab("Audio", [this](Rml::Element* content) {
        auto& leftPane = add_child<Pane>(content, Pane::Type::Controlled);
        auto& rightPane = add_child<Pane>(content, Pane::Type::Uncontrolled);

        leftPane.add_section("Output");
        leftPane.register_control(
            leftPane.add_select_button({
                .key = "Output Mode",
                .getValue = [] {
                    const auto idx = static_cast<int>(getSettings().audio.outputMode.getValue());
                    return Rml::String{kAudioOutputModeNames[idx]};
                },
                .isModified = [] {
                    const auto& setting = getSettings().audio.outputMode;
                    return setting.getValue() != setting.getDefaultValue();
                },
            }), rightPane, [](Pane& pane) {
                for (int i = 0; i < static_cast<int>(kAudioOutputModeNames.size()); ++i) {
                    pane.add_button({
                        .text = kAudioOutputModeNames[i],
                        .isSelected = [i] {
                            const auto& setting = getSettings().audio.outputMode;
                            return setting.getValue() == static_cast<AudioOutputMode>(i);
                        },
                    }).on_pressed([i] {
                        mDoAud_seStartMenu(kSoundItemChange);
                        getSettings().audio.outputMode.setValue(static_cast<AudioOutputMode>(i));
                        config::save();
                        audio::Reinitialize();
                    });
                }
            });

        // Background music is routed through the sequence/stream music buses in
        // f_ap_game.cpp, so this does not change sound effects or voice volume.
        leftPane.add_section("Volume");
        config_int_select(leftPane, rightPane, getSettings().audio.masterVolume,
            "Master Volume", "Adjusts the volume of all sounds in the game.", 0, 100, 5, {},
            [](int value) {
                audio::SetMasterVolume(audio::MasterVolumeToLinear(value / 100.0f));
            }, "%");
        config_int_select(leftPane, rightPane, getSettings().audio.mainMusicVolume,
            "Background Music Volume",
            "Adjusts background music without changing sound effects or voices.",
            0, 100, 5, {}, {}, "%");

        leftPane.add_section("Effects");
        config_bool_select(leftPane, rightPane, getSettings().audio.enableReverb,
            {
                .key = "Enable Reverb",
                .helpText = "Enables the reverb effect in game audio.",
                .onChange = [](bool value) { audio::SetEnableReverb(value); },
            });
        config_bool_select(leftPane, rightPane, getSettings().audio.menuSounds,
            {
                .key = "Dusklight Menu Sounds",
                .helpText = "Play sound effects when navigating the Dusklight menu.",
            });

        leftPane.add_section("Tweaks");
        config_bool_select(leftPane, rightPane, getSettings().game.noLowHpSound,
            {
                .key = "No Low HP Sound",
                .helpText = "Disable the beeping sound when having low health.",
            });
        config_bool_select(leftPane, rightPane, getSettings().game.midnasLamentNonStop,
            {
                .key = "Non-Stop Midna's Lament",
                .helpText = "Prevents enemy music while Midna's Lament is playing.",
            });
    });

    add_tab("Gameplay", [this](Rml::Element* content) {
        auto& leftPane = add_child<Pane>(content, Pane::Type::Controlled);
        auto& rightPane = add_child<Pane>(content, Pane::Type::Uncontrolled);

        auto addOption = [&](const Rml::String& key, ConfigVar<bool>& value,
                             const Rml::String& helpText) {
            config_bool_select(leftPane, rightPane, value,
                {
                    .key = key,
                    .helpText = helpText,
                });
        };
        auto addSpeedrunDisabledOption = [&](const Rml::String& key, ConfigVar<bool>& value,
                                             const Rml::String& helpText) {
            add_speedrun_disabled_option(leftPane, rightPane, value, key, helpText);
        };

        leftPane.add_section("General");
        addOption("Mirror Mode", getSettings().game.enableMirrorMode,
            "Mirrors the world horizontally, matching the Wii version of the game.");
        addOption("Minimal HUD", getSettings().game.minimalHUD,
            "Disables the elements of the main HUD of the game.<br/>Useful for a more immersive "
            "experience.");
        config_percent_select(leftPane, rightPane, getSettings().game.hudScale,
            "HUD Scale",
            "Scales the size of the gameplay HUD (hearts, buttons, mini-map, etc.). Does not affect dialog boxes or menus.",
            50, 200, 5,
            [] { return getSettings().game.minimalHUD.getValue(); });
        addSpeedrunDisabledOption("Increased Draw Distance", getSettings().game.noActorDistanceCull,
            "Keeps far-away objects from culling, reducing pop-in.");
        addOption("Restore Wii 1.0 Glitches", getSettings().game.restoreWiiGlitches,
            "Restores patched glitches from Wii USA 1.0, the first released version.");
        addOption("PPC Fast InvSqrt", getSettings().game.usePpcFastInvSqrt,
            "Use the original GameCube/Wii reciprocal square-root estimate for vector and "
            "distance calculations.");
        addOption("Enable Rotating Link Doll", getSettings().game.enableLinkDollRotation,
            "Enables rotating Link in the collection menu with the C-Stick.");
        addOption("Hide Owl Statue Markers", getSettings().game.removeQuestMapMarkers,
            "Removes completed Owl Statue markers from the map and Minimap.");

        leftPane.add_section("Difficulty");
        config_int_select(leftPane, rightPane, getSettings().game.damageMultiplier,
            "Damage Multiplier", "Multiplies incoming damage.", 1, 8, 1,
            [] { return dusk::speedrun::isActive(); }, {}, "×");
        addSpeedrunDisabledOption(
            "Instant Death", getSettings().game.instantDeath, "Any hit will instantly kill you.");
        addSpeedrunDisabledOption("No Heart Drops", getSettings().game.noHeartDrops,
            "Hearts will never drop from enemies, pots, and various other places.");

        leftPane.add_section("Quality of Life");
        addOption("Bigger Wallets", getSettings().game.biggerWallets,
            "Wallet sizes are like in the HD version. (500, 1000, 2000)");
        addOption("Disable Rupee Cutscenes", getSettings().game.disableRupeeCutscenes,
            "Rupees will not play cutscenes after you have collected them the first time.");
        addOption("Skip All Cutscenes", getSettings().game.skipAllCutscenes,
            "Allow the additional MFB cutscene skips.");
        config_bool_select(leftPane, rightPane, getSettings().game.cutsceneInputBuffering,
            {.key = "Input Buffering",
                .helpText = "Apply buttons held on the first available gameplay frame after a "
                            "cutscene. Disabled in Speedrun Mode.",
                .isDisabled = [] { return dusk::speedrun::isActive(); }});
        addSpeedrunDisabledOption("Faster Scene Transitions", getSettings().game.fastTransitions,
            "Reduces how long the transitions take when changing maps.");
        addOption("Faster Climbing", getSettings().game.fastClimbing,
            "Quicker climbing on ladders and vines like the HD version.");
        addOption("Faster Tears of Light", getSettings().game.fastTears,
            "Tears of Light dropped by Shadow Insects pop out faster like the HD version.");
        config_bool_select(leftPane, rightPane, getSettings().game.enableFastLoads,
            {.key = "Fast Loads",
                .helpText = "Shorten area transition waits and fades.",
                .onChange = [](bool value) {
                    if (value) {
                        getSettings().game.enableInstaLoads.setValue(false);
                        config::save();
                    }
                }});
        config_bool_select(leftPane, rightPane, getSettings().game.enableInstaLoads,
            {.key = "Insta Loads",
                .helpText = "Load areas in one frame. Skipping too quickly can break cutscenes.",
                .onChange = [](bool value) {
                    if (value) {
                        getSettings().game.enableFastLoads.setValue(false);
                        config::save();
                    }
                }});
        addOption("Instant Movement", getSettings().game.instantMovement,
            "Experimental: give control of Link immediately after a load by skipping the start "
            "demo. This can break stages that depend on a start cutscene.");
        addSpeedrunDisabledOption("Autosave", getSettings().game.autoSave,
            "Autosaves the game when going to a new area or opening a dungeon door.");
        addOption("Instant Saves", getSettings().game.instantSaves,
            "Skips the delay when writing to the Memory Card.");
        addOption("Hold B for Instant Text", getSettings().game.instantText,
            "Makes text scroll immediately by holding B.");
        addSpeedrunDisabledOption("Hold Button to Mash", getSettings().game.holdToMash,
            "Hold the indicated button to mash automatically.");
        addOption("No Climbing Miss Animation", getSettings().game.noMissClimbing,
            "Prevents Link from playing a struggle animation when grabbing ledges or "
            "climbing on vines.");
        addOption("No Rupee Returns", getSettings().game.noReturnRupees,
            "Always collect Rupees even if your Wallet is too full.");
        addOption("No Sword Recoil", getSettings().game.noSwordRecoil,
            "Link will not recoil when his sword hits walls.");
        addOption("No 2nd Fish for Cat", getSettings().game.no2ndFishForCat,
            "Skip needing to catch a second fish for Sera's cat.");
        addOption("Button Fishing", getSettings().game.buttonFishing,
            "Allow fishing with the Fishing Rod using the button the item is assigned to.");
        addOption("Show Poe Count on Map", getSettings().game.enhancedMapMenus,
            "Displays collected/total number of Poe Souls for a region on the map.");
        addSpeedrunDisabledOption("Sun's Song (R+X)", getSettings().game.sunsSong,
            "Allows Wolf Link to howl and change the time of day.");
        addOption("Quick Transform (R+Y)", getSettings().game.enableQuickTransform,
            "Transform instantly by pressing R and Y simultaneously.");
        config_bool_select(leftPane, rightPane, getSettings().game.fixedQuickTransform,
            {
                .key = "Fixed Quick Transform",
                .helpText =
                    "Dusk does not implement Quick Transform correctly how HD does it. This fix "
                    "will make sure all enemies and actors will time freeze when quick "
                    "transforming.",
                .isDisabled = [] { return !getSettings().game.enableQuickTransform; },
            });
        addOption("Warp as Human", getSettings().game.humanMidnaWarp,
            "Map and Midna warps no longer force Wolf Link transformation.");
        addOption("Aiming Reticle", getSettings().game.aimingReticle,
            "Shows the aiming reticle for bow and slingshot.");
        addOption("No Hit Stun", getSettings().game.noHitStun,
            "Disables hit stun frames after attacks.");

        leftPane.add_section("Speedrunning");
        config_bool_select(leftPane, rightPane, getSettings().game.speedrunMode,
            {
                .key = "Speedrun Mode",
                .helpText =
                    "Enables Speedrun game mode option in the Dusklight launch menu.",
                .onChange =
                    [this](bool enabled) {
                        if (enabled) {
                            speedrun::registerSpeedrunGameMode();
                        } else {
                            if (speedrun::isActive()) {
                                pop();
                            }
                            speedrun::unregisterSpeedrunGameMode();
                        }
                        MenuBar::refresh_tabs();
                    },
            });
        config_bool_select(leftPane, rightPane, getSettings().game.liveSplitEnabled,
            {
                .key = "LiveSplit Connection",
                .helpText = "Connect to LiveSplit server on localhost:16834. For this to work you must right click LiveSplit, and turn on Control -> Start TCP Server."
                " To see IGT in LiveSplit you must change your comparison to Game Time.",
                .onChange =
                    [](bool enabled) {
                        if (enabled) {
                            speedrun::connectLiveSplit();
                        } else {
                            speedrun::disconnectLiveSplit();
                        }
                    },
                .isDisabled = [] { return IsMobile || !speedrun::isActive(); },
            });
        config_bool_select(leftPane, rightPane, getSettings().game.showSpeedrunRTATimer,
            {
                .key = "Show RTA",
                .helpText = "Display the RTA timer. IGT is always visible.",
                .isDisabled = [] { return !speedrun::isActive(); },
            });

        leftPane.add_section("Load Delays");
        config_enum_select(leftPane, rightPane, getSettings().game.discLoadingDelayMode,
            "Load Delays",
            "Off leaves DVD reads unchanged. On holds new reads until disabled. Timed pauses each "
            "read for the configured duration.",
            kDiscLoadingDelayModes,
            std::function<void(DiscLoadingDelayMode)>{
                [](DiscLoadingDelayMode) { updateDiscLoadingDelay(); }},
            std::function<bool()>{[] { return dusk::speedrun::isActive(); }});
        config_bool_select(leftPane, rightPane, getSettings().game.theEtherNetBoyzExperience,
            {.key = "TheEtherNetBoyz Experience",
                .helpText = "Prevent Argorok's ending death cutscene from loading after the final "
                            "hit, independently of Load Delays.",
                .isDisabled = [] { return dusk::speedrun::isActive(); }});
        config_int_select(leftPane, rightPane, getSettings().game.discLoadingDelaySeconds,
            "Delay Duration", "Seconds to pause each DVD read in Timed mode.", 1, 10, 1,
            [] {
                return dusk::speedrun::isActive() ||
                       getSettings().game.discLoadingDelayMode.getValue() !=
                           DiscLoadingDelayMode::Timed;
            },
            [](int) { updateDiscLoadingDelay(); }, " s");
    });

    add_tab("Cheats", [this](Rml::Element* content) {
        auto& leftPane = add_child<Pane>(content, Pane::Type::Controlled);
        auto& rightPane = add_child<Pane>(content, Pane::Type::Uncontrolled);

        auto addCheat = [&](const Rml::String& key, ConfigVar<bool>& value,
                            const Rml::String& helpText) {
            add_speedrun_disabled_option(leftPane, rightPane, value, key, helpText);
        };

        leftPane.add_section("Resources");
        addCheat("Infinite Hearts", getSettings().game.infiniteHearts, "Keeps your health full.");
        addCheat(
            "Infinite Arrows", getSettings().game.infiniteArrows, "Keeps your arrow count full.");
        addCheat("Infinite Seeds", getSettings().game.infiniteSeeds, "Keeps your slingshot pellets (seeds) full.");
        addCheat("Infinite Bombs", getSettings().game.infiniteBombs, "Keeps all bomb bags full.");
        addCheat("Infinite Oil", getSettings().game.infiniteOil, "Keeps your lantern oil full.");
        addCheat("Infinite Oxygen", getSettings().game.infiniteOxygen,
            "Keeps your underwater oxygen meter full.");
        addCheat(
            "Infinite Rupees", getSettings().game.infiniteRupees, "Keeps your rupee count full.");
        addCheat("No Item Timer", getSettings().game.enableIndefiniteItemDrops,
            "Item drops such as rupees and hearts will never disappear after they drop.");

        leftPane.add_section("Abilities");

        addCheat(
            "Moon Jump (R+A)", getSettings().game.moonJump, "Hold R and A to rise into the air.");
        addCheat(
            "Easy Quick Spin (R+B)", getSettings().game.easyQuickSpin, "Hold R to always do a Quick Spin when attacking with B.");

        addCheat("Super Clawshot", getSettings().game.superClawshot,
            "Extends Clawshot behavior beyond the normal game rules.");
        leftPane.register_control(
            leftPane.add_select_button({
                .key = "Always Greatspin",
                .getValue =
                    [] {
                        return kAlwaysGreatspinModes[static_cast<u8>(
                            getSettings().game.alwaysGreatspin.getValue())];
                    },
                .isDisabled = [] { return dusk::speedrun::isActive(); },
                .isModified =
                    [] {
                        return getSettings().game.alwaysGreatspin.getValue() !=
                               getSettings().game.alwaysGreatspin.getDefaultValue();
                    },
            }),
            rightPane, [](Pane& pane) {
                for (int i = 0; i < static_cast<int>(kAlwaysGreatspinModes.size()); i++) {
                    pane.add_button({
                            .text = kAlwaysGreatspinModes[i],
                            .isSelected =
                                [i] {
                                    return getSettings().game.alwaysGreatspin.getValue() ==
                                           static_cast<AlwaysGreatspinMode>(i);
                                },
                        })
                        .on_pressed([i] {
                            mDoAud_seStartMenu(kSoundItemChange);
                            getSettings().game.alwaysGreatspin.setValue(
                                static_cast<AlwaysGreatspinMode>(i));
                            config::save();
                        });
                }
                pane.add_rml("<br/>Allows the Great Spin attack without requiring full health.");
            });
        addCheat("Fast Iron Boots", getSettings().game.enableFastIronBoots,
            "Speeds up movement while heavy, including wearing the Iron Boots, holding the Ball and Chain, wearing Magic Armor without rupees, etc.");
        addCheat("Can Transform Anywhere", getSettings().game.canTransformAnywhere,
            "Allows transforming even if NPCs are looking.");
        addCheat("Fast Roll", getSettings().game.fastRoll,
            "Makes Link's roll animation and movement twice as fast.");
        addCheat("Fast Spinner", getSettings().game.fastSpinner,
            "Speeds up Spinner movement while holding R.");
        leftPane.register_control(
            leftPane.add_select_button({
                .key = "Magic Armor Behavior",
                .getValue =
                    [] {
                        return kMagicArmorModes[static_cast<u8>(
                            getSettings().game.armorRupeeDrain.getValue())];
                    },
                .isDisabled = [] { return speedrun::isActive(); },
                .isModified =
                    [] {
                        return getSettings().game.armorRupeeDrain.getValue() !=
                               getSettings().game.armorRupeeDrain.getDefaultValue();
                    },
            }),
            rightPane, [](Pane& pane) {
                for (int i = 0; i < kMagicArmorModes.size(); i++) {
                    pane.add_button({
                            .text = kMagicArmorModes[i],
                            .isSelected =
                                [i] {
                                    return getSettings().game.armorRupeeDrain.getValue() == static_cast<MagicArmorMode>(i);
                                },
                        })
                        .on_pressed([i] {
                            mDoAud_seStartMenu(kSoundItemChange);
                            getSettings().game.armorRupeeDrain.setValue(static_cast<MagicArmorMode>(i));
                            config::save();
                        });
                }
                pane.add_rml(
                    "<br/>Control the behavior of the Magic Armor.");
            });
        addCheat("Invincible Enemies", getSettings().game.invincibleEnemies,
            "Prevents enemies from taking damage.");
#if DUSK_LEGACY_PRACTICE_TOOLS
        addCheat("Transform without Shadow Crystal",
            getSettings().game.transformWithoutShadowCrystal,
            "Allow Quick Transform before obtaining the Shadow Crystal.");
#endif
        addCheat("Infinite Epona Stamina", getSettings().game.infiniteEponaStamina,
            "Prevents Epona's stamina from depleting.");
    });

    add_tab("Interface", [this](Rml::Element* content) {
        auto& leftPane = add_child<Pane>(content, Pane::Type::Controlled);
        auto& rightPane = add_child<Pane>(content, Pane::Type::Uncontrolled);

        leftPane.add_section("Dusklight");
#if DUSK_CAN_OPEN_DATA_FOLDER
        leftPane.register_control(
            leftPane.add_button("Open Data Folder").on_pressed([] {
                mDoAud_seStartMenu(kSoundClick);
                data::open_data_path();
            }),
            rightPane, [](Pane& pane) {
                pane.add_text(
                    "Open the folder where Dusklight stores settings, saves, logs, texture "
                    "replacements, and other app data.");
            });
#endif
        leftPane.register_control(leftPane.add_button("Restart to Main Menu").on_pressed([this] {
            mDoAud_seStartMenu(kSoundClick);
            pop();
            prelaunch_state().returnToPrelaunchOnReset = true;
            JUTGamePad::C3ButtonReset::sResetSwitchPushing = true;
        }),
            rightPane, [](Pane& pane) {
                pane.add_text("Restart Dusklight to the pre-launch menu to change settings, game "
                              "modes, or mods.");
            });
        leftPane.register_control(
            leftPane.add_select_button({
                .key = "Notifications",
                .getValue = [] {
                    const bool ach = getSettings().game.enableAchievementToasts.getValue();
                    return Rml::String{ach ? "On" : "Off"};
                },
                .isModified = [] {
                    const auto& ach = getSettings().game.enableAchievementToasts;
                    return ach.getValue() != ach.getDefaultValue();
                },
            }),
            rightPane, [](Pane& pane) {
                pane.clear();
                pane.add_button("Select All").on_pressed([] {
                    mDoAud_seStartMenu(kSoundItemChange);
                    getSettings().game.enableAchievementToasts.setValue(true);
                    config::save();
                });
                pane.add_button("Select None").on_pressed([] {
                    mDoAud_seStartMenu(kSoundItemChange);
                    getSettings().game.enableAchievementToasts.setValue(false);
                    config::save();
                });

                pane.add_section("Types");
                pane.add_button(
                    {
                        .text = "Achievements",
                        .isSelected =
                        [] {
                            return getSettings().game.enableAchievementToasts.getValue();
                        },
                    })
                    .on_pressed([] {
                        mDoAud_seStartMenu(kSoundItemChange);
                        auto& v = getSettings().game.enableAchievementToasts;
                        v.setValue(!v.getValue());
                        config::save();
                    });
                pane.add_rml("<br/>Choose which notifications can be displayed.");
            });
#if BOREALIS_HAS_SENTRY
        auto& crashReporting = leftPane.add_child<BoolButton>(BoolButton::Props{
            .key = "Crash Reporting",
            .getValue =
                [] { return borealis::sentry::get_consent() == borealis::sentry::Consent::Given; },
            .setValue = [](bool enabled) { borealis::sentry::set_consent(enabled); },
            .isDisabled =
                [] {
                    return borealis::sentry::get_consent() ==
                           borealis::sentry::Consent::Unavailable;
                },
            .isModified = [] { return false; },
        });
        leftPane.register_control(crashReporting, rightPane, [](Pane& pane) {
            pane.clear();
            pane.add_rml("Dusklight can automatically send crash reports to the developers. Crash "
                         "reports contain the following:<br/>• Operating system version<br/>• CPU "
                         "architecture<br/>• GPU model & driver version<br/>• File paths (may "
                         "include account username)<br/>• Stack trace");
        });
#endif
        config_bool_select(leftPane, rightPane, getSettings().backend.skipPreLaunchUI,
            {
                .key = "Skip Dusklight Main Menu",
                .helpText =
                    "When starting Dusklight, skip the main menu and boot straight into the "
                    "game if a disc image is available.<br/><br/>Note: If any mods register game "
                    "modes, this option will be ignored.",
            });
        config_bool_select(leftPane, rightPane, getSettings().backend.showPipelineCompilation,
            {
                .key = "Show Shader Compilation",
                .helpText = "Show an overlay when shaders are being compiled for your hardware.",
            });
        config_bool_select(leftPane, rightPane, getSettings().backend.checkForUpdates,
            {
                .key = "Check for Dusklight Updates",
                .helpText = "Checks GitHub releases for a new Dusklight version on startup.<br/><br/>"
                            "No personal information is transmitted or collected.",
            });
        config_bool_select(leftPane, rightPane, getSettings().backend.showPipelineCompilation,
            {.key = "Show Pipeline Compilation",
                .helpText = "Show an overlay while graphics pipelines are being compiled for your "
                            "hardware."});
#if BOREALIS_HAS_DISCORD
        config_bool_select(leftPane, rightPane, getSettings().game.enableDiscordPresence,
            {
                .key = "Enable Discord Rich Presence",
                .helpText = "Enable Dusklight to integrate with Discord Rich Presence. This allows Discord to show your status in-game.",
                .onChange = [](bool enabled) {
                    if (enabled) {
                        discord::initialize();
                    } else {
                        discord::shutdown();
                    }
                },
            });
#endif
        config_bool_select(leftPane, rightPane, getSettings().backend.enableAdvancedSettings,
            {
                .key = "Enable Advanced Settings",
                .icon = "warning",
                .helpText = "Show advanced settings and debugging tools with "
                            "Shift+F1.<br/><br/><icon class=\"warning\"/> WARNING: Debugging tools "
                            "can easily break your game. Do not use on a regular save!",
                .onChange = [](bool) { MenuBar::refresh_tabs(); },
                .isDisabled = [] { return speedrun::isActive(); },
            });
        config_bool_select(leftPane, rightPane, getSettings().game.showInputViewer,
            {
                .key = "Show Input Viewer",
                .helpText = "Display a controller input overlay while playing.",
            });
        config_bool_select(leftPane, rightPane, getSettings().game.showInputViewerGyro,
            {
                .key = "Show Gyro Input Viewer",
                .helpText = "Show gyro sensor values in the input viewer.",
                .isDisabled = [] { return !getSettings().game.showInputViewer; },
            });
        leftPane.add_section("Game");
        leftPane.register_control(
            leftPane.add_select_button({
                .key = "Menu Scaling Mode",
                .getValue =
                    [] {
                        return kMenuScalingModeLabels[static_cast<u8>(
                            getSettings().game.menuScalingMode.getValue())];
                    },
                .isModified =
                    [] {
                        const auto& mode = getSettings().game.menuScalingMode;
                        return mode.getValue() != mode.getDefaultValue();
                    },
            }),
            rightPane, [](Pane& pane) {
                for (int i = 0; i < static_cast<int>(kMenuScalingModeLabels.size()); ++i) {
                    pane
                        .add_button({
                            .text = kMenuScalingModeLabels[i],
                            .isSelected =
                                [i] {
                                    return getSettings().game.menuScalingMode.getValue() ==
                                           static_cast<MenuScaling>(i);
                                },
                        })
                        .on_pressed([i] {
                            mDoAud_seStartMenu(kSoundItemChange);
                            getSettings().game.menuScalingMode.setValue(
                                static_cast<MenuScaling>(i));
                            config::save();
                        });
                }
                pane.add_rml("<br/>Changes how the Collection and File Select menus scale to your "
                             "aspect ratio.");
            });
        config_bool_select(leftPane, rightPane, getSettings().game.hideTvSettingsScreen,
            {
                .key = "Skip TV Settings Screen",
                .helpText = "Skips the TV calibration screen shown when loading a save.",
            });
        add_speedrun_disabled_option(leftPane, rightPane, getSettings().game.recordingMode,
            "Recording Mode",
            "Disables the game HUD and all background music.<br/><br/>Useful for recording footage.");

        if (!mPrelaunch) {
            if constexpr (dusk::SupportsProcessRestart) {
                leftPane.add_section("System");
                leftPane.register_control(
                    leftPane.add_button("Return to Startup Screen").on_pressed([] {
                        mDoAud_seStartMenu(kSoundClick);
                        confirm_return_to_startup();
                    }),
                    rightPane, [](Pane& pane) {
                        pane.add_text(
                            "Restart Dusklight and return to the startup screen, where you can "
                            "change your disc image, language, graphics backend, and other startup "
                            "options.");
                    });
            }
        }
    });

    add_tab("Tools", [this](Rml::Element* content) {
        auto& leftPane = add_child<Pane>(content, Pane::Type::Controlled);
        auto& rightPane = add_child<Pane>(content, Pane::Type::Uncontrolled);

        leftPane.add_section("Link");
        add_speedrun_disabled_option(leftPane, rightPane, getSettings().game.enableMoveLinkCombo,
            "Move Link (L+R+Y)",
            "Enables the L+R+Y button combo to toggle freely repositioning Link.");
        add_speedrun_disabled_option(leftPane, rightPane, getSettings().game.enableTeleportCombo,
            "Teleport (R+D-pad Up/Down)",
            "R+D-pad Up stores Link's current position.<br/>"
            "R+D-pad Down teleports Link back to it.");

        leftPane.add_section("Rupee Slide");
        config_enum_select(leftPane, rightPane, getSettings().game.rupeeSlideOverlayMode,
            "Overlay Renderer",
            "Choose whether the L+Start rupee slide position overlay is drawn with ImGui, the "
            "original in-game renderer, or both.",
            kRupeeSlideOverlayModes);
        config_int_select(leftPane, rightPane,
            getSettings().game.rupeeSlideOverlayOffsetX,
            "Left Overlay X Offset",
            "Moves the left position/drift overlay horizontally. Positive values move it right; "
            "negative values move it left.",
            -1000, 2000, 5, [] { return speedrun::isActive(); }, {}, " px");
        config_int_select(leftPane, rightPane,
            getSettings().game.rupeeSlideOverlayOffsetY,
            "Left Overlay Y Offset",
            "Moves the left position/drift overlay vertically. Positive values move it down; "
            "negative values move it up.",
            -1000, 2000, 5, [] { return speedrun::isActive(); }, {}, " px");
        config_int_select(leftPane, rightPane,
            getSettings().game.rupeeSlideDriftDecimalPlaces,
            "Drift F/R Decimals",
            "Controls the number of decimal places shown for the F and R drift values.",
            0, 6, 1);
        add_speedrun_disabled_option(leftPane, rightPane,
            getSettings().game.rupeeSlideShowDriftComponents,
            "Show Drift F/R Values",
            "Shows the numeric F and R components beside the drift direction.");
        config_enum_select(leftPane, rightPane,
            getSettings().game.rupeeSlideCalculatorOverlayMode,
            "Calculator Overlay Renderer",
            "Choose whether the Start+Y rupee slide calculation overlay is drawn with ImGui, "
            "the original in-game renderer, or both.",
            kRupeeSlideOverlayModes);
        config_enum_select(leftPane, rightPane,
            getSettings().game.rupeeSlideDriftOverride,
            "Drift Direction Override",
            "Redirects each completed rupee-pickup slide loop relative to the gameplay camera "
            "without changing Link's facing angle. Backward moves toward the back/top of the "
            "screen; Forward moves toward the front/bottom. Off preserves the original game "
            "behavior. Custom angle uses the numeric angle below relative to the camera: 0° is "
            "backward, 180° is forward, and 90° is left.",
            kRupeeSlideDriftOverrideModes);
        config_int_select(leftPane, rightPane,
            getSettings().game.rupeeSlideDriftAngle,
            "Custom Slide Angle",
            "Used when Drift Direction Override is Custom angle. The angle is camera-relative: "
            "0° backward, 90° left, 180° forward, 270° right.",
            0, 359, 5, {}, {}, "°");
        add_speedrun_disabled_option(leftPane, rightPane,
            getSettings().game.rupeeSlideCustomDriftSpeedEnabled,
            "Enable Custom Drift Speed",
            "Enables exact pickup-slide movement per animation cycle. Turning this off restores "
            "vanilla movement without changing the selected direction override.");
        config_enum_select(leftPane, rightPane,
            getSettings().game.rupeeSlideDriftDistance,
            "Custom Drift Speed",
            "Sets the exact distance moved per completed pickup animation cycle. This creates "
            "movement even when vanilla drift is zero. Disable Custom Drift Speed for vanilla.",
            kRupeeSlideDriftDistanceModes, {},
            [] {
                return speedrun::isActive() ||
                       !getSettings().game.rupeeSlideCustomDriftSpeedEnabled.getValue();
            });
        config_enum_select(leftPane, rightPane,
            getSettings().game.rupeeSlidePickupAnimation,
            "Pickup Slide Animation",
            "Changes Link's holding pose during the pickup slide only. Vanilla preserves the "
            "original rupee-holding animation.",
            kRupeeSlidePickupAnimationModes);
        config_int_select(leftPane, rightPane,
            getSettings().game.rupeeSlideSixSevenSpeed,
            "6-7 Gesture Speed",
            "Adjusts only the procedural 6-7 arm motion. It does not change animation playback, "
            "root motion, or slide displacement.",
            25, 300, 5,
            [] {
                return speedrun::isActive() ||
                       getSettings().game.rupeeSlidePickupAnimation.getValue() !=
                           RupeeSlidePickupAnimation::SixSeven;
            }, {}, "%");
        leftPane.add_section("Pickup Rupee");
        rupee_slide_rupee_controls(*this, leftPane, rightPane);
        add_speedrun_disabled_option(leftPane, rightPane,
            getSettings().game.rupeeSlideDriftHop,
            "Loop Hop Movement",
            "Applies redirected movement once per pickup-animation loop, reproducing the old "
            "hop behavior. Off applies movement smoothly every frame.");
        add_speedrun_disabled_option(leftPane, rightPane,
            getSettings().game.rupeeSlideVanillaAngleCorrection,
            "Vanilla Angle Correction (Debug)",
            "Uses Link's visual shape angle as the source of pickup-slide root motion, matching "
            "the vanilla position code. Disable to compare against the previous override logic.");
        add_speedrun_disabled_option(leftPane, rightPane,
            getSettings().game.showRupeeSlideDriftArrow,
            "Show Drift Direction Arrow",
            "Draws a non-interactive 3D arrow above Link showing the predicted natural drift or "
            "the selected camera-relative override direction.");
        config_int_select(leftPane, rightPane,
            getSettings().game.rupeeSlideDriftArrowThickness,
            "Drift Arrow Thickness",
            "Adjusts the line thickness of the 3D drift direction arrow.",
            1, 20, 1, [] { return speedrun::isActive(); });
        auto& driftArrowColor = leftPane.add_child<ColorInput>(ColorInput::Props{
            .key = "Drift Arrow Color",
            .getValue = [] { return getSettings().game.rupeeSlideDriftArrowColor.getValue(); },
            .setValue = [](Rml::String value) {
                getSettings().game.rupeeSlideDriftArrowColor.setValue(std::move(value));
                config::save();
            },
            .isDisabled = [] { return speedrun::isActive(); },
            .isModified = [] {
                const auto& setting = getSettings().game.rupeeSlideDriftArrowColor;
                return setting.getValue() != setting.getDefaultValue();
            },
            .presets = {"00ffff", "ffffff", "ff4040", "40ff40", "ffff40", "ff40ff"},
        });
        leftPane.register_control(driftArrowColor, rightPane, [](Pane& pane) {
            pane.clear();
            pane.add_text("Chooses the color of the 3D drift direction arrow.");
        });
#if DUSK_LEGACY_PRACTICE_TOOLS
        add_speedrun_disabled_option(leftPane, rightPane, getSettings().game.areaReload,
            "Area Reload (L+R+Start+A)",
            "Reloads the current area at its last entrance while preserving temporary area state.");
        add_speedrun_disabled_option(leftPane, rightPane, getSettings().game.gorgeVoidChecker,
            "Gorge Void Checker",
            "Enables the practice-menu checker for the Ordon Gorge void setup.");
        add_speedrun_disabled_option(leftPane, rightPane, getSettings().game.nativePracticeMenu,
            "Native Practice Menu",
            "Draws the practice tools menu with the game's renderer so it scales with resolution. "
            "Disable this to use the mouse-capable ImGui version instead.");
        add_speedrun_disabled_option(leftPane, rightPane, getSettings().game.nativeInputViewer,
            "Native Input Viewer",
            "Shows the native input overlay used by the practice menu.");
        add_speedrun_disabled_option(leftPane, rightPane, getSettings().game.nativeLinkDebugInfo,
            "Native Link Debug Info",
            "Shows native Link position and movement debugging information.");
#endif
    });

    // Favorite entries are registered while their tabs are built. Build every tab once so the
    // Favorites tab has the complete list the first time it opens.
    mTabBar->initialize_callbacks();
}

RupeeSlideWindow::RupeeSlideWindow() : Window(Window::Props{.tabBar = false}) {
    set_content([this](Rml::Element* content) {
        auto& leftPane = add_child<Pane>(content, Pane::Type::Controlled);
        auto& rightPane = add_child<Pane>(content, Pane::Type::Uncontrolled);

        leftPane.add_section("Quick Tools");
        add_speedrun_disabled_option(leftPane, rightPane, getSettings().game.enableTurboKeybind,
            "Turbo Key (Tab)", "Enables the Tab key used to speed up rupee-slide testing.");
        config_bool_select(leftPane, rightPane, getSettings().game.turboToggleMode,
            {.key = "Turbo Toggle Mode",
                .helpText = "Press Tab to toggle turbo speed instead of holding it.",
                .isDisabled = [] {
                    return speedrun::isActive() ||
                           !getSettings().game.enableTurboKeybind.getValue();
                }});
        add_speedrun_disabled_option(leftPane, rightPane, getSettings().game.enableMoveLinkCombo,
            "Move Link (L+R+Y)",
            "Enables the L+R+Y button combo to toggle freely repositioning Link.");
        add_speedrun_disabled_option(leftPane, rightPane, getSettings().game.enableTeleportCombo,
            "Teleport (R+D-pad Up/Down)",
            "R+D-pad Up stores Link's current position.<br/>"
            "R+D-pad Down teleports Link back to it.");
        config_bool_select(leftPane, rightPane,
            getSettings().game.rupeeSlideCalculatorOverlayVisible,
            {.key = "Calculator Overlay",
                .helpText = "Shows or hides the rupee-slide calculator overlay. Start+Y also "
                            "toggles it."});

        leftPane.add_section("Overlays");
        config_enum_select(leftPane, rightPane, getSettings().game.rupeeSlideOverlayMode,
            "Left Overlay Renderer",
            "Choose whether the L+Start position/drift overlay is drawn with ImGui, the original "
            "in-game renderer, or both.",
            kRupeeSlideOverlayModes);
        config_int_select(leftPane, rightPane, getSettings().game.rupeeSlideOverlayOffsetX,
            "Left Overlay X Offset",
            "Moves the left position/drift overlay horizontally. Positive values move it right; "
            "negative values move it left.",
            -1000, 2000, 5, [] { return speedrun::isActive(); }, {}, " px");
        config_int_select(leftPane, rightPane, getSettings().game.rupeeSlideOverlayOffsetY,
            "Left Overlay Y Offset",
            "Moves the left position/drift overlay vertically. Positive values move it down; "
            "negative values move it up.",
            -1000, 2000, 5, [] { return speedrun::isActive(); }, {}, " px");
        config_int_select(leftPane, rightPane,
            getSettings().game.rupeeSlideDriftDecimalPlaces, "Drift F/R Decimals",
            "Controls the number of decimal places shown for the F and R drift values.", 0, 6,
            1);
        add_speedrun_disabled_option(leftPane, rightPane,
            getSettings().game.rupeeSlideShowDriftComponents, "Show Drift F/R Values",
            "Shows the numeric F and R components beside the drift direction.");
        config_enum_select(leftPane, rightPane,
            getSettings().game.rupeeSlideCalculatorOverlayMode,
            "Calculator Overlay Renderer",
            "Choose whether the rupee-slide calculator is drawn with ImGui, the original in-game "
            "renderer, or both.",
            kRupeeSlideOverlayModes);

        leftPane.add_section("Slide Messages");
        config_enum_select(leftPane, rightPane, getSettings().game.rupeeSlideMessagePosition,
            "Message Position",
            "Chooses where the message appears when a slide can't start. Normal is the top center "
            "of the screen. Custom is the spot you pick with Drag to Move.",
            kRupeeSlideMessagePositions,
            std::function<void(RupeeSlideMessagePosition)>(
                [](RupeeSlideMessagePosition) { preview_slide_message(); }));
        auto& moveMessage = leftPane.add_group_button(GroupButton::Props{
            .text = "Drag to Move",
        });
        leftPane.register_control(
            moveMessage.on_pressed([this] { push(std::make_unique<SlideMessageEditor>()); }),
            rightPane, [](Pane& pane) {
                pane.clear();
                pane.add_text("Drag the message to any spot on the screen, then press Save. You "
                              "can also move it with the D-pad.");
            });

        leftPane.add_section("Drift Override");
        config_enum_select(leftPane, rightPane, getSettings().game.rupeeSlideDriftOverride,
            "Drift Direction Override",
            "Redirects each completed rupee-pickup slide loop relative to the gameplay camera "
            "without changing Link's facing angle. Backward moves toward the back/top of the "
            "screen; Forward moves toward the front/bottom. Off preserves original behavior.",
            kRupeeSlideDriftOverrideModes);
        config_int_select(leftPane, rightPane, getSettings().game.rupeeSlideDriftAngle,
            "Custom Slide Angle",
            "Used for Custom angle: 0° backward, 90° left, 180° forward, 270° right.", 0, 359,
            5, {}, {}, "°");
        add_speedrun_disabled_option(leftPane, rightPane,
            getSettings().game.rupeeSlideCustomDriftSpeedEnabled,
            "Enable Custom Drift Speed",
            "Enables exact movement per animation cycle. Off always restores vanilla movement.");
        config_enum_select(leftPane, rightPane,
            getSettings().game.rupeeSlideDriftDistance, "Custom Drift Speed",
            "Sets exact movement per animation cycle, including when vanilla drift is zero. "
            "Disable the toggle for vanilla movement.",
            kRupeeSlideDriftDistanceModes, {},
            [] {
                return speedrun::isActive() ||
                       !getSettings().game.rupeeSlideCustomDriftSpeedEnabled.getValue();
            });
        rupee_slide_animation_tuner_control(*this, leftPane, rightPane);
        config_int_select(leftPane, rightPane,
            getSettings().game.rupeeSlideSixSevenSpeed, "6-7 Gesture Speed",
            "Changes only the 6-7 arm-cycle speed and never changes slide displacement.",
            25, 300, 5,
            [] {
                return speedrun::isActive() ||
                       getSettings().game.rupeeSlidePickupAnimation.getValue() !=
                           RupeeSlidePickupAnimation::SixSeven;
            }, {}, "%");

        leftPane.add_section("Pickup Rupee");
        rupee_slide_rupee_controls(*this, leftPane, rightPane);
        add_speedrun_disabled_option(leftPane, rightPane,
            getSettings().game.rupeeSlideDriftHop, "Loop Hop Movement",
            "Reproduces the old once-per-animation-loop hop. Off redirects movement smoothly.");
        add_speedrun_disabled_option(leftPane, rightPane,
            getSettings().game.rupeeSlideVanillaAngleCorrection,
            "Vanilla Angle Correction (Debug)",
            "Uses Link's visual shape angle for vanilla-matched root-motion redirection. Disable "
            "to compare against the previous override logic.");

        leftPane.add_section("Direction Arrow");
        add_speedrun_disabled_option(leftPane, rightPane,
            getSettings().game.showRupeeSlideDriftArrow, "Show Drift Direction Arrow",
            "Draws a 3D arrow above Link showing the predicted natural drift or selected override "
            "direction.");
        config_int_select(leftPane, rightPane,
            getSettings().game.rupeeSlideDriftArrowThickness, "Drift Arrow Thickness",
            "Adjusts the line thickness of the 3D drift direction arrow.", 1, 20, 1,
            [] { return speedrun::isActive(); });
        auto& driftArrowColor = leftPane.add_child<ColorInput>(ColorInput::Props{
            .key = "Drift Arrow Color",
            .getValue = [] { return getSettings().game.rupeeSlideDriftArrowColor.getValue(); },
            .setValue = [](Rml::String value) {
                getSettings().game.rupeeSlideDriftArrowColor.setValue(std::move(value));
                config::save();
            },
            .isDisabled = [] { return speedrun::isActive(); },
            .isModified = [] {
                const auto& setting = getSettings().game.rupeeSlideDriftArrowColor;
                return setting.getValue() != setting.getDefaultValue();
            },
            .presets = {"00ffff", "ffffff", "ff4040", "40ff40", "ffff40", "ff40ff"},
        });
        leftPane.register_control(driftArrowColor, rightPane, [](Pane& pane) {
            pane.clear();
            pane.add_text("Chooses the color of the 3D drift direction arrow.");
        });
    });
}

SettingsWindow::~SettingsWindow() {
    if (sActiveSettingsWindow == this) sActiveSettingsWindow = nullptr;
}

void SettingsWindow::update() {
    if (mPrelaunch && top_document() == this) {
        try_push_verification_modal(*this);
        try_push_language_unavailable_modal(*this);
    }

    Window::update();
}

void SettingsWindow::hide(bool close) {
    config::save();
    Window::hide(close);
}

}  // namespace dusk::ui
