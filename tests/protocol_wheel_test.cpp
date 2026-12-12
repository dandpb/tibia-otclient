#include <gtest/gtest.h>
#include <charconv>
#include <filesystem>
#include <fstream>
#include <iterator>

#include "client/game.h"
#include "client/gameconfig.h"
#include "client/protocolcodes.h"
#include "client/protocolgame.h"
#include "framework/luaengine/luainterface.h"
#include "framework/net/inputmessage.h"
#include "framework/net/outputmessage.h"

namespace {

constexpr uint32_t ownerId = 0x10000001;

void addWheelHeader(OutputMessage& packet, bool canView)
{
    packet.addU8(Proto::GameServerOpenWheelWindow);
    packet.addU32(ownerId);
    packet.addU8(canView ? 1 : 0);
}

// Canary checks this exact payload against its production serializer.
void addCurrentMonkWheel(OutputMessage& packet)
{
    const auto path = std::filesystem::path(__FILE__).parent_path() / "contracts" / "wheel-1525.hex";
    std::ifstream file(path);
    std::string hex;
    ASSERT_TRUE(std::getline(file, hex)) << "Missing or empty Wheel contract: " << path;
    constexpr size_t payloadBytes = 245;
    ASSERT_EQ(hex.size(), 2 * payloadBytes) << path;
    ASSERT_EQ(file.peek(), std::ifstream::traits_type::eof()) << "Expected a single hex line in " << path;
    for (size_t i = 0; i < hex.size(); i += 2) {
        uint8_t byte = 0;
        const auto* first = hex.data() + i;
        const auto result = std::from_chars(first, first + 2, byte, 16);
        ASSERT_TRUE(result.ec == std::errc{} && result.ptr == first + 2) << "Invalid hex at offset " << i;
        packet.addU8(byte);
    }
}

// Historical Canary 15.13 (3d14df709) used a single quest-bonus byte.
void addLegacyMonkWheel(OutputMessage& packet)
{
    addWheelHeader(packet, true);
    packet.addU8(1); // Can redistribute points.
    packet.addU8(5); // Monk.
    packet.addU16(200);
    packet.addU16(13); // Three scroll points and ten quest points.
    for (int slot = 1; slot <= 36; ++slot)
        packet.addU16(slot == 15 ? 50 : 0);
    packet.addU16(1);
    packet.addU16(43946); // Abridged promotion scroll.
    packet.addU8(3);
    packet.addU8(10);

    packet.addU8(1); // One active gem, at index zero in the revealed list.
    packet.addU16(0);
    packet.addU16(1);
    packet.addU16(0);
    packet.addU8(1); // Locked.
    packet.addU8(0); // Green affinity.
    packet.addU8(2); // Greater quality carries all three modifiers.
    packet.addU8(31);
    packet.addU8(3);
    packet.addU8(76);

    constexpr uint8_t basicModifiers[] = {
        0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22,
        23, 24, 25, 26, 27, 28, 29, 30, 31, 33, 34, 35, 36, 37, 38, 39, 40, 41, 44, 45, 46, 47, 48,
    };
    constexpr uint8_t monkModifiers[] = {
        0, 1, 2, 3, 5, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93,
    };
    packet.addU8(static_cast<uint8_t>(std::size(basicModifiers)));
    for (const auto position : basicModifiers) {
        packet.addU8(position);
        packet.addU8(position == 48 ? 2 : 0);
    }
    packet.addU8(static_cast<uint8_t>(std::size(monkModifiers)));
    for (const auto position : monkModifiers) {
        packet.addU8(position);
        packet.addU8(position == 93 ? 3 : 0);
    }
}

void addWorldTime(OutputMessage& packet)
{
    // Canary ProtocolGame::sendTibiaTime writes hours and minutes.
    packet.addU8(Proto::GameServerWorldTime);
    packet.addU8(17);
    packet.addU8(43);
}

void runLua(std::string_view script)
{
    g_lua.loadBuffer(script, "protocol_wheel_test");
    g_lua.safeCall(0, 0);
}

void checkMonkWheel()
{
    runLua(R"(
        local w = events[1]
        assert(w.kind == 'wheel' and w.n == 14)
        assert(w[1] == 0x10000001 and w[2] == 1 and w[3] == 1 and w[4] == 5)
        assert(w[5] == 200 and w[6] == 13)
        assert(#w[7] == 36 and w[7][15] == 50 and w[7][36] == 0)
        assert(#w[8] == 1 and w[8][1] == 43946)
        assert(#w[9] == 1 and w[9][1] == 0 and #w[10] == 1)
        local gem = w[10][1]
        assert(gem.gemID == 0 and gem.locked == 1 and gem.gemDomain == 0 and gem.gemType == 2)
        assert(gem.lesserBonus == 31 and gem.regularBonus == 3 and gem.supremeBonus == 76)
        assert(w[11][0] == 0 and w[11][48] == 2 and w[12][0] == 0 and w[12][93] == 3)
        assert(w[13] == 0)
        assert(w[14][43946] == 3)
    )");
}

void checkFollowingWorldTime()
{
    runLua(R"(
        assert(#events == 2)
        local clock = events[2]
        assert(clock.kind == 'time' and clock[1] == 17 and clock[2] == 43)
    )");
}

} // namespace

class ProtocolGameWheelTest : public ::testing::Test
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
                onDestinyWheel = function(...)
                    table.insert(events, { kind = 'wheel', n = select('#', ...), ... })
                end,
                onChangeWorldTime = function(hour, minute)
                    table.insert(events, { kind = 'time', hour, minute })
                end
            }
        )");
        g_gameConfig.setLastSupportedVersion(1525);
    }

