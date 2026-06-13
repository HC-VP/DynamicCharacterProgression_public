#include "log.h"
#include <fstream>
#include <filesystem>
#include <nlohmann/json.hpp>

void TryDetectPlayerForHairSwap();

struct VPHairConfig
{
    bool enableHairGrowth = true;
    bool enableBeardGrowth = true;
    std::vector<float> hairGrowthDays;
    std::vector<float> beardGrowthDays;
};

static VPHairConfig g_config;

bool RegisterPapyrusFunctions(RE::BSScript::IVirtualMachine* vm);

struct HeadPartStage
{
    RE::FormID formID;
    const char* pluginName;
};



static std::vector<HeadPartStage> MALE_HAIR_STAGES = {
    { 0x000D85, "VPHair.esp" },      // Stage 1 - HairMaleRedguard1
    { 0x000D86, "VPHair.esp" },      // Stage 2 - HairMaleRedguard2
    { 0x000D87, "VPHair.esp" },      // Stage 3 - HairMaleImperial1
    { 0x000D88, "VPHair.esp" },   // Stage 4 - Cupcake
    { 0x000D89, "VPHair.esp" },   // Stage 5 - Blue
    { 0x000D8A, "VPHair.esp" },   // Stage 6 - Zombrex
    { 0x000D8B, "VPHair.esp" },   // Stage 7 - Zac
    { 0x000D8C, "VPHair.esp" },   // Stage 8 - Kitt
    { 0x000D8D, "VPHair.esp" },   // Stage 9 - Knighthood
    { 0x000D8E, "VPHair.esp" },   // Stage 10 - Dune
    { 0x000D8F, "VPHair.esp" },   // Stage 11 - Chain Reaction
    { 0x000D90, "VPHair.esp" },   // Stage 12 - Answer
    { 0x000D91, "VPHair.esp" },   // Stage 13 - Leo
    { 0x000D92, "VPHair.esp" },   // Stage 14 - Alexander
    { 0x000D93, "VPHair.esp" },   // Stage 15 - Siamese
    { 0x000D94, "VPHair.esp" }    // Stage 16 - Craig
};


static std::vector<HeadPartStage> BEARD_STAGES = {
    { 0x000D95, "VPHair.esp" },       // Stage 1 - No beard
    { 0x000D96, "VPHair.esp" },       // Stage 2 - Shaved
    { 0x000D97, "VPHair.esp" },       // Stage 3
    { 0x000D98, "VPHair.esp" },       // Stage 4

    { 0x000D99, "VPHair.esp" },       // Stage 5
    { 0x000D9A, "VPHair.esp" }, // Stage 6 - Hverg short
    { 0x000D9B, "VPHair.esp" },       // Stage 7

    { 0x000D9C, "VPHair.esp" },       // Stage 8
    { 0x000D9D, "VPHair.esp" },       // Stage 9
    { 0x000D9E, "VPHair.esp" },       // Stage 10

    { 0x000D9F, "VPHair.esp" },       // Stage 11
    { 0x000DA0, "VPHair.esp" }, // Stage 12 - Hverg long
    { 0x000DA1, "VPHair.esp" }        // Stage 13
};

static std::vector<HeadPartStage> FEMALE_HAIR_STAGES = {
    { 0x000DA2, "VPHair.esp" },      
    { 0x000DA3, "VPHair.esp" },
    { 0x000DA4, "VPHair.esp" },
    { 0x000DA5, "VPHair.esp" },   
    { 0x000DA6, "VPHair.esp" },   
    { 0x000DA7, "VPHair.esp" },   
    { 0x000DA8, "VPHair.esp" },   
    { 0x000DA9, "VPHair.esp" },   
    { 0x000DAA, "VPHair.esp" },  
    { 0x000DAB, "VPHair.esp" },   
    { 0x000DAC, "VPHair.esp" },   
    { 0x000DAD, "VPHair.esp" },   
    { 0x000DAE, "VPHair.esp" },   
    { 0x000DAF, "VPHair.esp" },   
    { 0x000DB0, "VPHair.esp" },   
    { 0x000DB1, "VPHair.esp" }    
};

//globals:
static std::size_t g_currentHairStageIndex = 0;
static float g_lastGrowthGameDay = -1.0f;

static std::size_t g_currentBeardStageIndex = 0;
static float g_lastBeardGrowthGameDay = -1.0f;

