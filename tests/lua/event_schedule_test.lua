dofile('modules/corelib/json.lua')
dofile('modules/client_entergame/entergame.lua')

local body, warning, events, timestamp
Services = {status = 'local'}
HTTP = {post = function(url, payload, callback)
    assert(url == Services.status and json.decode(payload).type == 'eventschedule')
    callback(body)
end}
g_logger = {warning = function(message) warning = message end}
modules = {client_bottommenu = {
    setEventsSchedulerTimestamp = function(value) timestamp = value end,
    setEventsSchedulerCalender = function(value) events = value end
}}

local function receive(message)
    body, warning, timestamp, events = message, nil, false, nil
    EnterGame.postEventScheduler()
end

receive('{"eventlist":[{"name":"Festival","startdate":100,"enddate":200,"colorlight":"#aa0000","colordark":"#440000"}],"lastupdatetimestamp":1234}')
assert(not warning and events[1].name == 'Festival' and timestamp == 1234)
receive(' [ ] ')
assert(not warning and #events == 0 and timestamp == nil)
receive('{"eventlist":[],"lastupdatetimestamp":42}')
assert(not warning and #events == 0 and timestamp == 42)
receive('{"errorMessage":"unavailable","errorCode":17}')
assert(warning:find('unavailable') and not events)
for _, invalid in ipairs({'bad', '[{}]', '{}', 'null', '{"eventlist":1}'}) do
    receive(invalid)
    assert(warning and not events and timestamp == false, invalid)
end
-- The empty response must also clear a previously displayed date and both lists.
dofile('modules/client_bottommenu/bottommenu.lua')
local function bind(fn, name, widget)
    for i = 1, 100 do
        local key = debug.getupvalue(fn, i)
        if key == name then
            debug.setupvalue(fn, i, widget)
            return
        end
        if not key then break end
    end
    error('missing upvalue ' .. name)
end
local date, today, upcoming = 'old', true, true
bind(setEventsSchedulerTimestamp, 'calendarCurrentDate', {setText = function(_, s) date = s end})
bind(reloadEventsSchedulerCalender, 'activeScheduleEvent', {clearEvents = function() today = false end})
bind(reloadEventsSchedulerCalender, 'upcomingScheduleEvent', {clearEvents = function() upcoming = false end})
modules.client_bottommenu = _G
for _, invalid in ipairs({
    '{"eventlist":[1],"lastupdatetimestamp":42}',
    '{"eventlist":[{}],"lastupdatetimestamp":42}',
    '{"eventlist":{"item":true},"lastupdatetimestamp":42}',
    '{"eventlist":[{"startdate":20,"enddate":10}],"lastupdatetimestamp":42}'
}) do
    receive(invalid)
    assert(warning and date == 'old' and today and upcoming, invalid)
end
receive('[]')
assert(not warning and date == '' and not today and not upcoming)
print('PASS: event schedule responses')
