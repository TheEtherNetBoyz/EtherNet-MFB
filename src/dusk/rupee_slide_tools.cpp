#include "f_op/f_op_actor_mng.h"
#include "f_op/f_op_camera_mng.h"
#include "SSystem/SComponent/c_xyz.h"
#include "SSystem/SComponent/c_phase.h"
#include "d/actor/d_a_alink.h"
#include "d/d_bg_s.h"
#include "d/d_bg_w.h"
#include "d/d_camera.h"
#include "d/d_com_inf_game.h"

#include "imgui.h"
#include "dusk/imgui/ImGuiConfig.hpp"
#include "dusk/imgui/ImGuiConsole.hpp"
#include "dusk/imgui/ImGuiMenuTools.hpp"
#include "dusk/detached_camera.h"
#include "dusk/game_clock.h"
#include "dusk/io.hpp"
#include "dusk/load_position_overlay.hpp"
#include "dusk/main.h"
#include "dusk/rupee_slide_tools.hpp"
#include "dusk/settings.h"
#include "dusk/ui/ui.hpp"
#include "m_Do/m_Do_controller_pad.h"

#include "JSystem/JKernel/JKRHeap.h"
#include "nlohmann/json.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <optional>
#include <string>

namespace dusk {
    namespace {
        constexpr float kSupportPlatformHalfSize = 250.0f;
        constexpr float kRaiseLinkOffset = 5.0f;
        constexpr u32 kRepeatableGreenRupeeParams = 0x0000FF00;
        constexpr int kSlideMinCameraFrames = 12;
        constexpr int kSlideStableFrames = 4;
        constexpr int kSlideMaxCameraFrames = 120;
        constexpr int kSlideWaitTimeoutFrames = 300;
        constexpr int kSlideBlockedNoticeFrames = 5;
        constexpr int kSlideRecordingVersion = 1;

        struct RelativeCameraFrame {
            cXyz centerOffset;
            cXyz eyeOffset;
            cXyz up = cXyz(0.0f, 1.0f, 0.0f);
            f32 fovy = 50.0f;
            cSAngle bank;
        };

        enum class RupeeSlidePhase {
            Idle,
            CaptureWaiting,
            ReplayWaiting,
        };

        struct RupeeSlideState {
            RupeeSlidePhase phase = RupeeSlidePhase::Idle;
            RelativeCameraFrame initialCamera;
            std::array<RelativeCameraFrame, kSlideMaxCameraFrames> presentationCamera;
            cXyz replayPosition;
            s16 replayStartAngle = 0;
            int waitFrames = 0;
            int presentationFrames = 0;
            int recordedCameraFrames = 0;
            int stableCameraFrames = 0;
            bool snapshotValid = false;
            bool cameraMoved = false;
            // Set once a held combo has been acted on, so it needs a release before it can run again.
            bool aComboLatched = false;
            bool bComboLatched = false;
            // The rupee this tool spawned. Other pickups of the same type belong to the game.
            fpc_ProcID rupeeId = fpcM_ERROR_PROCESS_ID_e;
            int blockedFrames = 0;
            const char* shownBlockReason = nullptr;
            bool persistenceLoaded = false;
            std::uint64_t persistenceSequence = 0;
        };

        struct SupportPlatformDzb {
            cBgD_t header;
            cBgD_Vtx_t vertices[4];
            cBgD_Tri_t triangles[2];
            cBgD_Blk_t blocks[1];
            cBgD_Tree_t trees[1];
            cBgD_Grp_t groups[1];
            cBgD_Ti_t info[1];
            char name[16];
        };

        bool s_supportPlatformEnabled = false;
        cXyz s_supportPlatformCenter;
        daAlink_c* s_supportPlatformPlayer = nullptr;
        SupportPlatformDzb s_supportPlatformDzb{};
        dBgW* s_supportPlatformBg = nullptr;
        RupeeSlideState s_rupeeSlide;

        struct DriftOverrideState {
            bool getAwaitActive = false;
            bool frameValid = false;
            bool loopArmed = false;
            float previousFrame = 0.0f;
            cXyz loopStart;
            cXyz previousPosition;
        };

        DriftOverrideState s_driftOverride;

        struct PickupAnimationSwapState {
            bool wasPickupActive = false;
        };

        PickupAnimationSwapState s_pickupAnimationSwap;
        request_of_phase_process_class s_sumouAnimationPhase{};
        bool s_sumouAnimationsReady = false;

        bool isSumouPickupAnimation(RupeeSlidePickupAnimation animation) {
            return animation == RupeeSlidePickupAnimation::SumoWait ||
                   animation == RupeeSlidePickupAnimation::SumoWin ||
                   animation == RupeeSlidePickupAnimation::SumoShiko;
        }