void TryGrowHair(RE::PlayerCharacter* player, RE::TESNPC* npc);
void TryGrowBeard(RE::PlayerCharacter* player, RE::TESNPC* npc);

//helper Debug

static bool g_debugNotifications = true;

void DebugNotify(const std::string& message)
{
    if (g_debugNotifications) {
        RE::DebugNotification(message.c_str());
    }

    spdlog::info("VPHairGrowth DEBUG: {}", message);
}

bool IsFemalePlayer(RE::TESNPC* npc)
{
    if (!npc) {
        return false;
    }

    return npc->GetSex() == RE::SEX::kFemale;
}

const std::vector<HeadPartStage>& GetActiveHairStages(RE::TESNPC* npc)
{
    if (IsFemalePlayer(npc)) {
        return FEMALE_HAIR_STAGES;
    }

    return MALE_HAIR_STAGES;
}

std::size_t GetMaxHairStageCount()
{
    return std::max(MALE_HAIR_STAGES.size(), FEMALE_HAIR_STAGES.size());
}

float GetRequiredHairGrowthDaysForStage(std::size_t stageIndex)
{
    if (stageIndex < g_config.hairGrowthDays.size()) {
        return g_config.hairGrowthDays[stageIndex];
    }

    spdlog::warn("VPHairGrowth: Missing hair config for stage {}, using fallback", stageIndex + 1);
    return 3.0f;
}

float GetRequiredBeardGrowthDaysForStage(std::size_t stageIndex)
{
    if (stageIndex < g_config.beardGrowthDays.size()) {
        return g_config.beardGrowthDays[stageIndex];
    }

    spdlog::warn("VPHairGrowth: Missing beard config for stage {}, using fallback", stageIndex + 1);
    return 1.0f;
}

static bool g_growthPausedByInvalidHair = false;
static bool g_beardPausedByInvalidBeard = false;

void LoadConfig()
{
    static const std::vector<float> defaultHairGrowthDays = {
        1, 2, 2, 2, 3, 3, 3, 4, 4, 4, 4, 5, 5, 6, 6
    };

    static const std::vector<float> defaultBeardGrowthDays = {
        1, 1, 2, 2, 2, 2, 3, 3, 3, 4, 4, 4
    };

    g_config.hairGrowthDays = defaultHairGrowthDays;
    g_config.beardGrowthDays = defaultBeardGrowthDays;

    const std::filesystem::path path = "Data/SKSE/Plugins/VPHairGrowth.json";

    std::ifstream file(path);
    if (!file.is_open()) {
        spdlog::warn("VPHairGrowth: Config file not found, using defaults");
        DebugNotify("VPHair: JSON not found, defaults used");
        return;
    }

    try {
        nlohmann::json json;
        file >> json;

        g_config.enableHairGrowth = json.value("enableHairGrowth", true);
        g_config.enableBeardGrowth = json.value("enableBeardGrowth", true);

        if (json.contains("hairGrowthDays")) {
            auto hair = json["hairGrowthDays"];

            for (std::size_t i = 1; i < GetMaxHairStageCount(); i++) {
                std::string key = std::to_string(i) + "_to_" + std::to_string(i + 1);

                if (hair.contains(key) && hair[key].is_number()) {
                    g_config.hairGrowthDays[i - 1] = hair[key].get<float>();
                }
            }
        }

        if (json.contains("beardGrowthDays")) {
            auto beard = json["beardGrowthDays"];

            for (std::size_t i = 1; i < BEARD_STAGES.size(); i++) {
                std::string key = std::to_string(i) + "_to_" + std::to_string(i + 1);

                if (beard.contains(key) && beard[key].is_number()) {
                    g_config.beardGrowthDays[i - 1] = beard[key].get<float>();
                }
            }
        }

        spdlog::info("VPHairGrowth: Config loaded successfully");
        DebugNotify("VPHair: JSON config loaded");
    }
    catch (const std::exception& e) {
        spdlog::error("VPHairGrowth: Failed to read config: {}", e.what());
    }

    for (std::size_t i = 0; i < g_config.hairGrowthDays.size(); i++) {
        spdlog::info(
            "VPHairGrowth DEBUG: Hair config stage {} -> {} requires {:.2f} days",
            i + 1,
            i + 2,
            g_config.hairGrowthDays[i]
        );
    }

    for (std::size_t i = 0; i < g_config.beardGrowthDays.size(); i++) {
        spdlog::info(
            "VPHairGrowth DEBUG: Beard config stage {} -> {} requires {:.2f} days",
            i + 1,
            i + 2,
            g_config.beardGrowthDays[i]
        );
    }
}

