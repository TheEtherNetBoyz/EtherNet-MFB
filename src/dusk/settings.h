#pragma once

#include <array>

#include "dusk/config_var.hpp"
#include "dusk/ui/controls.hpp"

namespace dusk {

using config::ConfigVar;
using config::ActionBindConfigVar;

enum class BloomMode : int {
    Off = 0,
    Classic = 1,
    Dusk = 2,
    Legacy = 3,
};

enum class DepthOfFieldMode : int {
    Off = 0,
    Classic = 1,
    Dusk = 2,
};

enum class Resampler : int {
    Bilinear = 0,
    Area = 1,
};

enum class GameLanguage : u8 {
    English = OS_LANGUAGE_ENGLISH,
    German = OS_LANGUAGE_GERMAN,
    French = OS_LANGUAGE_FRENCH,
    Spanish = OS_LANGUAGE_SPANISH,
    Italian = OS_LANGUAGE_ITALIAN,
    Japanese = 6,
};

enum class DiscVerificationState : u8 {
    Unknown = 0,
    Success,
    HashMismatch,
};

enum class GyroMode : u8 {
    Sensor = 0,
    Mouse = 1,
};

enum class AspectRatioMode : int {
    Off = 0,
    Ratio16x9 = 1,
    Ratio21x9 = 2,
    Ratio3x2 = 3,
};

enum class FrameInterpMode : u8 {
    Off = 0,
    Capped = 1,
    Unlimited = 2,
};

enum HotkeyModifier : int {
    HOTKEY_MOD_NONE = 0,
    HOTKEY_MOD_CTRL = 1 << 0,
    HOTKEY_MOD_SHIFT = 1 << 1,
    HOTKEY_MOD_ALT = 1 << 2,
};

enum class LetterboxMode : u8 {
    Off = 0,
    On = 1,
    GameplayOnly = 2,
    CutsceneOnly = 3,
};

enum class TouchTargeting : u8 {
    Hybrid = 0,
    Hold = 1,
    Switch = 2,
};

enum class MenuScaling : u8 {
    GameCube = 0,
    Wii = 1,
    Dusklight = 2,
};

enum class AlwaysGreatspinMode : u8 {
    OFF = 0,
    AFTER_SKILL = 1,
    ALWAYS = 2,
};

enum class MagicArmorMode : u8 {
    NORMAL = 0,
    ON_DAMAGE = 1,
    DOUBLE_DEFENSE = 2,
    INVINCIBLE = 3,
    COSMETIC = 4,
};

enum class DiscLoadingDelayMode : u8 {
    Off = 0,
    On = 1,
    Timed = 2,
};

enum class RupeeSlideOverlayMode : u8 {
    ImGui = 0,
    Native = 1,
    Both = 2,
};

enum class RupeeSlideMessagePosition : u8 {
    Normal = 0,
    TopLeft = 1,
    TopRight = 2,
    BottomLeft = 3,
    BottomCenter = 4,
    BottomRight = 5,
    Custom = 6,
};

enum class RupeeSlideDriftOverride : u8 {
    Off = 0,
    Forward = 1,
    Backward = 2,
    Left = 3,
    Right = 4,
    ForwardLeft = 5,
    ForwardRight = 6,
    BackwardLeft = 7,
    BackwardRight = 8,
    CustomAngle = 9,
};

enum class RupeeSlideDriftDistance : u8 {
    Stopped = 0,
    D0001 = 1,
    D0005 = 2,
    D001 = 3,
    D0025 = 4,
    D005 = 5,
    D01 = 6,
    D025 = 7,
    D05 = 8,
    D1 = 9,
    D25 = 10,
    D5 = 11,
    D1Unit = 12,
};

enum class RupeeSlidePickupAnimation : u8 {
    Vanilla = 0,
    Idle = 1,
    AttentionLeft = 2,
    AttentionRight = 3,
    AlternateGetItem = 4,
    SixSeven = 5,
    AlternateIdle = 6,
    Tired = 7,
    Crouch = 8,
    GuardLeft = 9,
    GuardRight = 10,
    SmallGuard = 11,
    TiredGuard = 12,
    DefensiveCrouch = 13,
    PushPullReady = 14,
    Crawl = 15,
    ServiceWait = 16,
    Carry = 17,
    Talk = 18,
    Holdout = 19,
    Sit = 20,
    Walk = 21,
    Run = 22,
    StepTurn = 23,
    FrontRoll = 24,
    Backflip = 25,
    Jump = 26,
    JumpLand = 27,
    ShieldAttack = 28,
    GuardBreak = 29,
    Push = 30,
    Pull = 31,
    Throw = 32,
    HeavyThrow = 33,
    LargePickup = 34,
    BoomerangCatch = 35,
    SlideForward = 36,
    SlideBackward = 37,
    GetItemStart = 38,
    TurnBack = 39,
    PickUp = 40,
    RollJump = 41,
    WaitWind = 42,
    BottleDrink = 43,
    BottlePour = 44,
    GrassWhistle = 45,
    HawkWait = 46,
    CowStroke = 47,
    Fall = 48,
    HeavyBoots = 49,
    SumoWait = 50,
    SumoWin = 51,
    SumoShiko = 52,
    IronBallWait = 53,
    CopyRodSwing = 54,
    AlternateWait = 55,
    GroundStun = 56,
    KeyCatch = 57,
    InsectWait = 58,
    TradeItemWait = 59,
    DemoKamae = 60,
    Dive = 61,
    Surprised = 62,
    LookDown = 63,
    SwimWait = 64,
    SideJumpLeft = 65,
    SideJumpRight = 66,
    BackJump = 67,
    RollCrash = 68,
    CrouchStart = 69,
    JumpStart = 70,
    CrawlStart = 71,
    PushLight = 72,
    PullLight = 73,
    SideRollLeft = 74,
    SideRollRight = 75,
    BottleOpen = 76,
    LanternSwing = 77,
    GrassWhistleStart = 78,
    HawkCatch = 79,
    Entrance = 80,
    Appearance = 81,
};

enum class RupeeSlideRupeeAttachment : u8 {
    Vanilla = 0,
    LeftHand = 1,
    RightHand = 2,
    Head = 3,
    World = 4,
};

enum class RupeeSlideRupeeModel : u8 {
    Original = 0,
    Green = 1,
    Blue = 2,
    Yellow = 3,
    Red = 4,
    Purple = 5,
    Orange = 6,
    Silver = 7,
};

enum class AudioOutputMode : u8 {
    StereoSpeakers = 0,
    StereoHeadphones = 1,   // spatial audio
    Surround6ch = 2,        // discrete 5.1
    Surround8ch = 3,        // discrete 7.1
};

namespace config {
template <>
struct ConfigEnumRange<BloomMode> {
    static constexpr auto min = BloomMode::Off;
    static constexpr auto max = BloomMode::Legacy;
};

template <>
struct ConfigEnumRange<DepthOfFieldMode> {
    static constexpr auto min = DepthOfFieldMode::Off;
    static constexpr auto max = DepthOfFieldMode::Dusk;
};

template <>
struct ConfigEnumRange<Resampler> {
    static constexpr auto min = Resampler::Bilinear;
    static constexpr auto max = Resampler::Area;
};

template <>
struct ConfigEnumRange<GameLanguage> {
    static constexpr auto min = GameLanguage::English;
    static constexpr auto max = GameLanguage::Japanese;
};

template <>
struct ConfigEnumRange<DiscVerificationState> {
    static constexpr auto min = DiscVerificationState::Unknown;
    static constexpr auto max = DiscVerificationState::HashMismatch;
};

template <>
struct ConfigEnumRange<GyroMode> {
    static constexpr auto min = GyroMode::Sensor;
    static constexpr auto max = GyroMode::Mouse;
};

template <>
struct ConfigEnumRange<AspectRatioMode> {
    static constexpr auto min = AspectRatioMode::Off;
    static constexpr auto max = AspectRatioMode::Ratio3x2;
};

template <>
struct ConfigEnumRange<FrameInterpMode> {
    static constexpr auto min = FrameInterpMode::Off;
    static constexpr auto max = FrameInterpMode::Unlimited;
};

template <>
struct ConfigEnumRange<LetterboxMode> {
    static constexpr auto min = LetterboxMode::Off;
    static constexpr auto max = LetterboxMode::CutsceneOnly;
};

template <>
struct ConfigEnumRange<TouchTargeting> {
    static constexpr auto min = TouchTargeting::Hybrid;
    static constexpr auto max = TouchTargeting::Switch;
};

template <>
struct ConfigEnumRange<MenuScaling> {
    static constexpr auto min = MenuScaling::GameCube;
    static constexpr auto max = MenuScaling::Dusklight;
};

template <>
struct ConfigEnumRange<AlwaysGreatspinMode> {
    static constexpr auto min = AlwaysGreatspinMode::OFF;
    static constexpr auto max = AlwaysGreatspinMode::ALWAYS;
};

template <>
struct ConfigEnumRange<MagicArmorMode> {
    static constexpr auto min = MagicArmorMode::NORMAL;
    static constexpr auto max = MagicArmorMode::COSMETIC;
};

template <>
struct ConfigEnumRange<DiscLoadingDelayMode> {
    static constexpr auto min = DiscLoadingDelayMode::Off;
    static constexpr auto max = DiscLoadingDelayMode::Timed;
};

template <>
struct ConfigEnumRange<RupeeSlideOverlayMode> {
    static constexpr auto min = RupeeSlideOverlayMode::ImGui;
    static constexpr auto max = RupeeSlideOverlayMode::Both;
};

template <>
struct ConfigEnumRange<RupeeSlideMessagePosition> {
    static constexpr auto min = RupeeSlideMessagePosition::Normal;
    static constexpr auto max = RupeeSlideMessagePosition::Custom;
};

template <>
struct ConfigEnumRange<RupeeSlideDriftOverride> {
    static constexpr auto min = RupeeSlideDriftOverride::Off;
    static constexpr auto max = RupeeSlideDriftOverride::CustomAngle;
};

template <>
struct ConfigEnumRange<RupeeSlideDriftDistance> {
    static constexpr auto min = RupeeSlideDriftDistance::Stopped;
    static constexpr auto max = RupeeSlideDriftDistance::D1Unit;
};

template <>
struct ConfigEnumRange<RupeeSlidePickupAnimation> {
    static constexpr auto min = RupeeSlidePickupAnimation::Vanilla;
    static constexpr auto max = RupeeSlidePickupAnimation::Appearance;
};

template <>
struct ConfigEnumRange<RupeeSlideRupeeAttachment> {
    static constexpr auto min = RupeeSlideRupeeAttachment::Vanilla;
    static constexpr auto max = RupeeSlideRupeeAttachment::World;
};

template <>
struct ConfigEnumRange<AudioOutputMode> {
    static constexpr auto min = AudioOutputMode::StereoSpeakers;
    static constexpr auto max = AudioOutputMode::Surround8ch;
};

template <>
struct ConfigValueTraits<ui::ControlLayout> {
    static constexpr bool enabled = true;
};
}  // namespace config

// Persistent user settings

struct UserSettings {
    struct HotkeyBinding {
        ConfigVar<int> key;
        ConfigVar<int> modifiers;
        ConfigVar<int> controllerButton;
    };