        daAlink_c::daAlink_ANM getRupeeSlidePickupAnimation(
            RupeeSlidePickupAnimation animation) {
            switch (animation) {
            case RupeeSlidePickupAnimation::Idle:
                return daAlink_c::ANM_WAIT;
            case RupeeSlidePickupAnimation::AttentionLeft:
                return daAlink_c::ANM_ATN_WAIT_LEFT;
            case RupeeSlidePickupAnimation::AttentionRight:
                return daAlink_c::ANM_ATN_WAIT_RIGHT;
            case RupeeSlidePickupAnimation::AlternateGetItem:
                return daAlink_c::ANM_GET_A_WAIT2;
            case RupeeSlidePickupAnimation::SixSeven:
                return daAlink_c::ANM_GET_A_WAIT;
            case RupeeSlidePickupAnimation::AlternateIdle:
                return daAlink_c::ANM_WAIT_B;
            case RupeeSlidePickupAnimation::Tired:
                return daAlink_c::ANM_WAIT_TIRED;
            case RupeeSlidePickupAnimation::Crouch:
                return daAlink_c::ANM_CROUCH;
            case RupeeSlidePickupAnimation::GuardLeft:
                return daAlink_c::ANM_GUARD_LEFT;
            case RupeeSlidePickupAnimation::GuardRight:
                return daAlink_c::ANM_GUARD_RIGHT;
            case RupeeSlidePickupAnimation::SmallGuard:
                return daAlink_c::ANM_SMALL_GUARD;
            case RupeeSlidePickupAnimation::TiredGuard:
                return daAlink_c::ANM_SMALL_GUARD_TIRED;
            case RupeeSlidePickupAnimation::DefensiveCrouch:
                return daAlink_c::ANM_CROUCH_DEF;
            case RupeeSlidePickupAnimation::PushPullReady:
                return daAlink_c::ANM_WAIT_PUSH_PULL;
            case RupeeSlidePickupAnimation::Crawl:
                return daAlink_c::ANM_CRAWL;
            case RupeeSlidePickupAnimation::ServiceWait:
                return daAlink_c::ANM_SERVICE_WAIT;
            case RupeeSlidePickupAnimation::Carry:
                return daAlink_c::ANM_CARRY;
            case RupeeSlidePickupAnimation::Talk:
                return daAlink_c::ANM_TALK;
            case RupeeSlidePickupAnimation::Holdout:
                return daAlink_c::ANM_GET_HOLDOUT;
            case RupeeSlidePickupAnimation::Sit:
                return daAlink_c::ANM_WAIT_SIT;
            case RupeeSlidePickupAnimation::Walk: return daAlink_c::ANM_WALK;
            case RupeeSlidePickupAnimation::Run: return daAlink_c::ANM_RUN;
            case RupeeSlidePickupAnimation::StepTurn: return daAlink_c::ANM_STEP_TURN;
            case RupeeSlidePickupAnimation::FrontRoll: return daAlink_c::ANM_FRONT_ROLL;
            case RupeeSlidePickupAnimation::Backflip: return daAlink_c::ANM_BACKFLIP;
            case RupeeSlidePickupAnimation::Jump: return daAlink_c::ANM_JUMP;
            case RupeeSlidePickupAnimation::JumpLand: return daAlink_c::ANM_JUMP_LAND;
            case RupeeSlidePickupAnimation::ShieldAttack: return daAlink_c::ANM_SHIELD_ATTACK;
            case RupeeSlidePickupAnimation::GuardBreak: return daAlink_c::ANM_GUARD_BREAK;
            case RupeeSlidePickupAnimation::Push: return daAlink_c::ANM_PUSH;
            case RupeeSlidePickupAnimation::Pull: return daAlink_c::ANM_PULL;
            case RupeeSlidePickupAnimation::Throw: return daAlink_c::ANM_THROW;
            case RupeeSlidePickupAnimation::HeavyThrow: return daAlink_c::ANM_THROW_HEAVY;
            case RupeeSlidePickupAnimation::LargePickup:
                return daAlink_c::ANM_PICK_UP_LARGE;
            case RupeeSlidePickupAnimation::BoomerangCatch:
                return daAlink_c::ANM_BOOMERANG_CATCH;
            case RupeeSlidePickupAnimation::SlideForward:
                return daAlink_c::ANM_SLIDE_FORWARD;
            case RupeeSlidePickupAnimation::SlideBackward:
                return daAlink_c::ANM_SLIDE_BACKWARD;
            case RupeeSlidePickupAnimation::GetItemStart: return daAlink_c::ANM_GET_A;
            case RupeeSlidePickupAnimation::TurnBack: return daAlink_c::ANM_TURN_BACK;
            case RupeeSlidePickupAnimation::PickUp: return daAlink_c::ANM_PICK_UP;
            case RupeeSlidePickupAnimation::RollJump: return daAlink_c::ANM_ROLL_JUMP;
            case RupeeSlidePickupAnimation::WaitWind: return daAlink_c::ANM_WAIT_WIND;
            case RupeeSlidePickupAnimation::BottleDrink: return daAlink_c::ANM_BOTTLE_DRINK;
            case RupeeSlidePickupAnimation::BottlePour: return daAlink_c::ANM_BOTTLE_POUR;
            case RupeeSlidePickupAnimation::GrassWhistle:
                return daAlink_c::ANM_GRASS_WHISTLE_PLAY;
            case RupeeSlidePickupAnimation::HawkWait: return daAlink_c::ANM_HAWK_WAIT;
            case RupeeSlidePickupAnimation::CowStroke: return daAlink_c::ANM_COW_STROKE;
            case RupeeSlidePickupAnimation::Fall: return daAlink_c::ANM_FALL;
            case RupeeSlidePickupAnimation::HeavyBoots:
                return daAlink_c::ANM_HVY_BOOTS_PUT_ON;
            case RupeeSlidePickupAnimation::SumoWait:
                return daAlink_c::ANM_SUMOU_FIGHT_WAIT;
            case RupeeSlidePickupAnimation::SumoWin: return daAlink_c::ANM_SUMOU_WIN;
            case RupeeSlidePickupAnimation::SumoShiko: return daAlink_c::ANM_SUMOU_SHIKO;
            case RupeeSlidePickupAnimation::IronBallWait: return daAlink_c::ANM_IRONBALL_WAIT;
            case RupeeSlidePickupAnimation::CopyRodSwing: return daAlink_c::ANM_COPYROD_SWING;
            case RupeeSlidePickupAnimation::AlternateWait: return daAlink_c::ANM_WAIT_F;
            case RupeeSlidePickupAnimation::GroundStun: return daAlink_c::ANM_ELEC_STUN_GND;
            case RupeeSlidePickupAnimation::KeyCatch: return daAlink_c::ANM_KEY_CATCH;
            case RupeeSlidePickupAnimation::InsectWait: return daAlink_c::ANM_WAIT_INSECT;
            case RupeeSlidePickupAnimation::TradeItemWait:
                return daAlink_c::ANM_TRADE_ITEM_WAIT;
            case RupeeSlidePickupAnimation::DemoKamae: return daAlink_c::ANM_DEMO_KAMAE;
            case RupeeSlidePickupAnimation::Dive: return daAlink_c::ANM_DIVE;
            case RupeeSlidePickupAnimation::Surprised: return daAlink_c::ANM_ODOROKU;
            case RupeeSlidePickupAnimation::LookDown: return daAlink_c::ANM_ASHIMOTO;
            case RupeeSlidePickupAnimation::SwimWait: return daAlink_c::ANM_SWIM_WAIT;
            case RupeeSlidePickupAnimation::SideJumpLeft: return daAlink_c::ANM_SIDE_JUMP_LEFT;
            case RupeeSlidePickupAnimation::SideJumpRight: return daAlink_c::ANM_SIDE_JUMP_RIGHT;
            case RupeeSlidePickupAnimation::BackJump: return daAlink_c::ANM_BACK_JUMP;
            case RupeeSlidePickupAnimation::RollCrash: return daAlink_c::ANM_ROLL_CRASH;
            case RupeeSlidePickupAnimation::CrouchStart: return daAlink_c::ANM_CROUCH_START;
            case RupeeSlidePickupAnimation::JumpStart: return daAlink_c::ANM_JUMP_START;
            case RupeeSlidePickupAnimation::CrawlStart: return daAlink_c::ANM_CRAWL_START;
            case RupeeSlidePickupAnimation::PushLight: return daAlink_c::ANM_PUSH_LIGHT;
            case RupeeSlidePickupAnimation::PullLight: return daAlink_c::ANM_PULL_LIGHT;
            case RupeeSlidePickupAnimation::SideRollLeft: return daAlink_c::ANM_SIDE_ROLL_LEFT;
            case RupeeSlidePickupAnimation::SideRollRight: return daAlink_c::ANM_SIDE_ROLL_RIGHT;
            case RupeeSlidePickupAnimation::BottleOpen: return daAlink_c::ANM_BOTTLE_OPEN;
            case RupeeSlidePickupAnimation::LanternSwing: return daAlink_c::ANM_LANTERN_SWING;
            case RupeeSlidePickupAnimation::GrassWhistleStart: return daAlink_c::ANM_GRASS_WHISTLE_START;
            case RupeeSlidePickupAnimation::HawkCatch: return daAlink_c::ANM_HAWK_CATCH;
            case RupeeSlidePickupAnimation::Entrance: return daAlink_c::ANM_ENTRANCE;
            case RupeeSlidePickupAnimation::Appearance: return daAlink_c::ANM_APPEARANCE;
            case RupeeSlidePickupAnimation::Vanilla:
                return daAlink_c::ANM_GET_A_WAIT;
            }
            return daAlink_c::ANM_GET_A_WAIT;
        }

        void updatePickupAnimationHotSwap(daAlink_c* player) {
            static bool initialized = false;
            static RupeeSlidePickupAnimation previous = RupeeSlidePickupAnimation::Vanilla;
            const auto selected = getSettings().game.rupeeSlidePickupAnimation.getValue();
            bool sumouArchiveBecameReady = false;
            if (isSumouPickupAnimation(selected) && !s_sumouAnimationsReady) {
                const cPhs_Step phase = dComIfG_resLoad(&s_sumouAnimationPhase, "alSumou");
                if (phase == cPhs_COMPLEATE_e) {
                    s_sumouAnimationsReady = true;
                    sumouArchiveBecameReady = true;
                }
            }
            const bool pickupActive = player != nullptr && dComIfGp_event_runCheck() &&
                                      player->checkGetItemMode() && !player->checkWolf();
            if (!initialized) {
                previous = selected;
                initialized = true;
            }

            const bool enteredPickup = pickupActive && !s_pickupAnimationSwap.wasPickupActive;
            const bool selectionChanged = selected != previous;
            if (player != nullptr && pickupActive &&
                (enteredPickup || selectionChanged || sumouArchiveBecameReady) &&
                selected != RupeeSlidePickupAnimation::Vanilla &&
                (!isSumouPickupAnimation(selected) || s_sumouAnimationsReady))
            {
                const cXyz currentPosition = player->current.pos;
                if ((selectionChanged && !enteredPickup) || sumouArchiveBecameReady) {
                    const cXyz velocity = player->speed;
                    player->setSingleAnimeBase(getRupeeSlidePickupAnimation(selected));
                    player->current.pos = currentPosition;
                    player->old.pos = currentPosition;
                    player->speed = velocity;
                }
                s_driftOverride = {};
            }

            previous = selected;

            if (player != nullptr && pickupActive &&
                selected != RupeeSlidePickupAnimation::Vanilla)
            {
                // Link's player update exposes the exact world-space displacement contributed by
                // the animation root in these fields. Remove only that contribution every frame.
                // The slide's own movement, drift override, velocity, and collision displacement
                // remain untouched, so motion continues normally while the pose stays anchored.
                player->current.pos.x -= player->field_0x3464;
                player->current.pos.z -= player->field_0x3468;
            }
            s_pickupAnimationSwap.wasPickupActive = pickupActive;
        }