RE::BGSHeadPart* GetHairStage(RE::TESNPC* npc, std::size_t stageIndex)
{
    const auto& stages = GetActiveHairStages(npc);

    if (stageIndex >= stages.size()) {
        spdlog::error("VPHairGrowth: Invalid hair stage index {}", stageIndex);
        return nullptr;
    }

    const auto& stage = stages[stageIndex];

    auto dataHandler = RE::TESDataHandler::GetSingleton();

    if (!dataHandler) {
        spdlog::error("VPHairGrowth: TESDataHandler not found");
        return nullptr;
    }

    auto hair = dataHandler->LookupForm<RE::BGSHeadPart>(
        stage.formID,
        stage.pluginName
    );

    if (!hair) {
        spdlog::error(
            "VPHairGrowth: Hair stage {} not found | Plugin: {} | FormID: {:06X}",
            stageIndex + 1,
            stage.pluginName,
            stage.formID
        );
        return nullptr;
    }

    if (hair->type != RE::BGSHeadPart::HeadPartType::kHair) {
        spdlog::error(
            "VPHairGrowth: Stage {} is not hair | Name: {}",
            stageIndex + 1,
            hair->GetName()
        );
        return nullptr;
    }

    spdlog::info(
        "VPHairGrowth: {} hair stage {} found: {}",
        IsFemalePlayer(npc) ? "Female" : "Male",
        stageIndex + 1,
        hair->GetName()
    );

    return hair;
}

RE::BGSHeadPart* GetBeardStage(std::size_t stageIndex)
{
    if (stageIndex >= BEARD_STAGES.size()) {
        spdlog::error("VPHairGrowth: Invalid Beard stage index {}", stageIndex);
        return nullptr;
    }

    const auto& stage = BEARD_STAGES[stageIndex];

    auto dataHandler = RE::TESDataHandler::GetSingleton();

    if (!dataHandler) {
        spdlog::error("VPHairGrowth: TESDataHandler not found");
        return nullptr;
    }

    auto beard = dataHandler->LookupForm<RE::BGSHeadPart>(
        stage.formID,
        stage.pluginName
    );

    if (!beard) {
        spdlog::error(
            "VPHairGrowth: Hair stage {} not found | Plugin: {} | FormID: {:06X}",
            stageIndex + 1,
            stage.pluginName,
            stage.formID
        );
        return nullptr;
    }

    if (beard->type != RE::BGSHeadPart::HeadPartType::kFacialHair) {
        spdlog::error(
            "VPHairGrowth: Beard stage {} is not a beard | Name: {}",
            stageIndex + 1,
            beard->GetName()
        );
        return nullptr;
    }

    spdlog::info(
        "VPHairGrowth: Beard stage {} found: {} | Plugin: {} | FormID: {:06X}",
        stageIndex + 1,
        beard->GetName(),
        stage.pluginName,
        stage.formID
    );

    return beard;
}

std::optional<std::size_t> GetStageIndexFromHair(RE::TESNPC* npc, RE::BGSHeadPart* hair)
{
    if (!npc || !hair) {
        return std::nullopt;
    }

    const auto& stages = GetActiveHairStages(npc);

    for (std::size_t i = 0; i < stages.size(); i++) {
        auto stageHair = GetHairStage(npc, i);

        if (stageHair && stageHair == hair) {
            return i;
        }
    }

    return std::nullopt;
}

std::optional<std::size_t> GetStageIndexFromBeard(RE::BGSHeadPart* beard)
{
    if (!beard) {
        return std::nullopt;
    }

    for (std::size_t i = 0; i < BEARD_STAGES.size(); i++) {
        auto stageBeard = GetBeardStage(i);

        if (stageBeard && stageBeard == beard) {
            return i;
        }
    }

    return std::nullopt;
}

//Toggle spell for entire mod on or off ?
bool IsGrowthEnabled()
{
    auto global = RE::TESForm::LookupByEditorID<RE::TESGlobal>("VPHairGrowthEnabled");

    if (!global) {
        spdlog::error("VPHairGrowth: VPHairGrowthEnabled global not found");
        return true;
    }

    return global->value > 0.0f;
}

