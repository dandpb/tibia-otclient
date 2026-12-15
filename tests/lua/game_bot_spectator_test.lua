-- luajit tests/lua/game_bot_spectator_test.lua [optional baseline bot.lua]
-- Real bot/profile entry points, sandboxed with no network or credential access.
local function loadSandbox(path)
    local environment = setmetatable({}, {__index = _G})
    local chunk = assert(loadfile(path))
    setfenv(chunk, environment)()
    return environment
end

local function setUpvalue(fn, wanted, value)
    for i = 1, 100 do
        local name = debug.getupvalue(fn, i)
        if not name then break end
        if name == wanted then
            debug.setupvalue(fn, i, value)
            return
        end
    end
    error('Missing upvalue: ' .. wanted)
end

local bot = loadSandbox(arg[1] or 'mods/game_bot/bot.lua')
local profiles = loadSandbox('mods/client_profiles/profiles.lua')
local executions, loads, saves, clears, writes = 0, 0, 0, 0, 0
local enabled, status
local settings = {['Grizzle Alyronia_1500'] = {enabled = true, config = 'legacy'}}
g_game = {
    isOnline = function() return true end,
    getCharacterName = function() return 'Grizzle Alyronia' end,
    getClientVersion = function() return 1500 end,
}
g_settings = {
    getNode = function() return settings end,
    getNumber = function() return 1 end,
    setNode = function() writes = writes + 1 end,
    save = function() writes = writes + 1 end,
}
g_resources = {
    directoryExists = function() return true end,
    fileExists = function() return false end,
}
modules = {
    game_bot = bot,
    game_topbar = {refresh = function() end},
    game_actionbar = {refresh = function() end},
    game_mainpanel = {getButton = function() return nil end},
}
local button = {setOn = function(_, value) enabled = value end}
setUpvalue(bot.refresh, 'enableButton', button)
setUpvalue(bot.refresh, 'statusLabel', {
    setOn = function() end,
    setText = function(_, value) status = value end,
})
local config = {
    options = {{text = 'legacy'}},
    setCurrentOption = function(self, text) self.current = {text = text} end,
    getCurrentOption = function(self) return self.current end,
}
setUpvalue(bot.refresh, 'configList', config)
bot.save = function() saves = saves + 1 end
bot.clear = function() clears = clears + 1 end
bot.loadConfigsList = function() loads = loads + 1 end
bot.executeBot = function() executions = executions + 1; return {} end
bot.check = function() end
-- Keep the real post-startup height update in the normal-owner path.
for i = 1, 100 do
    local name, value = debug.getupvalue(bot.refresh, i)
    if not name then break end
    if name == 'updateBotTabsHeight' then
        setUpvalue(value, 'botTabs', {
            updateLayout = function() end,
            getLayout = function() return nil end,
            isOn = function() return false end,
            setHeight = function() end,
        })
        break
    end
end

for _, account in ipairs({'@cast', '@CAST', '@livestream', '@LiveStream'}) do
    G = {account = account}
    bot.refresh()
    profiles.collectiveReload()
    assert(executions == 0, 'spectator startup/profile refresh must not execute client bot scripts')
    assert(loads == 0 and saves == 0 and writes == 0, 'spectator must preserve saved owner state')
    assert(clears > 0 and enabled == false, 'spectator must leave local automation inactive')
    assert(status and status:find('spectator', 1, true), 'spectator status must explain inactivity')
    assert(settings['Grizzle Alyronia_1500'].enabled == true, 'owner preference must stay enabled')
end

G = {account = 'owner'}
bot.refresh()
assert(executions == 1 and enabled == true, 'normal owner must retain enabled automation')
local owner = settings['Grizzle Alyronia_1500']
for _, preference in ipairs({true, false}) do
    for _, account in ipairs({'@cast', '@livestream'}) do
        owner.enabled = preference
        G = {account = 'owner'}
        bot.refresh()
        -- The widgets survive logout. Exercise the handlers installed by the owner
        -- both before the scheduled refresh and after a profile reload.
        local click, selectConfig = button.onClick, config.onOptionChange
        local previousRuns, previousWrites = executions, writes
        G = {account = account}
        click(button)
        bot.refresh()
        profiles.collectiveReload()
        config:setCurrentOption('other')
        selectConfig(config)
        assert(writes == previousWrites, 'spectator controls must not write settings')
        assert(owner.enabled == preference and owner.config == 'legacy', 'owner settings changed')
        assert(executions == previousRuns and enabled == false, 'spectator controls started the bot')
    end
end

G = {account = 'owner'}
owner.enabled = false
local beforeReturn = executions
bot.refresh()
assert(executions == beforeReturn and enabled == false, 'user-disabled automation must stay disabled')
button:onClick()
assert(executions == beforeReturn + 1 and owner.enabled and enabled, 'owner must be able to re-enable')
config:setCurrentOption('other')
config:onOptionChange()
assert(owner.config == 'other' and writes == 4, 'owner controls must still save their choices')
local beforeOffline = executions
g_game.isOnline = function() return false end
G = nil
button:onClick()
config:setCurrentOption('legacy')
config:onOptionChange()
bot.refresh()
assert(writes == 4 and owner.enabled and owner.config == 'other', 'offline controls changed settings')
assert(executions == beforeOffline, 'offline refresh must remain inactive')
print('PASS: spectator startup/profile callbacks stay available without executing scripts or changing owner settings')