        bool isRupeeSlideHoldAnimationActive(const daAlink_c* player) {
            if (player == nullptr) {
                return false;
            }
            const auto selected = getSettings().game.rupeeSlidePickupAnimation.getValue();
            if (selected == RupeeSlidePickupAnimation::Vanilla ||
                selected == RupeeSlidePickupAnimation::SixSeven)
            {
                return player->checkAnyUnderAnime(dRes_ID_ALANM_BCK_GETAWAIT_e);
            }
            return player->checkUnderMove0BckNoArc(getRupeeSlidePickupAnimation(selected));
        }

        float customDriftDistance(RupeeSlideDriftDistance distance) {
            switch (distance) {
            case RupeeSlideDriftDistance::Stopped: return 0.0f;
            case RupeeSlideDriftDistance::D0001: return 0.0001f;
            case RupeeSlideDriftDistance::D0005: return 0.0005f;
            case RupeeSlideDriftDistance::D001: return 0.001f;
            case RupeeSlideDriftDistance::D0025: return 0.0025f;
            case RupeeSlideDriftDistance::D005: return 0.005f;
            case RupeeSlideDriftDistance::D01: return 0.01f;
            case RupeeSlideDriftDistance::D025: return 0.025f;
            case RupeeSlideDriftDistance::D05: return 0.05f;
            case RupeeSlideDriftDistance::D1: return 0.1f;
            case RupeeSlideDriftDistance::D25: return 0.25f;
            case RupeeSlideDriftDistance::D5: return 0.5f;
            case RupeeSlideDriftDistance::D1Unit: return 1.0f;
            }
            return 0.01f;
        }

        s16 getDriftTargetAngle(daAlink_c* player, RupeeSlideDriftOverride mode) {
            s16 targetAngle = player != nullptr ? player->shape_angle.y : 0;
            if (dCamera_c* camera = dCam_getBody(); camera != nullptr) {
                const cXyz eye = camera->Eye();
                const cXyz center = camera->Center();
                const float cameraDx = center.x - eye.x;
                const float cameraDz = center.z - eye.z;
                if (std::fabs(cameraDx) > 0.000001f || std::fabs(cameraDz) > 0.000001f) {
                    targetAngle = cM_atan2s(cameraDx, cameraDz);
                }
            }

            switch (mode) {
            case RupeeSlideDriftOverride::Backward: break;
            case RupeeSlideDriftOverride::Left:
                targetAngle = static_cast<s16>(targetAngle + 0x4000);
                break;
            case RupeeSlideDriftOverride::Right:
                targetAngle = static_cast<s16>(targetAngle - 0x4000);
                break;
            case RupeeSlideDriftOverride::ForwardLeft:
                targetAngle = static_cast<s16>(targetAngle + 0x6000);
                break;
            case RupeeSlideDriftOverride::ForwardRight:
                targetAngle = static_cast<s16>(targetAngle - 0x6000);
                break;
            case RupeeSlideDriftOverride::BackwardLeft:
                targetAngle = static_cast<s16>(targetAngle + 0x2000);
                break;
            case RupeeSlideDriftOverride::BackwardRight:
                targetAngle = static_cast<s16>(targetAngle - 0x2000);
                break;
            case RupeeSlideDriftOverride::Forward:
                targetAngle = static_cast<s16>(targetAngle + 0x8000);
                break;
            case RupeeSlideDriftOverride::CustomAngle: {
                const int degrees =
                    std::clamp(getSettings().game.rupeeSlideDriftAngle.getValue(), 0, 359);
                targetAngle = static_cast<s16>(targetAngle + (degrees * 0x10000) / 360);
                break;
            }
            case RupeeSlideDriftOverride::Off: break;
            }
            return targetAngle;
        }