//Enough time passed 
bool CanGrowHair()
{
    auto calendar = RE::Calendar::GetSingleton();

    if (!calendar) {
        spdlog::error("VPHairGrowth: Calendar not found");
        return false;
    }

    const float currentDay = calendar->GetDaysPassed();

    if (g_lastGrowthGameDay < 0.0f) {
        g_lastGrowthGameDay = currentDay;

        spdlog::info(
            "VPHairGrowth: Initialized growth timer at day {:.2f}",
            currentDay
        );

        return false;
    }

    const float elapsedDays = currentDay - g_lastGrowthGameDay;
    const float requiredDays = GetRequiredHairGrowthDaysForStage(g_currentHairStageIndex);

    spdlog::info(
        "VPHairGrowth: Growth check | Current stage: {} -> {} | Current day: {:.2f} | Last growth day: {:.2f} | Elapsed: {:.2f} | Required: {:.2f}",
        g_currentHairStageIndex + 1,
        g_currentHairStageIndex + 2,
        currentDay,
        g_lastGrowthGameDay,
        elapsedDays,
        requiredDays
    );

    DebugNotify(
        std::format(
            "Hair {}>{}: {:.1f}/{:.1f} days",
            g_currentHairStageIndex + 1,
            g_currentHairStageIndex + 2,
            elapsedDays,
            requiredDays
        )
    );

    return elapsedDays >= requiredDays;
}

bool CanGrowBeard()
{
    auto calendar = RE::Calendar::GetSingleton();

    if (!calendar) {
        spdlog::error("VPHairGrowth: Calendar not found");
        return false;
    }

    const float currentDay = calendar->GetDaysPassed();

    if (g_lastBeardGrowthGameDay < 0.0f) {
        g_lastBeardGrowthGameDay = currentDay;

        spdlog::info(
            "VPHairGrowth: Initialized beard growth timer at day {:.2f}",
            currentDay
        );

        return false;
    }

    const float elapsedDays = currentDay - g_lastBeardGrowthGameDay;
    const float requiredDays = GetRequiredBeardGrowthDaysForStage(g_currentBeardStageIndex);

    spdlog::info(
        "VPHairGrowth: Beard growth check | Current stage: {} -> {} | Current day: {:.2f} | Last beard growth day: {:.2f} | Elapsed: {:.2f} | Required: {:.2f}",
        g_currentBeardStageIndex + 1,
        g_currentBeardStageIndex + 2,
        currentDay,
        g_lastBeardGrowthGameDay,
        elapsedDays,
        requiredDays
    );

    DebugNotify(
        std::format(
            "Beard {}>{}: {:.1f}/{:.1f} days",
            g_currentBeardStageIndex + 1,
            g_currentBeardStageIndex + 2,
            elapsedDays,
            requiredDays
        )
    );

    return elapsedDays >= requiredDays;
}

//Attend un chargement pour changer cheveux
class LoadingMenuWatcher :
    public RE::BSTEventSink<RE::MenuOpenCloseEvent>
{
public:
    static LoadingMenuWatcher* GetSingleton()
    {
        static LoadingMenuWatcher singleton;
        return std::addressof(singleton);
    }

    RE::BSEventNotifyControl ProcessEvent(
        const RE::MenuOpenCloseEvent* event,
        RE::BSTEventSource<RE::MenuOpenCloseEvent>*)
        override
    {
        if (!event) {
            return RE::BSEventNotifyControl::kContinue;
        }

        if (event->menuName == "Loading Menu") {
            if (event->opening) {
                spdlog::info("VPHairGrowth: Loading Menu opened");
                TryDetectPlayerForHairSwap();
            }
            else {
                spdlog::info("VPHairGrowth: Loading Menu closed");
            }
        }

        return RE::BSEventNotifyControl::kContinue;
    }
};

void RegisterLoadingMenuWatcher()
{
    auto ui = RE::UI::GetSingleton();

    if (ui) {
        ui->AddEventSink<RE::MenuOpenCloseEvent>(LoadingMenuWatcher::GetSingleton());
        spdlog::info("VPHairGrowth: LoadingMenuWatcher registered");
    }
    else {
        spdlog::error("VPHairGrowth: Failed to get RE::UI singleton");
    }
}