    // Program settings

    struct {
        // Video
        ConfigVar<bool> enableFullscreen;
        ConfigVar<bool> enableVsync;
        ConfigVar<bool> lockAspectRatio;
        ConfigVar<AspectRatioMode> forcedAspectRatio;
        ConfigVar<bool> enableFpsOverlay;
        ConfigVar<int> fpsOverlayCorner;
        ConfigVar<int> maxFrameRate;
        ConfigVar<bool> rememberWindowSize;
        ConfigVar<int> lastWindowWidth;
        ConfigVar<int> lastWindowHeight;
        ConfigVar<int> uiScale;
    } video;

    struct {
        ConfigVar<std::string> settingsFavorites;
        ConfigVar<int> menuWidthDp;
        ConfigVar<int> menuHeightDp;
        ConfigVar<bool> menuSizeCustomized;
    } ui;

    struct {
        // Audio
        ConfigVar<AudioOutputMode> outputMode;
        ConfigVar<int> masterVolume;
        ConfigVar<int> mainMusicVolume;
        ConfigVar<int> subMusicVolume;
        ConfigVar<int> soundEffectsVolume;
        ConfigVar<int> fanfareVolume;
        ConfigVar<bool> enableReverb;
        ConfigVar<bool> menuSounds;
    } audio;