        void updateDriftDirectionOverride(daAlink_c* player) {
            const auto mode = getSettings().game.rupeeSlideDriftOverride.getValue();
            const bool directionOverrideEnabled = mode != RupeeSlideDriftOverride::Off;
            const bool customSpeedEnabled =
                getSettings().game.rupeeSlideCustomDriftSpeedEnabled.getValue();
            const bool getAwaitActive = (directionOverrideEnabled || customSpeedEnabled) &&
                                        player != nullptr && dComIfGp_event_runCheck() &&
                                        player->checkGetItemMode() &&
                                        isRupeeSlideHoldAnimationActive(player);

            if (!getAwaitActive) {
                s_driftOverride = {};
                return;
            }

            const float animationFrame = player->getBaseAnimeFrame();
            if (!s_driftOverride.getAwaitActive || !s_driftOverride.frameValid) {
                // The first GETAWAIT cycle includes the transition into the pose.
                // Start redirecting only after its first complete wrap.
                s_driftOverride.loopArmed = false;
                s_driftOverride.frameValid = true;
                s_driftOverride.loopStart = player->current.pos;
                s_driftOverride.previousPosition = player->current.pos;
            } else {
                const bool animationWrapped = animationFrame < s_driftOverride.previousFrame;
                const bool completedLoop = animationWrapped && s_driftOverride.loopArmed;
                const bool hopMovement =
                    getSettings().game.rupeeSlideDriftHop.getValue();
                bool redirectThisFrame = false;
                cXyz movementStart = s_driftOverride.previousPosition;

                if (hopMovement) {
                    if (animationWrapped) {
                        redirectThisFrame = s_driftOverride.loopArmed;
                        movementStart = s_driftOverride.loopStart;
                        s_driftOverride.loopArmed = true;
                    }
                } else if (s_driftOverride.loopArmed) {
                    redirectThisFrame = true;
                } else if (animationWrapped) {
                    // Do not redirect the transition into GETAWAIT. It contains movement that is
                    // not part of the repeating vanilla pickup-slide root-motion loop.
                    s_driftOverride.loopArmed = true;
                }

                if (redirectThisFrame) {
                    const float dx = player->current.pos.x - movementStart.x;
                    const float dz = player->current.pos.z - movementStart.z;
                    const float distance = std::sqrt(dx * dx + dz * dz);
                    if (distance > 0.0f) {
                        const s16 targetAngle = getDriftTargetAngle(player, mode);

                        cXyz redirected = movementStart;
                        if (hopMovement) {
                            if (directionOverrideEnabled) {
                                redirected.x += distance * cM_ssin(targetAngle);
                                redirected.z += distance * cM_scos(targetAngle);
                            } else {
                                redirected.x += dx;
                                redirected.z += dz;
                            }
                            const cXyz velocity = player->speed;
                            player->setPlayerPosAndAngle(
                                &redirected, player->shape_angle.y, TRUE);
                            player->speed = velocity;
                        } else {
                            // Rotate the exact signed displacement produced by vanilla this tick.
                            // Using its absolute length would turn the backward half of GETAWAIT's
                            // oscillating root motion into extra forward travel. Also avoid
                            // setPlayerPosAndAngle(): it overwrites current.angle and old.pos,
                            // changing the animation's movement state instead of only its direction.
                            const bool useVanillaSourceAngle = getSettings()
                                .game.rupeeSlideVanillaAngleCorrection.getValue();
                            const s16 sourceAngle = useVanillaSourceAngle
                                ? player->shape_angle.y
                                : player->current.angle.y;
                            redirected.y = player->current.pos.y;
                            if (directionOverrideEnabled) {
                                const float sourceSin = cM_ssin(sourceAngle);
                                const float sourceCos = cM_scos(sourceAngle);
                                const float sourceProjection =
                                    dx * sourceSin + dz * sourceCos;
                                // Preserve the exact vanilla movement magnitude and only use the
                                // source direction to determine which half of GETAWAIT's
                                // oscillating root motion this frame belongs to. The selected
                                // override owns the final world direction, matching the arrow.
                                const float signedDistance = std::copysign(
                                    distance,
                                    std::fabs(sourceProjection) > 0.000001f
                                        ? sourceProjection
                                        : 1.0f);
                                redirected.x += signedDistance * cM_ssin(targetAngle);
                                redirected.z += signedDistance * cM_scos(targetAngle);
                            } else {
                                redirected.x += dx;
                                redirected.z += dz;
                            }
                            player->current.pos.x = redirected.x;
                            player->current.pos.z = redirected.z;
                        }
                    }
                }

                if (completedLoop && customSpeedEnabled) {
                    const float loopDx = player->current.pos.x - s_driftOverride.loopStart.x;
                    const float loopDz = player->current.pos.z - s_driftOverride.loopStart.z;
                    const float loopLength = std::sqrt(loopDx * loopDx + loopDz * loopDz);
                    const float distance = customDriftDistance(
                        getSettings().game.rupeeSlideDriftDistance.getValue());
                    float directionX = 0.0f;
                    float directionZ = 0.0f;
                    if (directionOverrideEnabled || loopLength <= 0.000001f) {
                        const s16 targetAngle = getDriftTargetAngle(player, mode);
                        directionX = cM_ssin(targetAngle);
                        directionZ = cM_scos(targetAngle);
                    } else {
                        directionX = loopDx / loopLength;
                        directionZ = loopDz / loopLength;
                    }
                    // Replace the completed loop's net movement with an exact distance. Unlike a
                    // multiplier, this also creates useful movement when vanilla drift is zero.
                    player->current.pos.x = s_driftOverride.loopStart.x + directionX * distance;
                    player->current.pos.z = s_driftOverride.loopStart.z + directionZ * distance;
                }

                if (animationWrapped) {
                    s_driftOverride.loopStart = player->current.pos;
                }
                s_driftOverride.previousPosition = player->current.pos;
            }

            s_driftOverride.previousFrame = animationFrame;
            s_driftOverride.getAwaitActive = true;
        }

        bool nearlyEqual(float a, float b, float epsilon = 0.01f) {
            return std::fabs(a - b) <= epsilon;
        }

        bool cameraFramesMatch(const RelativeCameraFrame& a, const RelativeCameraFrame& b) {
            return nearlyEqual(a.centerOffset.x, b.centerOffset.x) &&
                   nearlyEqual(a.centerOffset.y, b.centerOffset.y) &&
                   nearlyEqual(a.centerOffset.z, b.centerOffset.z) &&
                   nearlyEqual(a.eyeOffset.x, b.eyeOffset.x) &&
                   nearlyEqual(a.eyeOffset.y, b.eyeOffset.y) &&
                   nearlyEqual(a.eyeOffset.z, b.eyeOffset.z) &&
                   nearlyEqual(a.fovy, b.fovy) && a.bank.Val() == b.bank.Val();
        }

        std::filesystem::path slideRecordingPath(int slot) {
            return ConfigPath / (slot == 0 ? "rupee_slide_0.json" : "rupee_slide_1.json");
        }

        nlohmann::json cameraFrameToJson(const RelativeCameraFrame& frame) {
            return {
                {"center", {frame.centerOffset.x, frame.centerOffset.y, frame.centerOffset.z}},
                {"eye", {frame.eyeOffset.x, frame.eyeOffset.y, frame.eyeOffset.z}},
                {"up", {frame.up.x, frame.up.y, frame.up.z}},
                {"fovy", frame.fovy},
                {"bank", frame.bank.Val()},
            };
        }

        std::optional<cXyz> xyzFromJson(const nlohmann::json& value) {
            if (!value.is_array() || value.size() != 3) {
                return std::nullopt;
            }
            try {
                const cXyz result(
                    value[0].get<float>(), value[1].get<float>(), value[2].get<float>());
                if (!std::isfinite(result.x) || !std::isfinite(result.y) ||
                    !std::isfinite(result.z)) {
                    return std::nullopt;
                }
                return result;
            } catch (...) {
                return std::nullopt;
            }
        }

        std::optional<RelativeCameraFrame> cameraFrameFromJson(const nlohmann::json& value) {
            if (!value.is_object()) {
                return std::nullopt;
            }
            const auto center = xyzFromJson(value.value("center", nlohmann::json{}));
            const auto eye = xyzFromJson(value.value("eye", nlohmann::json{}));
            const auto up = xyzFromJson(value.value("up", nlohmann::json{}));
            if (!center || !eye || !up) {
                return std::nullopt;
            }
            try {
                const float fovy = value.at("fovy").get<float>();
                const int bank = value.at("bank").get<int>();
                if (!std::isfinite(fovy) || fovy <= 0.0f || fovy >= 180.0f ||
                    bank < -32768 || bank > 32767) {
                    return std::nullopt;
                }
                RelativeCameraFrame frame;
                frame.centerOffset = *center;
                frame.eyeOffset = *eye;
                frame.up = *up;
                frame.fovy = fovy;
                frame.bank.Val(static_cast<s16>(bank));
                return frame;
            } catch (...) {
                return std::nullopt;
            }
        }

        struct LoadedSlideRecording {
            std::uint64_t sequence = 0;
            RelativeCameraFrame initialCamera;
            std::array<RelativeCameraFrame, kSlideMaxCameraFrames> cameraFrames;
            int cameraFrameCount = 0;
        };

        std::optional<LoadedSlideRecording> loadSlideRecordingSlot(int slot) {
            if (ConfigPath.empty()) {
                return std::nullopt;
            }
            try {
                const auto bytes = io::FileStream::ReadAllBytes(slideRecordingPath(slot));
                const auto json = nlohmann::json::parse(bytes);
                if (!json.is_object() || json.value("version", 0) != kSlideRecordingVersion) {
                    return std::nullopt;
                }

                LoadedSlideRecording recording;
                recording.sequence = json.at("sequence").get<std::uint64_t>();
                const auto initial = cameraFrameFromJson(json.at("initialCamera"));
                const auto& frames = json.at("cameraFrames");
                if (!initial || !frames.is_array() || frames.empty() ||
                    frames.size() > kSlideMaxCameraFrames) {
                    return std::nullopt;
                }
                recording.initialCamera = *initial;
                recording.cameraFrameCount = static_cast<int>(frames.size());
                for (int i = 0; i < recording.cameraFrameCount; ++i) {
                    const auto frame = cameraFrameFromJson(frames[i]);
                    if (!frame) {
                        return std::nullopt;
                    }
                    recording.cameraFrames[i] = *frame;
                }
                return recording;
            } catch (...) {
                return std::nullopt;
            }
        }

