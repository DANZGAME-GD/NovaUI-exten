local web = geode.utils.web
local api_url = "https://api.github.com/repos/DANZGAME-GD/NovaUI/releases/latest"
local hasCheckedUpdate = false

local function downloadAndSave(url, version)
    local dl_req = web.newRequest()
    dl_req:userAgent("NovaUI-Updater")
    
    local notif = geode.Notification.create("Downloading NovaUI...", 1, 3.0)
    if notif then notif:show() end

    dl_req:get(url, function(res, err)
        if res and res:ok() then
            res:saveTo("config", "NovaUi_Extension.zip")
            pcall(function()
                geode.Mod.setSavedValue("novaui_version", version)
            end)  
        else
            print("[NovaUI-Error] Download Gagal: " .. tostring(err))
        end
    end)
end

geode.hook("geode.gd.MenuLayer:init/0", {
    after = function(self, ret)
        if ret and not hasCheckedUpdate then
            hasCheckedUpdate = true 
            
            task.delay(0.5, function()
                local savedVersion = "v0.0.0"
                
                pcall(function()
                    local v = geode.Mod.getSavedValue("novaui_version")
                    if type(v) == "string" and v ~= "" then savedVersion = v end
                end)
                
                local req = web.newRequest()
                req:userAgent("NovaUI-Updater")
                req:get(api_url, function(response, err)
                    if response and response:ok() then
                        local jsonData = response:json()
                        if jsonData then
                            local latest_version = jsonData.tag_name
                            local download_url = "https://github.com/DANZGAME-GD/NovaUI/releases/download/" .. latest_version .. "/NovaUi_Extension.zip"
                            
                            if savedVersion == "v0.0.0" then
                                pcall(function()
                                    geode.createQuickPopup(
                                        "Install Nova Ui",
                                        "NovaUI is not installed!\nWant to download the latest version (" .. latest_version .. ") now?",
                                        "Later", "Install",
                                        function(popup, btn2_clicked)
                                            if btn2_clicked then
                                                downloadAndSave(download_url, latest_version)
                                            end
                                        end, true, true
                                    )
                                end)
                            elseif latest_version ~= savedVersion then
                                pcall(function()
                                    geode.createQuickPopup(
                                        "Update Available",
                                        "A new version (" .. latest_version .. ") is available!\nWant to update?",
                                        "Later", "Update",
                                        function(p, btn2)
                                            if btn2 then
                                                downloadAndSave(download_url, latest_version)
                                            end
                                        end, true, true
                                    )
                                end)
                            else
                                local notif = geode.Notification.create("Nova UI is already on the latest version", 2, 3.0)
                                if notif then notif:show() end
                            end
                        end
                    end
                end)
            end)
        end
        return ret
    end
})