void TryGrowHair(RE::PlayerCharacter* player, RE::TESNPC* npc)
{
    auto currentHair = npc->GetCurrentHeadPartByType(RE::BGSHeadPart::HeadPartType::kHair);

    if (!currentHair) {
        spdlog::error("VPHairGrowth: Current hair headpart not found");
        return;
    }

    spdlog::info(
        "VPHairGrowth: Current hair found: {} | FormID: {:08X}",
        currentHair->GetName(),
        currentHair->GetFormID()
    );

    auto currentStage = GetStageIndexFromHair(npc, currentHair);

    if (!currentStage.has_value()) {
        spdlog::info("VPHairGrowth: Current hair is not part of configured growth stages. Growth paused.");

        if (!g_growthPausedByInvalidHair) {
            RE::DebugNotification("VPHair growth stopped");
            g_growthPausedByInvalidHair = true;
        }

        return;
    }

    if (g_growthPausedByInvalidHair) {
        RE::DebugNotification("VPHair growth back on");
        g_growthPausedByInvalidHair = false;
    }

    const std::size_t sourceStageIndex = currentStage.value();
    const std::size_t targetStageIndex = sourceStageIndex + 1;

    g_currentHairStageIndex = sourceStageIndex;

    const auto& activeHairStages = GetActiveHairStages(npc);

    if (targetStageIndex >= activeHairStages.size()) {
        spdlog::info("VPHairGrowth: Hair is already at max stage, skipping");
        return;
    }

    if (!CanGrowHair()) {
        DebugNotify("Hair: not enough time");
        spdlog::info("VPHairGrowth: Not enough time passed for hair growth");
        return;
    }



    auto targetHair = GetHairStage(npc, targetStageIndex);

    if (!targetHair) {
        spdlog::error("VPHairGrowth: Target hair not found");
        return;
    }

    if (currentHair == targetHair) {
        spdlog::info("VPHairGrowth: Current hair is already target hair, skipping swap");
        return;
    }

    spdlog::info(
        "VPHairGrowth: Replacing hair stage {} with stage {} | {} -> {}",
        sourceStageIndex + 1,
        targetStageIndex + 1,
        currentHair->GetName(),
        targetHair->GetName()
    );

    npc->ChangeHeadPart(targetHair);
    player->DoReset3D(true);

    g_currentHairStageIndex = targetStageIndex;

    auto calendar = RE::Calendar::GetSingleton();
    if (calendar) {
        g_lastGrowthGameDay = calendar->GetDaysPassed();
    }

    DebugNotify(
        std::format(
            "Hair grew to stage {}",
            g_currentHairStageIndex + 1
        )
    );

    spdlog::info(
        "VPHairGrowth: Hair growth complete. Current stage is now {}",
        g_currentHairStageIndex + 1
    );
}

void TryGrowBeard(RE::PlayerCharacter* player, RE::TESNPC* npc)
{
    auto currentBeard = npc->GetCurrentHeadPartByType(RE::BGSHeadPart::HeadPartType::kFacialHair);

    if (!currentBeard) {
        spdlog::error("VPHairGrowth: Current beard headpart not found");
        return;
    }

    spdlog::info(
        "VPHairGrowth: Current beard found: {} | FormID: {:08X}",
        currentBeard->GetName(),
        currentBeard->GetFormID()
    );

    auto currentStage = GetStageIndexFromBeard(currentBeard);

    if (!currentStage.has_value()) {
        spdlog::info("VPHairGrowth: Current beard is not part of configured beard stages. Beard growth paused.");

        if (!g_beardPausedByInvalidBeard) {
            RE::DebugNotification("VPHair beard growth stopped");
            g_beardPausedByInvalidBeard = true;
        }

        return;
    }

    if (g_beardPausedByInvalidBeard) {
        RE::DebugNotification("VPHair beard growth back on");
        g_beardPausedByInvalidBeard = false;
    }

    const std::size_t sourceStageIndex = currentStage.value();
    const std::size_t targetStageIndex = sourceStageIndex + 1;

    g_currentBeardStageIndex = sourceStageIndex;

    if (targetStageIndex >= BEARD_STAGES.size()) {
        spdlog::info("VPHairGrowth: Beard is already at max stage, skipping");
        return;
    }

    if (!CanGrowBeard()) {
        DebugNotify("Beard: not enough time");
        spdlog::info("VPHairGrowth: Not enough time passed for beard growth");
        return;
    }

    auto targetBeard = GetBeardStage(targetStageIndex);
    

    if (!targetBeard) {
        spdlog::error("VPHairGrowth: Target beard not found");
        return;
    }

    if (currentBeard == targetBeard) {
        spdlog::info("VPHairGrowth: Current beard is already target beard, skipping swap");
        return;
    }

    spdlog::info(
        "VPHairGrowth: Replacing beard {} with {}",
        currentBeard->GetName(),
        targetBeard->GetName()
    );

    npc->ChangeHeadPart(targetBeard);
    player->DoReset3D(true);

    g_currentBeardStageIndex = targetStageIndex;

    auto calendar = RE::Calendar::GetSingleton();
    if (calendar) {
        g_lastBeardGrowthGameDay = calendar->GetDaysPassed();
    }

    DebugNotify(
        std::format(
            "Beard grew to stage {}",
            g_currentBeardStageIndex + 1
        )
    );

    spdlog::info(
        "VPHairGrowth: Beard growth complete. Current stage is now {}",
        g_currentBeardStageIndex + 1
    );
}