        void ensureSlideRecordingLoaded() {
            if (s_rupeeSlide.persistenceLoaded || ConfigPath.empty()) {
                return;
            }
            s_rupeeSlide.persistenceLoaded = true;
            const auto slot0 = loadSlideRecordingSlot(0);
            const auto slot1 = loadSlideRecordingSlot(1);
            const LoadedSlideRecording* newest = nullptr;
            if (slot0) {
                newest = &*slot0;
            }
            if (slot1 && (newest == nullptr || slot1->sequence > newest->sequence)) {
                newest = &*slot1;
            }
            if (newest == nullptr) {
                return;
            }

            s_rupeeSlide.initialCamera = newest->initialCamera;
            s_rupeeSlide.presentationCamera = newest->cameraFrames;
            s_rupeeSlide.recordedCameraFrames = newest->cameraFrameCount;
            s_rupeeSlide.persistenceSequence = newest->sequence;
            s_rupeeSlide.snapshotValid = true;
        }

        void persistSlideRecording() {
            if (ConfigPath.empty() || !s_rupeeSlide.snapshotValid ||
                s_rupeeSlide.recordedCameraFrames <= 0) {
                return;
            }
            try {
                std::error_code ec;
                std::filesystem::create_directories(ConfigPath, ec);
                if (ec) {
                    return;
                }

                const std::uint64_t sequence = s_rupeeSlide.persistenceSequence + 1;
                nlohmann::json frames = nlohmann::json::array();
                for (int i = 0; i < s_rupeeSlide.recordedCameraFrames; ++i) {
                    frames.push_back(cameraFrameToJson(s_rupeeSlide.presentationCamera[i]));
                }
                const nlohmann::json json = {
                    {"version", kSlideRecordingVersion},
                    {"sequence", sequence},
                    {"initialCamera", cameraFrameToJson(s_rupeeSlide.initialCamera)},
                    {"cameraFrames", std::move(frames)},
                };

                const int slot = static_cast<int>(sequence & 1u);
                io::FileStream::WriteAllText(slideRecordingPath(slot), json.dump());
                s_rupeeSlide.persistenceSequence = sequence;
            } catch (...) {
                // Keep the in-memory recording usable if persistence fails.
            }
        }

        RelativeCameraFrame captureRelativeCamera(dCamera_c* camera, const cXyz& linkPosition) {
            RelativeCameraFrame frame;
            if (camera == nullptr) {
                return frame;
            }

            camera_class* renderCamera = dCam_getCamera();
            if (renderCamera != nullptr) {
                frame.centerOffset = renderCamera->view.lookat.center - linkPosition;
                frame.eyeOffset = renderCamera->view.lookat.eye - linkPosition;
                frame.up = renderCamera->view.lookat.up;
                frame.fovy = renderCamera->view.fovy;
                frame.bank.Val(renderCamera->view.bank);
            } else {
                dCamera_c::dCamInfo_c absolute;
                camera->pushInfo(&absolute, 0);
                frame.centerOffset = absolute.mCenter - linkPosition;
                frame.eyeOffset = absolute.mEye - linkPosition;
                frame.fovy = absolute.mFovy;
                frame.bank = absolute.mBank;
            }
            return frame;
        }

        void applyRelativeCamera(dCamera_c* camera, const RelativeCameraFrame& frame,
                                 const cXyz& linkPosition) {
            if (camera == nullptr) {
                return;
            }

            dCamera_c::dCamInfo_c absolute;
            absolute.mCenter = linkPosition + frame.centerOffset;
            absolute.mEye = linkPosition + frame.eyeOffset;
            absolute.mFovy = frame.fovy;
            absolute.mBank = frame.bank;
            absolute.field_0x1e = 0;
            camera->popInfo(&absolute);

            camera_class* renderCamera = dCam_getCamera();
            if (renderCamera != nullptr) {
                fopCamM_SetCenter(
                    renderCamera, absolute.mCenter.x, absolute.mCenter.y, absolute.mCenter.z);
                fopCamM_SetEye(
                    renderCamera, absolute.mEye.x, absolute.mEye.y, absolute.mEye.z);
                fopCamM_SetUp(renderCamera, frame.up.x, frame.up.y, frame.up.z);
                fopCamM_SetFovy(renderCamera, absolute.mFovy);
                fopCamM_SetBank(renderCamera, absolute.mBank.Val());
            }
        }

        bool supportPlatformIsRegistered() {
            if (s_supportPlatformBg == nullptr || !s_supportPlatformBg->ChkUsed()) {
                return false;
            }
            const int id = s_supportPlatformBg->GetId();
            return id >= 0 && id < 0x100 &&
                   dComIfG_Bgsp().m_chk_element[id].ChkUsed() &&
                   dComIfG_Bgsp().m_chk_element[id].m_bgw_base_ptr == s_supportPlatformBg;
        }

        void destroySupportPlatform() {
            if (s_supportPlatformBg == nullptr) {
                return;
            }
            if (supportPlatformIsRegistered()) {
                dComIfG_Bgsp().Release(s_supportPlatformBg);
            } else {
                s_supportPlatformBg->Release();
            }
            JKR_DELETE(s_supportPlatformBg);
            s_supportPlatformBg = nullptr;
        }

        void setRawVertex(cBgD_Vtx_t& vertex, float x, float y, float z) {
            vertex.x = RES_F32(x);
            vertex.y = RES_F32(y);
            vertex.z = RES_F32(z);
        }

        bool createSupportPlatform(const cXyz& center, daAlink_c* owner) {
            destroySupportPlatform();
            if (owner == nullptr) {
                return false;
            }
            s_supportPlatformDzb = {};
            s_supportPlatformCenter = center;

            auto& dzb = s_supportPlatformDzb;
            dzb.header.m_v_num = 4;
            dzb.header.m_v_tbl.value.value = static_cast<s32>(offsetof(SupportPlatformDzb, vertices));
            dzb.header.m_t_num = 2;
            dzb.header.m_t_tbl.value.value = static_cast<s32>(offsetof(SupportPlatformDzb, triangles));
            dzb.header.m_b_num = 1;
            dzb.header.m_b_tbl.value.value = static_cast<s32>(offsetof(SupportPlatformDzb, blocks));
            dzb.header.m_tree_num = 1;
            dzb.header.m_tree_tbl.value.value = static_cast<s32>(offsetof(SupportPlatformDzb, trees));
            dzb.header.m_g_num = 1;
            dzb.header.m_g_tbl.value.value = static_cast<s32>(offsetof(SupportPlatformDzb, groups));
            dzb.header.m_ti_num = 1;
            dzb.header.m_ti_tbl.value.value = static_cast<s32>(offsetof(SupportPlatformDzb, info));

            setRawVertex(dzb.vertices[0], center.x - kSupportPlatformHalfSize,
                         center.y,
                         center.z - kSupportPlatformHalfSize);
            setRawVertex(dzb.vertices[1], center.x + kSupportPlatformHalfSize,
                         center.y,
                         center.z - kSupportPlatformHalfSize);
            setRawVertex(dzb.vertices[2], center.x + kSupportPlatformHalfSize,
                         center.y,
                         center.z + kSupportPlatformHalfSize);
            setRawVertex(dzb.vertices[3], center.x - kSupportPlatformHalfSize,
                         center.y,
                         center.z + kSupportPlatformHalfSize);

            dzb.triangles[0].m_vtx_idx0 = 0;
            dzb.triangles[0].m_vtx_idx1 = 2;
            dzb.triangles[0].m_vtx_idx2 = 1;
            dzb.triangles[0].m_id = 0;
            dzb.triangles[0].m_grp = 0;
            dzb.triangles[1].m_vtx_idx0 = 0;
            dzb.triangles[1].m_vtx_idx1 = 3;
            dzb.triangles[1].m_vtx_idx2 = 2;
            dzb.triangles[1].m_id = 0;
            dzb.triangles[1].m_grp = 0;

            dzb.blocks[0].field_0x0 = 0;

            dzb.trees[0].m_flag = 1;
            dzb.trees[0].m_parent_id = 0xFFFF;
            dzb.trees[0].m_id[0] = 0;
            for (int i = 1; i < 8; ++i) {
                dzb.trees[0].m_id[i] = 0xFFFF;
            }

            dzb.groups[0].m_name.value.value = static_cast<s32>(offsetof(SupportPlatformDzb, name));
            dzb.groups[0].m_scale = cXyz(1.0f, 1.0f, 1.0f);
            dzb.groups[0].m_rotation = csXyz(0, 0, 0);
            dzb.groups[0].m_translation = cXyz::Zero;
            dzb.groups[0].m_parent = 0xFFFF;
            dzb.groups[0].m_next_sibling = 0xFFFF;
            dzb.groups[0].m_first_child = 0xFFFF;
            dzb.groups[0].m_room_id = 0xFF;
            dzb.groups[0].m_first_vtx_idx = 0;
            dzb.groups[0].m_tree_idx = 0;
            dzb.groups[0].m_info = 0;
            std::strcpy(dzb.name, "DuskSupport");

            cBgS::ConvDzb(&dzb);
            s_supportPlatformBg = dBgW_NewSet(&dzb.header, cBgW::GLOBAL_e, nullptr);
            if (s_supportPlatformBg == nullptr) {
                return false;
            }
            if (static_cast<cBgS&>(dComIfG_Bgsp()).Regist(
                    s_supportPlatformBg, fpcM_ERROR_PROCESS_ID_e, owner)) {
                JKR_DELETE(s_supportPlatformBg);
                s_supportPlatformBg = nullptr;
                return false;
            }
            return true;
        }