    // Game settings

    struct {
        ConfigVar<GameLanguage> language;

        // QoL
        ConfigVar<bool> enableQuickTransform;
        ConfigVar<bool> fixedQuickTransform;
        ConfigVar<bool> humanMidnaWarp;
        ConfigVar<bool> hideTvSettingsScreen;
        ConfigVar<bool> biggerWallets;
        ConfigVar<bool> noReturnRupees;
        ConfigVar<bool> disableRupeeCutscenes;
        ConfigVar<bool> skipAllCutscenes;
        ConfigVar<bool> fastTransitions;
        ConfigVar<bool> noSwordRecoil;
        ConfigVar<int> damageMultiplier;
        ConfigVar<bool> noHeartDrops;
        ConfigVar<bool> instantDeath;
        ConfigVar<bool> fastClimbing;
        ConfigVar<bool> noMissClimbing;
        ConfigVar<bool> fastTears;
        ConfigVar<bool> no2ndFishForCat;
        ConfigVar<bool> enableFastLoads;
        ConfigVar<bool> enableInstaLoads;
        ConfigVar<DiscLoadingDelayMode> discLoadingDelayMode;
        ConfigVar<int> discLoadingDelaySeconds;
        ConfigVar<bool> theEtherNetBoyzExperience;
        ConfigVar<bool> instantMovement;
        ConfigVar<bool> buttonFishing;
        ConfigVar<bool> instantSaves;
        ConfigVar<bool> instantText;
        ConfigVar<bool> holdToMash;
        ConfigVar<bool> sunsSong;
        ConfigVar<bool> autoSave;
        ConfigVar<bool> enhancedMapMenus;
        ConfigVar<bool> aimingReticle;
        ConfigVar<bool> noHitStun;

