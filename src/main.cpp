#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/binding/FLAlertLayer.hpp>
#include <filesystem>
#include <Geode/utils/file.hpp> 
#include <imes.luauapi/include/LuauAPI.hpp>

using namespace geode::prelude;
namespace lua = imes::luauapi;

struct PackInfo {
    std::string id;
    std::string version;
};

PackInfo getPackInfoFromZip(const std::filesystem::path& zipPath) {
    geode::log::info("Checking ZIP file at: {}", geode::utils::string::pathToString(zipPath));
    
    if (!std::filesystem::exists(zipPath)) {
        geode::log::warn("ZIP file not found!");
        return {"", ""};
    }

    auto unzipRes = geode::utils::file::Unzip::create(zipPath);
    if (!unzipRes) {
        geode::log::error("Failed to open ZIP file! The file might be corrupt.");
        return {"", ""};
    }
    auto& unzip = unzipRes.unwrap();
    
    auto dataRes = unzip.extract("pack.json");
    if (!dataRes) {
        geode::log::error("pack.json not found inside the ZIP!");
        return {"", ""}; 
    }

    auto data = dataRes.unwrap();
    std::string jsonStr(data.begin(), data.end()); 
    
    geode::log::info("Successfully read contents of pack.json:\n{}", jsonStr);

    try {
        auto parseRes = matjson::parse(jsonStr);
        if (!parseRes) {
            geode::log::error("Failed to parse text into JSON!");
            return {"", ""};
        }
        
        auto json = parseRes.unwrap();
        std::string packId = "";
        std::string packVer = "";

        if (json.contains("id") && json["id"].isString()) {
            packId = json["id"].asString().unwrap(); 
        }
        if (json.contains("version") && json["version"].isString()) {
            packVer = json["version"].asString().unwrap(); 
        }

        geode::log::info("Extraction Successful -> ID: '{}' | Version: '{}'", packId, packVer);
        return {packId, packVer};
        
    } catch (const std::exception& e) {
        geode::log::error("A fatal error occurred while reading JSON: {}", e.what());
    }
    return {"", ""};
}

$on_mod(Loaded) {
    auto mod = geode::Mod::get();
    auto packsDir = geode::dirs::getGeodeDir() / "config" / "geode.texture-loader" / "packs";
    
    bool hasStable = std::filesystem::exists(packsDir / "NovaUi.zip");
    bool hasExt = std::filesystem::exists(packsDir / "NovaUi_Extension.zip");

    geode::log::info("Starting Mod... Stable version: {}, Extension version: {}", hasStable, hasExt);

    if (!hasStable && !hasExt) {
        geode::log::info("No NovaUI TP file found. Resetting to v0.0.0.");
        mod->setSavedValue<std::string>("novaui_version", "v0.0.0");
        mod->setSavedValue<std::string>("novaui_type", "");
    } else {
        std::filesystem::path currentZip = hasExt ? (packsDir / "NovaUi_Extension.zip") : (packsDir / "NovaUi.zip");
        PackInfo info = getPackInfoFromZip(currentZip);
        
        geode::log::info("Pack ID validation result -> {}", info.id);

        if (info.id == "DANZGAME.Nova_Ui" || info.id == "DANZGAME.Nova_Ui-exten") {
            if (!info.version.empty()) {
                std::string installedVer = info.version;
                if (installedVer[0] != 'v') installedVer = "v" + installedVer;
                
                mod->setSavedValue<std::string>("novaui_version", installedVer);
                geode::log::info("NovaUI VALID! Mod memory changed to: {}", installedVer);
            } else {
                geode::log::warn("ID matches, but Version is empty");
                mod->setSavedValue<std::string>("novaui_version", "v0.0.0");
            }
        } else {
            geode::log::warn("ID '{}' does not match NovaUI requirements! Resetting mod...", info.id);
            mod->setSavedValue<std::string>("novaui_version", "v0.0.0");
            mod->setSavedValue<std::string>("novaui_type", "");
        }
    }

    geode::log::info("Running Texture.luau...");
    auto result = lua::runFile(mod->getResourcesDir(), "Texture.luau");
    if (result.isErr()) {
        log::error("Script failed to run: {}", result.unwrapErr());
    }
}

class $modify(MyMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        this->schedule(schedule_selector(MyMenuLayer::checkDownloadedFile), 1.0f);
        return true;
    }

    void checkDownloadedFile(float dt) {
        auto mod = geode::Mod::get();
        auto configDir = mod->getConfigDir();
        auto downloadedZip = configDir / "NovaUi_Extension.zip";
        auto packsDir = geode::dirs::getGeodeDir() / "config" / "geode.texture-loader" / "packs";

        if (std::filesystem::exists(downloadedZip)) {
            this->unschedule(schedule_selector(MyMenuLayer::checkDownloadedFile));

            if (!std::filesystem::exists(packsDir)) {
                std::filesystem::create_directories(packsDir);
            }

            std::string type = mod->getSavedValue<std::string>("novaui_type");
            if (type.empty()) type = "Stable";
            std::string targetFileName = (type == "Extension") ? "NovaUi_Extension.zip" : "NovaUi.zip";
            auto finalZip = packsDir / targetFileName;

            try {
                std::filesystem::remove(packsDir / "NovaUi.zip");
                std::filesystem::remove(packsDir / "NovaUi_Extension.zip");

                std::filesystem::copy(downloadedZip, finalZip, std::filesystem::copy_options::overwrite_existing);
                std::filesystem::remove(downloadedZip);
                
                FLAlertLayer::create(
                    "NovaUI Installer",
                    "Nova UI: Extension successfully installed!\nPlease restart the game and activate it in the Texture Loader.",
                    "OK"
                )->show();
                
            } catch (const std::exception& e) {
                geode::log::error("Failed to move texture pack: {}", e.what());
                FLAlertLayer::create("Move Error", std::string("Failed to move file:\n") + e.what(), "OK")->show();
            }
        }
    }
};