        void updateSupportPlatform(daAlink_c* player) {
            if (!s_supportPlatformEnabled) {
                destroySupportPlatform();
                s_supportPlatformPlayer = nullptr;
                return;
            }
            if (player == nullptr) {
                destroySupportPlatform();
                s_supportPlatformPlayer = nullptr;
                return;
            }
            if (player != s_supportPlatformPlayer || !supportPlatformIsRegistered()) {
                s_supportPlatformPlayer = player;
                createSupportPlatform(cXyz(player->current.pos.x, player->current.pos.y - 1.0f,
                                           player->current.pos.z), player);
            }
        }

        bool slideRupeeExists() {
            const fpc_ProcID id = s_rupeeSlide.rupeeId;
            return id != fpcM_ERROR_PROCESS_ID_e &&
                   (fpcM_IsCreating(id) || fopAcM_SearchByID(id) != nullptr);
        }

        // Returns why a slide cannot start right now, or nullptr if it can.
        const char* getSlideBlockReason(daAlink_c* player) {
            if (player == nullptr) {
                return "Link isn't loaded yet.";
            }
            if (dComIfGp_isPauseFlag()) {
                return "The game is paused.";
            }
            if (slideRupeeExists()) {
                return "The last slide rupee is still active.";
            }
            if (fopAcM_SearchByName(fpcNm_Demo_Item_e) != nullptr) {
                return "An item is being shown.";
            }
            if (dComIfGp_event_runCheck()) {
                return "A cutscene or message is playing.";
            }
            return nullptr;
        }

        bool spawnRepeatableGreenRupee(daAlink_c* player) {
            if (player == nullptr) {
                return false;
            }

            const cXyz position = player->current.pos;
            const csXyz angle = player->shape_angle;
            const cXyz scale(1.0f, 1.0f, 1.0f);

            layer_class* savedLayer = fpcLy_CurrentLayer();
            base_process_class* playScene = fpcM_SearchByName(fpcNm_PLAY_SCENE_e);
            if (playScene != nullptr) {
                fpcLy_SetCurrentLayer(&reinterpret_cast<process_node_class*>(playScene)->layer);
            }
            const fpc_ProcID id = fopAcM_create(
                fpcNm_Obj_LifeContainer_e, kRepeatableGreenRupeeParams,
                &position, fopAcM_GetRoomNo(player), &angle, &scale, -1);
            fpcLy_SetCurrentLayer(savedLayer);
            s_rupeeSlide.rupeeId = id;
            return id != fpcM_ERROR_PROCESS_ID_e;
        }

        void beginSlideCapture(daAlink_c* player, dCamera_c* camera) {
            s_rupeeSlide.initialCamera = captureRelativeCamera(camera, cXyz::Zero);
            s_rupeeSlide.waitFrames = 0;
            s_rupeeSlide.presentationFrames = 0;
            s_rupeeSlide.recordedCameraFrames = 0;
            s_rupeeSlide.stableCameraFrames = 0;
            s_rupeeSlide.cameraMoved = false;

            if (spawnRepeatableGreenRupee(player)) {
                s_rupeeSlide.phase = RupeeSlidePhase::CaptureWaiting;
            } else {
                ui::show_slide_message("Slide didn't start: the rupee couldn't be created.");
            }
        }

        void beginSlideReplay(daAlink_c* player, dCamera_c* camera,
                              const cXyz& loggedPosition, s16 loggedAngle) {
            s_rupeeSlide.replayPosition = loggedPosition;
            s_rupeeSlide.replayStartAngle = loggedAngle;
            player->setPlayerPosAndAngle(
                &s_rupeeSlide.replayPosition, s_rupeeSlide.replayStartAngle, TRUE);
            const RelativeCameraFrame previousCamera =
                captureRelativeCamera(camera, cXyz::Zero);
            applyRelativeCamera(camera, s_rupeeSlide.initialCamera, cXyz::Zero);

            s_rupeeSlide.waitFrames = 0;
            s_rupeeSlide.presentationFrames = 0;
            if (spawnRepeatableGreenRupee(player)) {
                s_rupeeSlide.phase = RupeeSlidePhase::ReplayWaiting;
            } else {
                applyRelativeCamera(camera, previousCamera, cXyz::Zero);
                ui::show_slide_message("Slide didn't start: the rupee couldn't be created.");
            }
        }

