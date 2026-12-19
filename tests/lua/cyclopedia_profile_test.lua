-- Stop init.lua at the first native call, after loading the real server presets.
local ready = {}
g_app = {setName = function() error(ready) end}
local ok, reason = pcall(dofile, 'init.lua')
assert(not ok and reason == ready)
dofile('modules/client_entergame/entergame.lua')

local function upvalue(fn, name, value)
    for i = 1, 100 do
        local key, current = debug.getupvalue(fn, i)
        if key == name then
            if value then debug.setupvalue(fn, i, value) end
            return current
        end
        if not key then break end
    end
    error('missing upvalue ' .. name)
end

local list = upvalue(EnterGame.loginSuccess, 'onCharacterList')
local noop = function() end
upvalue(list, 'enterGame', {getChildById = function()
    return {isChecked = function() return false end}
end})
EnterGame.clearAccountFields = noop
ServerList = {add = noop, setServerAccount = noop, setServerPassword = noop}
g_settings = {set = noop, getNumber = noop}
CharacterList = {create = noop, show = noop}
GameCanaryCyclopediaDefence = 138
local version, enabled
g_game = {
    getClientVersion = function() return version end,
    setFeature = function(feature, value)
        assert(feature == GameCanaryCyclopediaDefence)
        enabled = value
    end
}

local function selectServer(host, port, clientVersion, expected)
    G = {host = host, port = port}
    version = clientVersion
    list(nil, {}, {})
    assert(enabled == expected, host)
end

local canary = 'http://127.0.0.1:8080/login.php'
selectServer(canary, 8080, 1525, true)
selectServer('http://127.0.0.1:8088/login', 8088, 1525, false)
selectServer(canary, 8080, 1525, true)
selectServer('other', 7171, 1525, false)
selectServer(canary, 8080, 1513, false)
selectServer(canary, 7171, 1525, false)
print('PASS: Cyclopedia defence profile')
