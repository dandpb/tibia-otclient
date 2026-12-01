-- Run from the repository root with luajit tests/lua/wheel_points_tooltip_test.lua.
dofile('modules/game_wheel/classes/wheelclass.lua')

local function setTooltip(self, value) self.tooltip = value end
local points = {
  setTooltip = setTooltip,
  setText = function(self, value) self.text = value end,
}
local description = {setTooltip = setTooltip}
wheelOfDestinyWindow = {selection = {points = points, pointsDesc = description}}
wheelPanel = {recursiveGetChildById = function() return {} end}
WheelOfDestiny.canAddPoints = function() return true end
WheelOfDestiny.insertPoint = function() end
WheelOfDestiny.onCreate = function() end
WheelPointTooltip = 'Level %d, gems %d, bonus %d'
tr = string.format
table.reserve = function() return {} end
g_things = {
  getCyclopediaItemName = function(id)
    return id == 43946 and 'Abridged Promotion Scroll' or ''
  end,
}

local slots = {}
WheelBonus = {}
for i = 1, 36 do
  slots[i] = 0
  WheelBonus[i - 1] = {maxPoints = 50}
end

local header = '\nYou have received bonus promotion points by using the following items:'
local function checkTooltip(expected)
  assert(description.tooltip == expected, description.tooltip)
  assert(points.tooltip == expected, points.tooltip)
end

WheelOfDestiny.create(1, 1, 1, 5, 50, 30, slots, {43946, 43947}, {}, {}, {3}, {}, 0,
  {[43946] = 3, [43947] = 5})
checkTooltip('Level 50, gems 1, bonus 30' .. header ..
  '\nAbridged Promotion Scroll (3 points)\nItem #43947 (5 points)')
assert(points.text == '[7]81 / 81', points.text)

-- A legacy callback supplies scroll IDs without point values, even after a modern one.
WheelOfDestiny.create(1, 1, 1, 5, 50, 3, slots, {43946}, {}, {}, {}, {}, 0)
checkTooltip('Level 50, gems 0, bonus 3' .. header .. '\nAbridged Promotion Scroll')

-- Quest and task shop bonuses can be positive when the character owns no scrolls.
WheelOfDestiny.create(1, 1, 1, 5, 50, 20, slots, {}, {}, {}, {}, {}, 0)
checkTooltip('Level 50, gems 0, bonus 20')
assert(points.text == '[7]70 / 70', points.text)
print('Wheel points tooltip tests passed')