void TryDetectPlayerForHairSwap()
{
    auto player = RE::PlayerCharacter::GetSingleton();

    if (!player) {
        spdlog::error("VPHairGrowth: PlayerCharacter not found");
        return;
    }

    auto npc = player->GetActorBase();

    

    if (!npc) {
        spdlog::error("VPHairGrowth: Player ActorBase not found");
        return;
    }

    DebugNotify("VPHair: LoadingMenu check");



    if (!IsGrowthEnabled()) {
        spdlog::info("VPHairGrowth: Growth disabled by toggle spell");
        return;
    }

    if (g_config.enableHairGrowth) {
        TryGrowHair(player, npc);
    }

    if (g_config.enableBeardGrowth && !IsFemalePlayer(npc)) {
        TryGrowBeard(player, npc);
    }
   
}

bool AdjustHairStage(int delta)
{
    auto player = RE::PlayerCharacter::GetSingleton();
    if (!player) {
        spdlog::error("VPHairGrowth: AdjustHairStage failed, player not found");
        return false;
    }

    auto npc = player->GetActorBase();
    if (!npc) {
        spdlog::error("VPHairGrowth: AdjustHairStage failed, ActorBase not found");
        return false;
    }

    auto currentHair = npc->GetCurrentHeadPartByType(RE::BGSHeadPart::HeadPartType::kHair);
    auto currentStage = GetStageIndexFromHair(npc, currentHair);

    if (currentStage.has_value()) {
        g_currentHairStageIndex = currentStage.value();
    }

    const int oldStage = static_cast<int>(g_currentHairStageIndex);
    const auto& activeHairStages = GetActiveHairStages(npc);
    const int maxStage = static_cast<int>(activeHairStages.size()) - 1;
    const int newStage = std::clamp(oldStage + delta, 0, maxStage);

    if (newStage == oldStage) {
        spdlog::info("VPHairGrowth: Manual hair stage unchanged, already at limit {}", oldStage + 1);
        return true;
    }

    auto targetHair = GetHairStage(npc, static_cast<std::size_t>(newStage));
    if (!targetHair) {
        spdlog::error("VPHairGrowth: Manual hair target not found");
        return false;
    }

    npc->ChangeHeadPart(targetHair);
    player->DoReset3D(true);

    g_currentHairStageIndex = static_cast<std::size_t>(newStage);

    auto calendar = RE::Calendar::GetSingleton();
    if (calendar) {
        g_lastGrowthGameDay = calendar->GetDaysPassed();
    }

    spdlog::info(
        "VPHairGrowth: Manual hair stage applied immediately: {} -> {}",
        oldStage + 1,
        newStage + 1
    );

    return true;
}