        void updateSlidePresentation(daAlink_c* player, dCamera_c* camera) {
            if (s_rupeeSlide.phase == RupeeSlidePhase::Idle || player == nullptr || camera == nullptr) {
                return;
            }

            if (!game_clock::is_sim_frame()) {
                if (s_rupeeSlide.phase == RupeeSlidePhase::ReplayWaiting) {
                    if (s_rupeeSlide.presentationFrames == 0) {
                        applyRelativeCamera(camera, s_rupeeSlide.initialCamera, cXyz::Zero);
                    } else {
                        const int cameraFrame = std::min(
                            s_rupeeSlide.presentationFrames,
                            s_rupeeSlide.recordedCameraFrames) - 1;
                        applyRelativeCamera(
                            camera, s_rupeeSlide.presentationCamera[cameraFrame], cXyz::Zero);
                    }
                }
                return;
            }

            s_rupeeSlide.waitFrames++;
            const bool presentationActive =
                dComIfGp_event_runCheck() && player->checkGetItemMode();
            if (presentationActive) {
                s_rupeeSlide.presentationFrames++;
            }

            if (s_rupeeSlide.phase == RupeeSlidePhase::CaptureWaiting) {
                if (presentationActive) {
                    const RelativeCameraFrame currentCamera =
                        captureRelativeCamera(camera, cXyz::Zero);
                    const int cameraFrame = std::min(
                        s_rupeeSlide.presentationFrames - 1,
                        kSlideMaxCameraFrames - 1);
                    s_rupeeSlide.presentationCamera[cameraFrame] = currentCamera;
                    s_rupeeSlide.recordedCameraFrames = std::min(
                        s_rupeeSlide.presentationFrames, kSlideMaxCameraFrames);

                    if (!cameraFramesMatch(currentCamera, s_rupeeSlide.initialCamera)) {
                        s_rupeeSlide.cameraMoved = true;
                    }

                    if (cameraFrame > 0 && cameraFramesMatch(
                            currentCamera,
                            s_rupeeSlide.presentationCamera[cameraFrame - 1])) {
                        s_rupeeSlide.stableCameraFrames++;
                    } else {
                        s_rupeeSlide.stableCameraFrames = 0;
                    }
                }

                const bool cameraSettled =
                    s_rupeeSlide.cameraMoved &&
                    s_rupeeSlide.presentationFrames >= kSlideMinCameraFrames &&
                    s_rupeeSlide.stableCameraFrames >= kSlideStableFrames;
                const bool captureLimitReached =
                    s_rupeeSlide.presentationFrames >= kSlideMaxCameraFrames;
                if (cameraSettled || captureLimitReached) {
                    s_rupeeSlide.snapshotValid = true;
                    persistSlideRecording();
                    s_rupeeSlide.phase = RupeeSlidePhase::Idle;
                } else if (s_rupeeSlide.waitFrames >= kSlideWaitTimeoutFrames) {
                    s_rupeeSlide.phase = RupeeSlidePhase::Idle;
                    if (s_rupeeSlide.presentationFrames == 0) {
                        ui::show_slide_message("Slide didn't start: Link never picked up the rupee.");
                    }
                }
                return;
            }

            if (s_rupeeSlide.presentationFrames == 0) {
                applyRelativeCamera(camera, s_rupeeSlide.initialCamera, cXyz::Zero);
            } else {
                const int cameraFrame = std::min(
                    s_rupeeSlide.presentationFrames,
                    s_rupeeSlide.recordedCameraFrames) - 1;
                applyRelativeCamera(
                    camera, s_rupeeSlide.presentationCamera[cameraFrame], cXyz::Zero);
                // Keep Link pinned only for the camera presentation we actually recorded.
                // The item-get event/text can remain active much longer than the animation;
                // continuing to call setPlayerPosAndAngle() for the whole event hard-locks
                // Link's position/angle until the text is dismissed.
                if (presentationActive &&
                    s_rupeeSlide.presentationFrames <= s_rupeeSlide.recordedCameraFrames) {
                    player->setPlayerPosAndAngle(
                        &s_rupeeSlide.replayPosition, s_rupeeSlide.replayStartAngle, TRUE);
                }
            }

            if (s_rupeeSlide.presentationFrames > 0 && !dComIfGp_event_runCheck()) {
                s_rupeeSlide.phase = RupeeSlidePhase::Idle;
            } else if (s_rupeeSlide.presentationFrames == 0 &&
                       s_rupeeSlide.waitFrames >= kSlideWaitTimeoutFrames) {
                s_rupeeSlide.phase = RupeeSlidePhase::Idle;
                ui::show_slide_message("Slide didn't start: Link never picked up the rupee.");
            }
        }

        void updateRepeatableGreenRupeeInput(daAlink_c* player) {
            ensureSlideRecordingLoaded();

            constexpr u32 captureCombo = PAD_BUTTON_A | PAD_BUTTON_LEFT | PAD_TRIGGER_Z;
            constexpr u32 replayCombo = PAD_BUTTON_B | PAD_BUTTON_LEFT | PAD_TRIGGER_Z;
            const u32 physicalHold = mDoCPd_c::getUnfilteredHold(PAD_1);
            const u32 combinedHold = physicalHold | mDoCPd_c::getHold(PAD_1);
            const bool captureHeld = (combinedHold & captureCombo) == captureCombo;
            const bool replayHeld = (combinedHold & replayCombo) == replayCombo;
            dCamera_c* camera = dCam_getBody();
            cXyz loggedPosition;
            s16 loggedAngle = 0;
            const bool hasLoggedPosition =
                GetLoggedRupeeSlidePosition(loggedPosition, loggedAngle);

            if (!game_clock::is_sim_frame()) {
                return;
            }

            if (!captureHeld) {
                s_rupeeSlide.aComboLatched = false;
            }
            if (!replayHeld) {
                s_rupeeSlide.bComboLatched = false;
            }

            // A blocked combo stays pending, so holding it starts the slide as soon as it is allowed.
            const bool capturePending = captureHeld && !s_rupeeSlide.aComboLatched;
            const bool replayPending =
                !capturePending && replayHeld && !s_rupeeSlide.bComboLatched;
            if (!capturePending && !replayPending) {
                s_rupeeSlide.blockedFrames = 0;
                s_rupeeSlide.shownBlockReason = nullptr;
                return;
            }

            const char* blockReason = nullptr;
            if (replayPending && !s_rupeeSlide.snapshotValid) {
                blockReason = "No slide has been recorded yet.";
            } else if (replayPending && !hasLoggedPosition) {
                blockReason = "No slide is recorded in this area.";
            } else {
                blockReason = getSlideBlockReason(player);
            }

            // The replay location belongs to this recording. Save it now instead
            // of waiting for the periodic position logger, which can take 20 minutes.
            if (blockReason == nullptr && capturePending && !SaveCurrentRupeeSlidePosition()) {
                blockReason = "The area is still loading.";
            }

            if (blockReason != nullptr) {
                // Skip blocks that clear within a few frames, and show each reason once per press.
                if (++s_rupeeSlide.blockedFrames >= kSlideBlockedNoticeFrames &&
                    s_rupeeSlide.shownBlockReason != blockReason) {
                    s_rupeeSlide.shownBlockReason = blockReason;
                    ui::show_slide_message(blockReason);
                }
                return;
            }

            s_rupeeSlide.blockedFrames = 0;
            s_rupeeSlide.shownBlockReason = nullptr;
            ui::hide_slide_message();
            if (capturePending) {
                s_rupeeSlide.aComboLatched = true;
                beginSlideCapture(player, camera);
            } else {
                s_rupeeSlide.bComboLatched = true;
                beginSlideReplay(player, camera, loggedPosition, loggedAngle);
            }
        }
    }

    bool IsRupeeSlideHoldAnimationActive(const daAlink_c* player) {
        return isRupeeSlideHoldAnimationActive(player);
    }

    void UpdateRupeeSlideSimulation() {
        daAlink_c* player = static_cast<daAlink_c*>(dComIfGp_getPlayer(0));
        updatePickupAnimationHotSwap(player);
        updateDriftDirectionOverride(player);
        updateSupportPlatform(player);
        updateRepeatableGreenRupeeInput(player);
        updateSlidePresentation(player, dCam_getBody());
    }

    void UpdateRupeeSlidePresentation() {
        if (game_clock::is_sim_frame()) {
            return;
        }
        daAlink_c* player = static_cast<daAlink_c*>(dComIfGp_getPlayer(0));
        updateSlidePresentation(player, dCam_getBody());
    }