        // Preferences
        ConfigVar<bool> enableMirrorMode;
        ConfigVar<bool> minimalHUD;
        ConfigVar<float> hudScale;
        ConfigVar<bool> pauseOnFocusLost;
        ConfigVar<bool> enableLinkDollRotation;
        ConfigVar<bool> enableAchievementToasts;
        ConfigVar<bool> enableControllerToasts;
        ConfigVar<bool> enableDiscordPresence;
        ConfigVar<MenuScaling> menuScalingMode;
        ConfigVar<bool> noActorDistanceCull;

        // Graphics
        ConfigVar<BloomMode> bloomMode;
        ConfigVar<float> bloomMultiplier;
        ConfigVar<DepthOfFieldMode> depthOfFieldMode;
        ConfigVar<bool> disableWaterRefraction;
        ConfigVar<bool> enableTextureReplacements;
        ConfigVar<FrameInterpMode> enableFrameInterpolation;
        ConfigVar<int> frameRateLimit;
        ConfigVar<bool> lowLatencyPresentation;
        ConfigVar<int> internalResolutionScale;
        ConfigVar<int> shadowResolutionMultiplier;
        ConfigVar<Resampler> resampler;
        ConfigVar<bool> enableMapBackground;
        ConfigVar<bool> disableCutscenePillarboxing;
        ConfigVar<LetterboxMode> disableLetterboxing;
        ConfigVar<bool> enableHighQualityMinimapTextures;
        ConfigVar<bool> forceTwilightVisuals;

        // Audio
        ConfigVar<bool> noLowHpSound;
        ConfigVar<bool> midnasLamentNonStop;

