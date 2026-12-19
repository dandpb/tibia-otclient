#include <gtest/gtest.h>
#include <climits>

#include "client/game.h"
#include "client/gameconfig.h"
#include "client/protocolcodes.h"
#include "client/protocolgame.h"
#include "framework/luaengine/luainterface.h"
#include "framework/net/inputmessage.h"
#include "framework/net/outputmessage.h"

namespace {
void runLua(std::string_view script)
{
    g_lua.loadBuffer(script, "protocol_cyclopedia_test");
    g_lua.safeCall(0, 0);
}

void addDecimal(OutputMessage& packet, uint32_t value)
{
    packet.addU8(0);
    packet.addU32(INT_MAX + value);
}

// Canary 87cd16e2, sendCyclopediaCharacterDefenceStats and calculateAbsorbValues.
void addDefence(OutputMessage& packet, bool canary, uint8_t resistances)
{
    packet.addU8(0xDA);
    packet.addU8(14);
    packet.addU8(0);
    for (uint32_t n = 1; n <= 5; ++n)
        addDecimal(packet, n); // Dodge
    packet.addU32(500);
    packet.addU16(250);
    addDecimal(packet, 25);
    packet.addU16(3); // Reflection
    packet.addU16(42); // Armor
    packet.addU16(4); // Mantra
    packet.addU16(50);
    packet.addU16(15);
    packet.addU8(6);
    packet.addU16(80);
    packet.addU16(7);
    if (!canary)
        packet.addU16(11);
    for (uint32_t n = 10; n <= 14; ++n)
        addDecimal(packet, n); // Mitigation
    if (!canary)
        addDecimal(packet, 15);
    packet.addU8(resistances);
    for (int i = 0; i < resistances; ++i) {
        packet.addU8(4);
        packet.addU8(i + 1);
        addDecimal(packet, 20 + i);
    }
}
} // namespace

class ProtocolGameCyclopediaTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        g_lua.init();
        g_lua.registerClass<Protocol>();
        g_lua.registerClass<ProtocolGame, Protocol>();
        runLua(R"(
            events = {}
            g_game = {
                onCyclopediaCharacterDefenceStats = function(data)
                    table.insert(events, data)
                end,
                onChangeWorldTime = function(h, m)
                    table.insert(events, h * 60 + m)
                end
            }
        )");
        g_gameConfig.setLastSupportedVersion(1525);
        g_game.setClientVersion(1525);
        g_game.setProtocolVersion(1525);
        g_game.enableFeature(Otc::GameLoginPending);
        g_game.enableFeature(Otc::GameVocationMonk);
    }

    void TearDown() override
    {
        g_game.setProtocolVersion(0);
        g_game.setClientVersion(0);
        g_gameConfig.setLastSupportedVersion(previousMaxVersion);
        g_lua.terminate();
    }

    void parse(OutputMessage& packet, bool canary)
    {
        g_game.setFeature(Otc::GameCanaryCyclopediaDefence, canary);
        packet.addU8(Proto::GameServerWorldTime);
        packet.addU8(17);
        packet.addU8(43);
        auto message = std::make_shared<InputMessage>();
        message->setBuffer(std::string(packet.getBuffer()));
        message->setReadPos(message->getMaxHeaderSize());
        std::make_shared<ProtocolGame>()->parseMessage(message);
        EXPECT_EQ(0, message->getUnreadSize());
        runLua(R"(
            assert(#events == 2 and events[2] == 17 * 60 + 43)
            local d = events[1]
            assert(d.shieldingSkill == 80 and d.defenseWheel == 7)
            assert(d.mitigation == 10 and d.mitigationWheel == 14)
        )");
    }

private:
    const uint16_t previousMaxVersion = g_gameConfig.getLastSupportedVersion();
};

TEST_F(ProtocolGameCyclopediaTest, CanaryDefencePreservesNextOpcode)
{
    OutputMessage packet;
    addDefence(packet, true, 0);
    parse(packet, true);
    runLua("assert(events[1].mitigationCombatTactics == 0 and #events[1].resistances == 0)");
}

TEST_F(ProtocolGameCyclopediaTest, CanaryDefenceReadsBothResistances)
{
    OutputMessage packet;
    addDefence(packet, true, 2);
    parse(packet, true);
    runLua(R"(
        local r = events[1].resistances
        assert(#r == 2 and r[1].element == 1 and r[1].value == 20)
        assert(r[2].element == 2 and r[2].value == 21)
    )");
}

TEST_F(ProtocolGameCyclopediaTest, Standard1525RetainsCombatTactics)
{
    OutputMessage packet;
    addDefence(packet, false, 1);
    parse(packet, false);
    runLua("assert(events[1].mitigationCombatTactics == 15 and events[1].resistances[1].value == 20)");
}