    void UpdateRupeeSlideTools() {
        UpdateRupeeSlideSimulation();
        UpdateRupeeSlidePresentation();
    }

#if 0
    void ImGuiMenuTools::ShowCameraOverlay() {
        daAlink_c* player = static_cast<daAlink_c*>(dComIfGp_getPlayer(0));
        updateSupportPlatform(player);
        updateRepeatableGreenRupeeShortcuts(player);
        detached_camera::updateControls(std::max(ImGui::GetIO().DeltaTime, 0.0f));

        if (!getSettings().backend.enableAdvancedSettings ||
            !ImGuiConsole::CheckMenuViewToggle(getSettings().hotkeys.debugCamera, m_showCameraOverlay))
        {
            return;
        }

        auto* cam = (camera_process_class*)dCam_getCamera();

        if (!m_showCameraOverlay || cam == nullptr)
            return;

        auto* dCam = &cam->mCamera;

        ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
            ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav;
        if (m_cameraOverlayCorner != -1) {
            SetOverlayWindowLocation(m_cameraOverlayCorner);
            windowFlags |= ImGuiWindowFlags_NoMove;
        }

        // ImGui::SetNextWindowBgAlpha(0.65f);

        if (!ImGui::Begin("Camera Debug", nullptr, windowFlags)) {
            ImGui::End();
            return;
        }

        ImGui::SeparatorText("Camera Transform Data");

        cXyz center = dCam->mCenter;
        cXyz eye = dCam->mEye;

        if (ImGui::InputFloat3("Camera Center", &center.x)) {
            dCam->Reset(center, eye);
        }
        if (ImGui::InputFloat3("Camera Eye", &eye.x)) {
            dCam->Reset(center, eye);
        }

        if (ImGui::InputFloat("Camera FOV", &dCam->mFovy)) {
            dCam->mFovy = std::clamp(dCam->mFovy, 0.1f, 179.9f);
        }

        ImGui::SeparatorText("Options");

        bool eventRunning = (dComIfGp_event_runCheck() || dComIfGp_isPauseFlag()) && !getSettings().game.debugFlyCam;
        if (eventRunning) {
            ImGui::BeginDisabled();
        }
        config::ImGuiCheckbox("Fly Mode", getSettings().game.debugFlyCam);
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
            if (eventRunning) {
                ImGui::SetTooltip("Cannot enable while paused or during an active event.");
            } else {
                ImGui::SetTooltip("Detach camera and fly freely.\n"
                                  "WASD/Arrows/Left stick: move, Mouse/C-stick: look\n"
                                  "Ctrl/L: down, Space/R: up, Shift/Z: fast\n"
                                "Q Key/Y: roll left, R Key/X: roll right");
            }
        }
        if (eventRunning) {
            ImGui::EndDisabled();
        }

        if (!getSettings().game.debugFlyCam) {
            ImGui::BeginDisabled();
        }
        config::ImGuiCheckbox("Freeze Time", getSettings().game.debugFlyCamLockEvents);
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
            if (!getSettings().game.debugFlyCam) {
                ImGui::SetTooltip("Enable Fly Mode first.");
            } else {
                ImGui::SetTooltip("Freezes the game while flying.");
            }
        }
        if (!getSettings().game.debugFlyCam) {
            ImGui::EndDisabled();
        }

        ImGui::SeparatorText("Detached Presentation Camera");

        bool detachedEnabled = detached_camera::isEnabled();
        if (ImGui::Checkbox("Enable render-only camera", &detachedEnabled)) {
            if (detachedEnabled) {
                detached_camera::copyFromView(&cam->view);
            }
            detached_camera::setEnabled(detachedEnabled);
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip(
                "Moves only the rendered viewpoint. Gameplay and the normal camera continue.");
        }

        if (!detached_camera::isEnabled()) {
            ImGui::BeginDisabled();
        }

        bool controlsEnabled = detached_camera::areControlsEnabled();
        if (ImGui::Checkbox("Control detached camera", &controlsEnabled)) {
            detached_camera::setControlsEnabled(controlsEnabled);
        }

        bool mouseLook = detached_camera::isMouseLookEnabled();
        if (ImGui::Checkbox("Mouse look (P)", &mouseLook)) {
            detached_camera::setMouseLookEnabled(mouseLook);
        }

        float moveSpeed = detached_camera::getMoveSpeed();
        if (ImGui::SliderFloat("Move speed", &moveSpeed, 10.0f, 5000.0f, "%.0f")) {
            detached_camera::setMoveSpeed(moveSpeed);
        }

        float detachedFov = detached_camera::getFov();
        if (ImGui::SliderFloat("Detached FOV", &detachedFov, 10.0f, 150.0f, "%.1f")) {
            detached_camera::setFov(detachedFov);
        }

        float detachedBank = detached_camera::getBankDegrees();
        if (ImGui::SliderFloat("Detached bank", &detachedBank, -180.0f, 180.0f, "%.1f deg")) {
            detached_camera::setBankDegrees(detachedBank);
        }

        if (ImGui::Button("Copy Gameplay Camera")) {
            detached_camera::copyFromView(&cam->view);
        }

        ImGui::SameLine();
        if (player == nullptr) {
            ImGui::BeginDisabled();
        }
        if (ImGui::Button("Find Link") && player != nullptr) {
            cXyz target = player->current.pos;
            target.y += 90.0f;
            detached_camera::focusOn(target);
        }
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
            ImGui::SetTooltip("Frames Link using only the detached presentation camera.");
        }
        if (player == nullptr) {
            ImGui::EndDisabled();
        }

        ImGui::TextDisabled(
            "WASD: move  Space/Ctrl: up/down  Shift: fast\n"
            "Mouse: look  Q/E: bank  P: toggle mouse look");

        if (!detached_camera::isEnabled()) {
            ImGui::EndDisabled();
        }

        ImGui::SeparatorText("Link Transform Editor");

        if (player == nullptr) {
            ImGui::TextDisabled("Link is not currently available.");
        } else {
            cXyz position = player->current.pos;
            if (ImGui::InputFloat3("Link position", &position.x, "%.4f")) {
                const cXyz velocity = player->speed;
                player->setPlayerPosAndAngle(&position, player->shape_angle.y, TRUE);
                player->speed = velocity;
            }
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip(
                    "Writes Link's synchronized position fields directly; movement mode is unchanged.");
            }

            int angle = static_cast<u16>(player->shape_angle.y);
            if (ImGui::InputInt("Link angle", &angle, 1, 256)) {
                player->setPlayerPosAndAngle(nullptr, static_cast<s16>(angle), TRUE);
            }
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("Unsigned game angle (0-65535). Position and velocity are unchanged.");
            }

            bool supportPlatformEnabled = s_supportPlatformEnabled;
            if (ImGui::Checkbox("Solid floor under Link", &supportPlatformEnabled)) {
                s_supportPlatformEnabled = supportPlatformEnabled;
                s_supportPlatformPlayer = supportPlatformEnabled ? player : nullptr;
                if (supportPlatformEnabled &&
                    !createSupportPlatform(cXyz(player->current.pos.x, player->current.pos.y - 1.0f,
                                                player->current.pos.z), player)) {
                    s_supportPlatformEnabled = false;
                } else if (!supportPlatformEnabled) {
                    destroySupportPlatform();
                }
            }
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip(
                    "Creates an invisible flat 500 x 500 collision floor beneath Link.\n"
                    "Link uses the game's normal grounded movement and can walk off it.");
            }

            if (!s_supportPlatformEnabled) {
                ImGui::BeginDisabled();
            }
            if (ImGui::Button("Move floor under Link") && s_supportPlatformEnabled) {
                createSupportPlatform(cXyz(player->current.pos.x, player->current.pos.y - 1.0f,
                                           player->current.pos.z), player);
            }
            ImGui::SameLine();
            if (ImGui::Button("Raise Link onto platform") && s_supportPlatformEnabled) {
                const cXyz velocity = player->speed;
                const cXyz raisedPosition(
                    s_supportPlatformCenter.x,
                    s_supportPlatformCenter.y + kRaiseLinkOffset,
                    s_supportPlatformCenter.z);
                player->setPlayerPosAndAngle(&raisedPosition, player->shape_angle.y, TRUE);
                player->speed.x = velocity.x;
                player->speed.y = 0.0f;
                player->speed.z = velocity.z;
            }
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
                ImGui::SetTooltip("Places Link 5 units above the stored platform top at its centre.");
            }
            if (!s_supportPlatformEnabled) {
                ImGui::EndDisabled();
            }

            if (s_supportPlatformEnabled) {
                ImGui::TextDisabled(
                    "Platform centre: %.1f, %.1f, %.1f  Flat 500 x 500 floor",
                    s_supportPlatformCenter.x, s_supportPlatformCenter.y,
                    s_supportPlatformCenter.z);
            }
        }

        ShowCornerContextMenu(m_cameraOverlayCorner, 0);

        ImGui::End();
    }
#endif
}