    void TearDown() override
    {
        g_game.setProtocolVersion(0);
        g_game.setClientVersion(0);
        g_gameConfig.setLastSupportedVersion(previousMaxVersion);
        g_lua.terminate();
    }

    void parse(OutputMessage& packet, uint16_t version)
    {
        g_game.setClientVersion(version);
        g_game.setProtocolVersion(version);
        g_game.enableFeature(Otc::GameLoginPending);
        g_game.enableFeature(Otc::GameVocationMonk);
        g_game.setFeature(Otc::GameTaskboard, version >= 1520);
        auto message = std::make_shared<InputMessage>();
        message->setBuffer(std::string(packet.getBuffer()));
        message->setReadPos(message->getMaxHeaderSize());
        auto protocol = std::make_shared<ProtocolGame>();
        protocol->parseMessage(message);
        EXPECT_EQ(0, message->getUnreadSize());
    }

private:
    const uint16_t previousMaxVersion = g_gameConfig.getLastSupportedVersion();
};

TEST_F(ProtocolGameWheelTest, CurrentWheelAloneDeliversAllFields)
{
    OutputMessage packet;
    ASSERT_NO_FATAL_FAILURE(addCurrentMonkWheel(packet));
    parse(packet, 1525);
    checkMonkWheel();
    runLua("assert(#events == 1)");
}

TEST_F(ProtocolGameWheelTest, Canary1525WheelFollowedByWorldTimeDeliversBothUpdates)
{
    OutputMessage packet;
    ASSERT_NO_FATAL_FAILURE(addCurrentMonkWheel(packet));
    addWorldTime(packet);
    parse(packet, 1525);
    checkMonkWheel();
    checkFollowingWorldTime();
}

TEST_F(ProtocolGameWheelTest, DeniedWheelStillDeliversFollowingWorldTime)
{
    OutputMessage packet;
    addWheelHeader(packet, false);
    addWorldTime(packet);
    parse(packet, 1525);
    runLua(R"(
        local w = events[1]
        assert(w.kind == 'wheel' and w.n == 14 and w[1] == 0x10000001)
        for i = 2, 6 do assert(w[i] == 0) end
        for i = 7, 12 do assert(next(w[i]) == nil) end
        assert(w[13] == 0)
        assert(next(w[14]) == nil)
    )");
    checkFollowingWorldTime();
}

TEST_F(ProtocolGameWheelTest, LegacyMonkBonusFollowedByWorldTimeDeliversBothUpdates)
{
    OutputMessage packet;
    addLegacyMonkWheel(packet);
    addWorldTime(packet);
    parse(packet, 1513);
    checkMonkWheel();
    checkFollowingWorldTime();
}