        // Input
        ConfigVar<bool> enableGyroAim;
        ConfigVar<bool> enableGyroRollgoal;
        ConfigVar<float> gyroSensitivityX;
        ConfigVar<float> gyroSensitivityY;
        ConfigVar<float> gyroSensitivityRollgoal;
        ConfigVar<float> gyroSmoothing;
        ConfigVar<float> gyroDeadband;
        ConfigVar<bool> gyroInvertPitch;
        ConfigVar<bool> gyroInvertYaw;
        ConfigVar<bool> enableMouseCamera;
        ConfigVar<bool> enableMouseAim;
        ConfigVar<float> mouseAimSensitivity;
        ConfigVar<float> mouseCameraSensitivity;
        ConfigVar<bool> invertMouseY;
        ConfigVar<bool> freeCamera;
        ConfigVar<bool> enableTouchControls;
        ConfigVar<TouchTargeting> touchTargeting;
        ConfigVar<bool> enableMenuPointer;
        ConfigVar<ui::ControlLayout> touchControlsLayout;
        ConfigVar<bool> invertCameraXAxis;
        ConfigVar<bool> invertCameraYAxis;
        ConfigVar<bool> invertFirstPersonXAxis;
        ConfigVar<bool> invertFirstPersonYAxis;
        ConfigVar<bool> invertAirSwimX;
        ConfigVar<bool> invertAirSwimY;
        ConfigVar<float> freeCameraSensitivity;
        ConfigVar<bool> enableCameraSpeedControls;
        ConfigVar<float> aimingCameraSensitivityLevel;
        ConfigVar<float> freeCameraSensitivityLevel;
        ConfigVar<float> regularCameraSensitivityLevel;
        ConfigVar<float> freeCameraXSensitivity;
        ConfigVar<float> freeCameraYSensitivity;
        ConfigVar<float> touchCameraXSensitivity;
        ConfigVar<float> touchCameraYSensitivity;
        ConfigVar<bool> debugFlyCam;
        ConfigVar<bool> debugFlyCamLockEvents;
        ConfigVar<bool> allowBackgroundInput;
        ConfigVar<bool> cutsceneInputBuffering;
        ConfigVar<int> inputLagMs;
        std::array<ConfigVar<bool>, 4> enableLED;
        ConfigVar<bool> swapDirectSelect;

        // Cheats
        ConfigVar<bool> infiniteHearts;
        ConfigVar<bool> infiniteArrows;
        ConfigVar<bool> infiniteSeeds;
        ConfigVar<bool> infiniteBombs;
        ConfigVar<bool> infiniteOil;
        ConfigVar<bool> infiniteOxygen;
        ConfigVar<bool> infiniteRupees;
        ConfigVar<bool> enableIndefiniteItemDrops;
        ConfigVar<bool> moonJump;
        ConfigVar<bool> superClawshot;
        ConfigVar<AlwaysGreatspinMode> alwaysGreatspin;
        ConfigVar<bool> enableFastIronBoots;
        ConfigVar<bool> canTransformAnywhere;
        ConfigVar<bool> fastRoll;
        ConfigVar<bool> fastSpinner;
        ConfigVar<MagicArmorMode> armorRupeeDrain;
        ConfigVar<bool> invincibleEnemies;
        ConfigVar<bool> transformWithoutShadowCrystal;
        ConfigVar<bool> easyQuickSpin;
        ConfigVar<bool> infiniteEponaStamina;

        // Technical
        ConfigVar<bool> restoreWiiGlitches;
        ConfigVar<bool> usePpcFastInvSqrt;

        // Controls
        ConfigVar<bool> enableTurboKeybind;
        ConfigVar<bool> turboToggleMode;
        ConfigVar<bool> enableResetKeybind;