bool AdjustBeardStage(int delta)
{

   

    auto player = RE::PlayerCharacter::GetSingleton();
    if (!player) {
        spdlog::error("VPHairGrowth: AdjustBeardStage failed, player not found");
        return false;
    }

    auto npc = player->GetActorBase();
    if (!npc) {
        spdlog::error("VPHairGrowth: AdjustBeardStage failed, ActorBase not found");
        return false;
    }
    if (IsFemalePlayer(npc)) {
        spdlog::info("VPHairGrowth: Beard adjustment skipped for female player");
        return true;
    }

    auto currentBeard = npc->GetCurrentHeadPartByType(RE::BGSHeadPart::HeadPartType::kFacialHair);
    auto currentStage = GetStageIndexFromBeard(currentBeard);

    if (currentStage.has_value()) {
        g_currentBeardStageIndex = currentStage.value();
    }

    const int oldStage = static_cast<int>(g_currentBeardStageIndex);
    const int maxStage = static_cast<int>(BEARD_STAGES.size()) - 1;
    const int newStage = std::clamp(oldStage + delta, 0, maxStage);

    if (newStage == oldStage) {
        spdlog::info("VPHairGrowth: Manual beard stage unchanged, already at limit {}", oldStage + 1);
        return true;
    }

    auto targetBeard = GetBeardStage(static_cast<std::size_t>(newStage));
    if (!targetBeard) {
        spdlog::error("VPHairGrowth: Manual beard target not found");
        return false;
    }

    npc->ChangeHeadPart(targetBeard);
    player->DoReset3D(true);

    g_currentBeardStageIndex = static_cast<std::size_t>(newStage);

    auto calendar = RE::Calendar::GetSingleton();
    if (calendar) {
        g_lastBeardGrowthGameDay = calendar->GetDaysPassed();
    }

    spdlog::info(
        "VPHairGrowth: Manual beard stage applied immediately: {} -> {}",
        oldStage + 1,
        newStage + 1
    );

    return true;
}

bool AdvanceHair(RE::StaticFunctionTag*)
{
    RE::DebugNotification("AdvanceHair called");
    spdlog::critical("VPHair TEST: AdvanceHair native called");
    return AdjustHairStage(+1);
}

bool RegressHair(RE::StaticFunctionTag*)
{
    RE::DebugNotification("RegressHair called");
    spdlog::critical("VPHair TEST: RegressHair native called");
    return AdjustHairStage(-1);
}

bool AdvanceBeard(RE::StaticFunctionTag*)
{
    RE::DebugNotification("AdvanceBeard called");
    spdlog::critical("VPHair TEST: AdvanceBeard native called");
    return AdjustBeardStage(+1);
}

bool RegressBeard(RE::StaticFunctionTag*)
{
    RE::DebugNotification("RegressBeard called");
    spdlog::critical("VPHair TEST: RegressBeard native called");
    return AdjustBeardStage(-1);
}

bool RegisterPapyrusFunctions(RE::BSScript::IVirtualMachine* vm)
{
    vm->RegisterFunction("AdvanceHair", "VPHairGrowthNative", AdvanceHair);
    vm->RegisterFunction("RegressHair", "VPHairGrowthNative", RegressHair);
    vm->RegisterFunction("AdvanceBeard", "VPHairGrowthNative", AdvanceBeard);
    vm->RegisterFunction("RegressBeard", "VPHairGrowthNative", RegressBeard);

    spdlog::info("VPHairGrowth: Papyrus native functions registered");

    return true;
}



void MessageHandler(SKSE::MessagingInterface::Message* a_msg)
{
    switch (a_msg->type) {
    case SKSE::MessagingInterface::kDataLoaded:
        RE::DebugNotification("DataLoaded");
        LoadConfig();
        RegisterLoadingMenuWatcher();
        break;

    case SKSE::MessagingInterface::kPostLoad:
        spdlog::info("VPHairGrowth: kPostLoad received");
        break;

    case SKSE::MessagingInterface::kPreLoadGame:
        spdlog::info("VPHairGrowth: kPreLoadGame received");
        break;

    case SKSE::MessagingInterface::kPostLoadGame:
        spdlog::info("VPHairGrowth: kPostLoadGame received");
        break;

    case SKSE::MessagingInterface::kNewGame:
        spdlog::info("VPHairGrowth: kNewGame received");
        break;
    }
}

SKSEPluginLoad(const SKSE::LoadInterface* skse)
{
    SKSE::Init(skse);
    RE::DebugNotification("VPHair DLL Loaded");
    SetupLog();
    spdlog::critical("VPHairGrowth TEST BUILD - NEW DLL LOADED");
    
    

    auto papyrus = SKSE::GetPapyrusInterface();
    if (!papyrus || !papyrus->Register(RegisterPapyrusFunctions)) {
        spdlog::critical("VPHairGrowth: failed to register Papyrus functions");
        return false;
    }

    auto messaging = SKSE::GetMessagingInterface();

    if (!messaging || !messaging->RegisterListener("SKSE", MessageHandler)) {
        spdlog::critical("VPHairGrowth: failed to register SKSE messaging listener");
        return false;
    }

    spdlog::info("VPHairGrowth: SKSE messaging listener registered");

    return true;
}