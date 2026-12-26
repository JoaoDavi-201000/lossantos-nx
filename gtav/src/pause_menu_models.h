#pragma once
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>
#include "pause_reload_session.h"

namespace gtav::pause {
enum class Page : uint8_t { Map, Stats, Settings, Game, Online, Friends, Gallery, XboxStore,
                            Graphics, Mods, Cheats, Achievements, Other };
struct Tab { Page role; uint32_t engine_id; };
std::vector<Tab> AdaptNativeRail(std::span<const Tab> native);
enum class TabAction : uint8_t { Block, UseNative, OpenGraphics, OpenCheats, OpenAchievements, OpenMods };
// Takes the raw game rail. Only UseNative may call the original game callback.
TabAction RouteRailSelection(std::span<const Tab> native, uint32_t engine_id);
enum class TextKey : uint8_t;
struct GraphicRow { std::string_view id; std::string_view cvar; TextKey label; };
std::span<const GraphicRow> GraphicsRows();
enum class GraphicsChoiceLabel : uint8_t { Literal, Original, Off, On, Native, FsrLight, FsrMedium, FsrFull, Custom, BilinearLight, BilinearMedium, BilinearFull, DynamicOff, Conservative, Aggressive, Low, High, Normal, Large, Extra, Performance, Quality, Missing };
struct GraphicsChoice { std::string_view value; std::string_view display; GraphicsChoiceLabel label; };
std::span<const GraphicsChoice> GraphicsChoices(std::string_view row_id);
std::string_view GraphicsChoiceText(const GraphicsChoice& choice,uint32_t game_language);
std::optional<std::size_t> CurrentGraphicsChoice(std::string_view row_id);
bool SelectGraphicsChoice(std::string_view row_id, std::size_t choice);
enum class ImageMode { Native, Light, Medium, Full, BilinearLight, BilinearMedium, BilinearFull, Mako };
enum class ExitDecision { Allow, AskSaveOrDiscard };
enum class SaveStatus { Saved, CloseRequested, WriteFailed, CloseUnavailable };

void StartGraphicsProfile(const std::filesystem::path& profiles, std::string_view filename);
std::string_view ActiveProfile();
std::string GraphicValue(std::string_view cvar);
bool EditGraphics(std::string_view cvar,std::string_view value);
std::optional<ImageMode> CurrentImageMode();
bool SetImageMode(ImageMode mode);
void DiscardUnsaved();
bool RestoreOriginalAfterHold(uint32_t held_ms);
ExitDecision RequestLeaveGraphics();
SaveStatus SaveGraphics();
// The native frontend supplies semantic input. No new controller mapping.
enum class GraphicsCommand { SaveY, RestoreZR, Leave, ConfirmDiscard, CancelLeave };
enum class GraphicsFlow { Stay, Refresh, AllowLeave, ConfirmLeave };
struct GraphicsReply { GraphicsFlow flow; std::optional<SaveStatus> status; };
GraphicsReply HandleGraphicsCommand(GraphicsCommand action,uint32_t held_ms);
bool BindGraphicsReloadOperations(const ReloadOps& ops);
GraphicsReply HandleNativeGraphicsCommand(GraphicsCommand action, uint32_t held_ms);
void TickGraphicsReloadOnUiThread();

enum class CheatState { Unavailable, Pending, Activated, NoSpace, Rejected };
struct CheatEntry { uint32_t engine_id; std::string localized_name; };
struct CheatFeedback { CheatState state; uint32_t engine_id; uint64_t ticket; };
using BeginCheat = CheatState (*)(uint32_t engine_id,uint64_t ticket);
void BindCheatCatalog(std::vector<CheatEntry> entries, BeginCheat begin);
std::span<const CheatEntry> CheatCatalog();
CheatFeedback ActivateCheat(uint32_t engine_id);
bool ResolveCheat(uint64_t ticket,CheatState result);
CheatFeedback CurrentCheatFeedback();

struct Achievement { uint32_t id; std::string name; std::string detail; uint64_t unlocked_filetime; uint32_t points=0,image=0; };
std::vector<Achievement> ReadAchievements(uint32_t game_language);
enum class TextKey : uint8_t { Graphics, Mods, Cheats, Achievements, CurrentProfile, Resolution, ImageMode, FpsLimit, Pedestrians, Traffic, DrawDistance, Grass, LocalShadows, Reflections, Antialiasing, Save, SaveAndClose, Restore, UnsavedExit, CheatActivated, CheatNoSpace, CheatRejected, CheatPending, Unavailable, GraphicsSaved, GraphicsSaveFailed, GraphicsCloseUnavailable, ConfirmCloseGame, Confirm, Cancel, HoldRestore, VehicleDensity, PopulationRange, DynamicResolution, TerrainDetail, DistantVehicles, DynamicOff, Conservative, Aggressive, Low, High, Portable, Television, Generation, SubtitleSize, RadarSize, Rumble, Normal, Large, Extra, Performance, Quality, Missing, TvMode, HandMode, SavedLive, Count };
// Pass the current in-game language ID on every draw, not a cached boot language.
std::string_view LocalizedText(TextKey text, uint32_t game_language);
TextKey CheatTextKey(CheatState state);
std::optional<TextKey> GraphicsSaveTextKey(SaveStatus status);
struct AchievementSummary { uint32_t unlocked; uint32_t total; };
AchievementSummary SummarizeAchievements(std::span<const Achievement> rows);
}  // namespace gtav::pause