        // Tools
        ConfigVar<bool> speedrunMode;
        ConfigVar<bool> liveSplitEnabled;
        ConfigVar<bool> showSpeedrunRTATimer;
        ConfigVar<bool> moveLink;
        ConfigVar<bool> teleportLink;
        ConfigVar<float> rupeeSlidePositionX;
        ConfigVar<float> rupeeSlidePositionY;
        ConfigVar<float> rupeeSlidePositionZ;
        ConfigVar<int> rupeeSlideAngleY;
        ConfigVar<std::string> rupeeSlideStage;
        ConfigVar<int> rupeeSlideRoom;
        ConfigVar<int> rupeeSlideLayer;
        ConfigVar<bool> rupeeSlidePositionValid;
        ConfigVar<RupeeSlideOverlayMode> rupeeSlideOverlayMode;
        ConfigVar<int> rupeeSlideOverlayOffsetX;
        ConfigVar<int> rupeeSlideOverlayOffsetY;
        ConfigVar<int> rupeeSlideDriftDecimalPlaces;
        ConfigVar<bool> rupeeSlideShowDriftComponents;
        ConfigVar<RupeeSlideOverlayMode> rupeeSlideCalculatorOverlayMode;
        ConfigVar<bool> rupeeSlideCalculatorOverlayVisible;
        ConfigVar<RupeeSlideMessagePosition> rupeeSlideMessagePosition;
        ConfigVar<bool> rupeeSlideFullWidthTextBox;
        ConfigVar<float> rupeeSlideMessageX;
        ConfigVar<float> rupeeSlideMessageY;
        ConfigVar<RupeeSlideDriftOverride> rupeeSlideDriftOverride;
        ConfigVar<int> rupeeSlideDriftAngle;
        ConfigVar<bool> rupeeSlideCustomDriftSpeedEnabled;
        ConfigVar<RupeeSlideDriftDistance> rupeeSlideDriftDistance;
        ConfigVar<RupeeSlidePickupAnimation> rupeeSlidePickupAnimation;
        ConfigVar<int> rupeeSlideSixSevenSpeed;
        ConfigVar<bool> rupeeSlideSixSevenClassic;
        ConfigVar<bool> rupeeSlideRupeeTransformEnabled;
        ConfigVar<RupeeSlideRupeeModel> rupeeSlideRupeeModel;
        ConfigVar<RupeeSlideRupeeAttachment> rupeeSlideRupeeAttachment;
        ConfigVar<int> rupeeSlideRupeeOffsetX;
        ConfigVar<int> rupeeSlideRupeeOffsetY;
        ConfigVar<int> rupeeSlideRupeeOffsetZ;
        ConfigVar<int> rupeeSlideRupeeRotationX;
        ConfigVar<int> rupeeSlideRupeeRotationY;
        ConfigVar<int> rupeeSlideRupeeRotationZ;
        ConfigVar<int> rupeeSlideRupeeScale;
        ConfigVar<bool> rupeeSlideRupeeDuplicateEnabled;
        ConfigVar<RupeeSlideRupeeModel> rupeeSlideRupeeDuplicateModel;
        ConfigVar<RupeeSlideRupeeAttachment> rupeeSlideRupeeDuplicateAttachment;
        ConfigVar<int> rupeeSlideRupeeDuplicateOffsetX;
        ConfigVar<int> rupeeSlideRupeeDuplicateOffsetY;
        ConfigVar<int> rupeeSlideRupeeDuplicateOffsetZ;
        ConfigVar<int> rupeeSlideRupeeDuplicateRotationX;
        ConfigVar<int> rupeeSlideRupeeDuplicateRotationY;
        ConfigVar<int> rupeeSlideRupeeDuplicateRotationZ;
        ConfigVar<int> rupeeSlideRupeeDuplicateScale;
        ConfigVar<bool> rupeeSlideDriftHop;
        ConfigVar<bool> rupeeSlideVanillaAngleCorrection;
        ConfigVar<bool> showRupeeSlideDriftArrow;
        ConfigVar<int> rupeeSlideDriftArrowThickness;
        ConfigVar<std::string> rupeeSlideDriftArrowColor;
        ConfigVar<bool> enableMoveLinkCombo;
        ConfigVar<bool> enableTeleportCombo;
        ConfigVar<bool> areaReload;
        ConfigVar<bool> gorgeVoidChecker;
        ConfigVar<bool> recordingMode;
        ConfigVar<bool> removeQuestMapMarkers;
        ConfigVar<bool> showInputViewer;
        ConfigVar<bool> showInputViewerGyro;
        ConfigVar<bool> nativeInputViewer;
        ConfigVar<bool> nativeLinkDebugInfo;
        // When true, the practice-tools menu renders natively (J2D/GX), which
        // scales with resolution but is controller-only. When false, it uses
        // the imgui menu (mouse-capable).
        ConfigVar<bool> nativePracticeMenu;

        ConfigVar<std::string> lastSelectedGameModeId;
    } game;

    struct {
        ConfigVar<std::string> isoPath;
        ConfigVar<DiscVerificationState> isoVerification;
        ConfigVar<std::string> graphicsBackend;
        ConfigVar<bool> skipPreLaunchUI;
        ConfigVar<bool> showPipelineCompilation;
        ConfigVar<bool> wasPresetChosen;
        ConfigVar<bool> checkForUpdates;
        ConfigVar<bool> checkForModUpdates;
        ConfigVar<int> cardFileType;
        ConfigVar<bool> enableAdvancedSettings;
    } backend;

    struct {
        HotkeyBinding toggleImGuiMenu;
        HotkeyBinding toggleThirtyFps;
        HotkeyBinding turboSpeed;
        HotkeyBinding toggleFullscreen;
        HotkeyBinding hideShowImGuiMenu;
        HotkeyBinding processManagement;
        HotkeyBinding debugOverlay;
        HotkeyBinding heapViewer;
        HotkeyBinding playerInfo;
        HotkeyBinding saveEditor;
        HotkeyBinding stateShare;
        HotkeyBinding debugCamera;
        HotkeyBinding captureCameraKeyframe;
        HotkeyBinding audioDebug;
        HotkeyBinding useTexturePack;
        HotkeyBinding gyroAim;
        HotkeyBinding showInputViewer;
        HotkeyBinding moveLink;
        HotkeyBinding cycleBloomMode;
        HotkeyBinding toggleDiscLoadingDelay;
    } hotkeys;

    // Arrays of size 4 for 4 ports
    struct {
        std::array<ActionBindConfigVar, 4> firstPersonCamera;
        std::array<ActionBindConfigVar, 4> callMidna;
        std::array<ActionBindConfigVar, 4> openMapScreen;
        std::array<ActionBindConfigVar, 4> toggleMinimap;
        std::array<ActionBindConfigVar, 4> openDusklightMenu;
        std::array<ActionBindConfigVar, 4> turboSpeedButton;
    } actionBindings;
};

UserSettings& getSettings();

void registerSettings();

void applyInternalResolutionScale(int scale);
void applyResampler(Resampler resampler);

inline bool isLetterboxingDisabled(bool inCutscene) {
    const auto mode = getSettings().game.disableLetterboxing.getValue();
    return mode == LetterboxMode::On ||
           (mode == LetterboxMode::CutsceneOnly && inCutscene) ||
           (mode == LetterboxMode::GameplayOnly && !inCutscene);
}

// Transient settings

struct CollisionViewSettings {
    bool enableTerrainView;
    bool enableWireframe;
    bool enableAtView;
    bool enableTgView;
    bool enableCoView;
    float terrainViewOpacity;
    float colliderViewOpacity;
    float drawRange;
};

struct TriggerViewSettings {
    bool loadZones;
    bool eventAreas;
    bool switchAreas;
    bool eventTags;
    bool midnaStops;
    bool twilightGates;
    bool checkpoints;
    bool paths;
    bool transformDists;
    bool attentionDists;
    bool purpleMistAvoid;
    bool leevers;
    float opacity;
};

struct TransientSettings {
    CollisionViewSettings collisionView;
    TriggerViewSettings triggerView;
    bool skipFrameRateLimit;
    bool forceThirtyFpsLimit;
    bool turboMode;
    bool moveLinkActive;
    bool stateShareLoadActive;
    bool practiceMenuInputCapture;
};

TransientSettings& getTransientSettings();

void updateDiscLoadingDelay();
void toggleDiscLoadingDelay();

}  // namespace dusk
