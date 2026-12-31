#include "net/protocol.hpp"

#include "common/utf8.hpp"

#include <algorithm>
#include <cstdio>

namespace d2k::net {

using game::SaveError;
using game::SaveReader;
using game::SaveWriter;

namespace {
SaveWriter header(MsgType t) {
    SaveWriter w;
    w.u32(kNetMagic);
    w.u8(static_cast<std::uint8_t>(t));
    return w;
}
SaveReader body(std::span<const std::uint8_t> d, MsgType t) {
    SaveReader r(d);
    if (r.u32() != kNetMagic || r.u8() != static_cast<std::uint8_t>(t)) throw SaveError("net: unexpected message");
    return r;
}
}  // namespace

namespace {
// Differences wrap around, so every value survives. Small ones, of either sign, take one byte.
void writeDelta(game::SaveWriter& w, std::uint32_t value, std::uint32_t before) {
    const std::uint32_t d = value - before;
    std::uint32_t z = (d << 1) ^ (d & 0x80000000u ? 0xFFFFFFFFu : 0u);
    for (; z >= 0x80; z >>= 7) w.u8(static_cast<std::uint8_t>(z | 0x80));
    w.u8(static_cast<std::uint8_t>(z));
}
std::uint32_t readDelta(game::SaveReader& r, std::uint32_t before) {
    std::uint32_t z = 0;
    for (int shift = 0;; shift += 7) {
        const std::uint8_t b = r.u8();
        if (shift > 28) throw game::SaveError("net: bad number");
        z |= std::uint32_t(b & 0x7F) << shift;
        if (!(b & 0x80)) break;
    }
    return before + ((z >> 1) ^ (z & 1 ? 0xFFFFFFFFu : 0u));
}
enum OrderField : std::uint8_t { kSeq = 1, kWhat = 2, kUnit = 4, kX = 8, kY = 16, kTargetSide = 32, kTarget = 64, kPayload = 128 };

game::StampedOrder beforeFirstOrder() {
    game::StampedOrder o{};
    o.seq = 0xFFFFFFFFu;
    o.side = 0;
    o.order = game::World::Order{game::World::Order::Move, 0, 0, 0, 0};
    return o;
}

void encodeBatchOrder(game::SaveWriter& w, const game::StampedOrder& o, const game::StampedOrder& before) {
    const auto& [kind, side, unit, x, y, targetSide, target, payload] = o.order;  // (a new member must be sent too)
    const auto& b = before.order;
    std::uint8_t changed = 0;
    if (o.seq != before.seq + 1) changed |= kSeq;
    if (kind != b.kind || side != b.side) changed |= kWhat;
    if (unit != b.unitIndex) changed |= kUnit;
    if (x != b.x) changed |= kX;
    if (y != b.y) changed |= kY;
    if (targetSide != b.targetSide) changed |= kTargetSide;
    if (target != b.targetIndex) changed |= kTarget;
    if (payload != b.payload) changed |= kPayload;
    w.u8(changed);
    if (changed & kSeq) w.u32(o.seq);
    if (changed & kWhat) {
        w.u8(static_cast<std::uint8_t>(kind));
        w.u8(static_cast<std::uint8_t>(side));
    }
    auto field = [&](OrderField f, int now, int was) {
        if (changed & f) writeDelta(w, static_cast<std::uint32_t>(now), static_cast<std::uint32_t>(was));
    };
    field(kUnit, unit, b.unitIndex);
    field(kX, x, b.x);
    field(kY, y, b.y);
    field(kTargetSide, targetSide, b.targetSide);
    field(kTarget, target, b.targetIndex);
    if (changed & kPayload) {
        writeDelta(w, static_cast<std::uint32_t>(payload.size()), 0);
        w.bytes(payload.data(), payload.size());
    }
}
}  // namespace

void encodeBatchOrders(game::SaveWriter& w, std::span<const game::StampedOrder> orders) {
    const game::StampedOrder first = beforeFirstOrder();
    const game::StampedOrder* before = &first;
    for (const game::StampedOrder& o : orders) {
        encodeBatchOrder(w, o, *before);
        before = &o;
    }
}

std::vector<game::StampedOrder> decodeBatchOrders(game::SaveReader& r, std::size_t count) {
    std::vector<game::StampedOrder> out;
    game::StampedOrder o = beforeFirstOrder();
    for (std::size_t i = 0; i < count; ++i) {
        const std::uint8_t changed = r.u8();
        o.seq = changed & kSeq ? r.u32() : o.seq + 1;
        if (changed & kWhat) {
            o.order.kind = static_cast<game::World::Order::Kind>(r.u8());
            o.side = r.u8();
            if (o.side >= game::kMaxSides) throw game::SaveError("net: bad order side");
            o.order.side = o.side;
        }
        auto field = [&](OrderField f, int& v) {
            if (changed & f) v = static_cast<int>(readDelta(r, static_cast<std::uint32_t>(v)));
        };
        field(kUnit, o.order.unitIndex);
        field(kX, o.order.x);
        field(kY, o.order.y);
        field(kTargetSide, o.order.targetSide);
        field(kTarget, o.order.targetIndex);
        if (changed & kPayload) {
            const auto bytes = r.take(readDelta(r, 0));
            o.order.payload.assign(bytes.begin(), bytes.end());
        }
        out.push_back(o);
    }
    return out;
}

std::size_t batchOrdersThatFit(std::span<const game::StampedOrder> orders, std::size_t bytes) {
    game::SaveWriter w;
    const game::StampedOrder first = beforeFirstOrder();
    const game::StampedOrder* before = &first;
    std::size_t n = 0;
    for (const game::StampedOrder& o : orders) {
        encodeBatchOrder(w, o, *before);
        if (n > 0 && w.data().size() > bytes) break;
        before = &o;
        ++n;
    }
    return n;
}

std::optional<MsgType> messageType(std::span<const std::uint8_t> d) {
    if (d.size() < 5) return std::nullopt;
    const std::uint32_t m = d[0] | (d[1] << 8) | (d[2] << 16) | (std::uint32_t(d[3]) << 24);
    if (m != kNetMagic || d[4] < 1 || d[4] > kLastMsgType) return std::nullopt;
    return static_cast<MsgType>(d[4]);
}

std::vector<std::uint8_t> encodeAware(const AwareMsg& m) {
    SaveWriter w = header(MsgType::Aware);
    w.u8(m.player);
    w.u16(m.seq);
    auto i16 = [&](std::int16_t v) { w.u16(static_cast<std::uint16_t>(v)); };
    i16(m.placeType);
    i16(m.placeX);
    i16(m.placeY);
    i16(m.camX);
    i16(m.camY);
    i16(m.camW);
    i16(m.camH);
    const std::size_t n = std::min(m.pings.size(), kMaxAwarePings);
    w.u8(static_cast<std::uint8_t>(n));
    for (std::size_t k = 0; k < n; ++k) {
        w.u16(m.pings[k].id);
        i16(m.pings[k].x);
        i16(m.pings[k].y);
    }
    // The point list stays compact. Only annotated calls need an extension.
    std::size_t marked = 0;
    for (std::size_t k = 0; k < n; ++k)
        if (m.pings[k].mark.kind != PingKind::Point) ++marked;
    if (marked > kMaxMarkedPings) throw SaveError("net: too many annotated pings");
    if (marked) w.u8(static_cast<std::uint8_t>(marked));
    for (std::size_t k = 0; k < n; ++k) {
        const auto& mark = m.pings[k].mark;
        if (!mark.valid()) throw SaveError("net: invalid map ping");
        if (mark.kind == PingKind::Point) continue;
        w.u8(static_cast<std::uint8_t>(k));
        w.u8(static_cast<std::uint8_t>(mark.kind));
        w.u8(static_cast<std::uint8_t>(mark.trail.size()));
        for (auto pt : mark.trail) {
            i16(pt.x);
            i16(pt.y);
        }
    }
    return std::move(w.data());
}

AwareMsg decodeAware(std::span<const std::uint8_t> d) {
    SaveReader r = body(d, MsgType::Aware);
    AwareMsg m;
    m.player = r.u8();
    m.seq = r.u16();
    auto i16 = [&]() { return static_cast<std::int16_t>(r.u16()); };
    m.placeType = i16();
    m.placeX = i16();
    m.placeY = i16();
    m.camX = i16();
    m.camY = i16();
    m.camW = i16();
    m.camH = i16();
    const std::size_t n = r.u8();
    if (n > kMaxAwarePings) throw SaveError("net: too many pings");
    for (std::size_t k = 0; k < n; ++k) {
        AwarePing p;
        p.id = r.u16();
        p.x = i16();
        p.y = i16();
        m.pings.push_back(p);
    }
    if (r.atEnd()) return m;
    const auto marked = r.u8();
    if (!marked || marked > n || marked > kMaxMarkedPings) throw SaveError("net: bad annotation count");
    for (int i = 0; i < marked; ++i) {
        const auto slot = r.u8();
        if (slot >= n || m.pings[slot].mark.kind != PingKind::Point) throw SaveError("net: bad ping index");
        auto& mark = m.pings[slot].mark;
        mark.kind = static_cast<PingKind>(r.u8());
        const auto count = r.u8();
        if (count > kMaxRoutePoints) throw SaveError("net: long ping route");
        for (int j = 0; j < count; ++j) mark.trail.push_back({i16(), i16()});
        if (mark.kind == PingKind::Point || !mark.valid()) throw SaveError("net: bad map ping");
    }
    if (!r.atEnd()) throw SaveError("net: trailing ping data");
    return m;
}

namespace {
// A short, single-line display label. Brackets separate the fields in the translated rejection.
std::string ruleLabels(std::string s) {
    for (char& c : s) {
        if (static_cast<unsigned char>(c) < 32 || c == 127) c = ' ';
        if (c == '[') c = '(';
        if (c == ']') c = ')';
    }
    return s.size() <= 192 ? s : opend2k::clipUtf8(std::move(s), 189) + "...";
}

void writeRulesMods(SaveWriter& w, const HelloMsg& m) {
    if (!m.rulesMods.empty()) w.str(ruleLabels(m.rulesMods));
}
void readRulesMods(SaveReader& r, HelloMsg& m) {
    if (m.protocol == kNetProtocol && !r.atEnd()) m.rulesMods = ruleLabels(r.str());
}
}  // namespace

std::string rulesMismatch(const RulesInfo& host, const HelloMsg& guest) {
    if (!host.mods.empty() || !guest.rulesMods.empty()) {
        auto label = [](const std::string& mods) { return mods.empty() ? std::string("none") : ruleLabels(mods); };
        return "Game rules differ. Host mods [" + label(host.mods) + "]. Guest mods [" + label(guest.rulesMods) + "].";
    }
    char b[96];
    std::snprintf(b, sizeof b, " (host %016llx, you %016llx)", static_cast<unsigned long long>(host.hash),
                  static_cast<unsigned long long>(guest.rulesHash));
    return std::string("game data mismatch: the rules files (data/bin: Templates.bin, VARS.BIN, ...) differ") + b;
}

std::vector<std::uint8_t> encodeHello(const HelloMsg& m) {
    SaveWriter w = header(MsgType::Hello);
    w.u32(m.protocol);
    w.u64(m.rulesHash);
    w.str(opend2k::clipUtf8(m.name, 32));
    writeRulesMods(w, m);
    return std::move(w.data());
}

HelloMsg decodeHello(std::span<const std::uint8_t> d) {
    SaveReader r = body(d, MsgType::Hello);
    HelloMsg m;
    m.protocol = r.u32();
    m.rulesHash = r.u64();
    m.name = opend2k::clipUtf8(r.str(), 32);
    readRulesMods(r, m);
    return m;
}

std::vector<std::uint8_t> encodeRejoin(const RejoinMsg& m) {
    SaveWriter w = header(MsgType::Rejoin);
    w.u32(m.hello.protocol);
    w.u64(m.hello.rulesHash);
    w.str(opend2k::clipUtf8(m.hello.name, 32));
    w.u32(m.round);
    writeRulesMods(w, m.hello);
    return std::move(w.data());
}

RejoinMsg decodeRejoin(std::span<const std::uint8_t> d) {
    SaveReader r = body(d, MsgType::Rejoin);
    RejoinMsg m;
    m.hello.protocol = r.u32();
    m.hello.rulesHash = r.u64();
    m.hello.name = opend2k::clipUtf8(r.str(), 32);
    m.round = r.u32();
    readRulesMods(r, m.hello);
    return m;
}

std::vector<std::uint8_t> encodeWelcome(const WelcomeMsg& m) {
    SaveWriter w = header(MsgType::Welcome);
    w.u8(static_cast<std::uint8_t>(m.player));
    w.u8(static_cast<std::uint8_t>(m.joined));
    w.u8(static_cast<std::uint8_t>(m.needed));
    return std::move(w.data());
}

WelcomeMsg decodeWelcome(std::span<const std::uint8_t> d) {
    SaveReader r = body(d, MsgType::Welcome);
    WelcomeMsg m;
    m.player = r.u8();
    m.joined = r.u8();
    m.needed = r.u8();
    return m;
}

std::vector<std::uint8_t> encodeReject(const std::string& reason) {
    SaveWriter w = header(MsgType::Reject);
    w.str(reason);
    return std::move(w.data());
}

std::string decodeReject(std::span<const std::uint8_t> d) {
    SaveReader r = body(d, MsgType::Reject);
    return r.str();
}

std::vector<std::uint8_t> encodeStartMsg(int player, const game::MpStart& s, const std::vector<std::string>& mesh) {
    SaveWriter w = header(MsgType::Start);
    w.u8(static_cast<std::uint8_t>(player));
    const auto start = game::encodeStart(s);
    w.u32(static_cast<std::uint32_t>(start.size()));
    w.bytes(start.data(), start.size());
    w.u8(static_cast<std::uint8_t>(std::min<std::size_t>(mesh.size(), 255)));
    for (std::size_t i = 0; i < mesh.size() && i < 255; ++i) w.str(mesh[i]);
    return std::move(w.data());
}

StartMsg decodeStartMsg(std::span<const std::uint8_t> d) {
    SaveReader r = body(d, MsgType::Start);
    StartMsg m;
    m.player = r.u8();
    const std::uint32_t n = r.u32();
    if (n > d.size()) throw SaveError("net: bad start size");
    std::vector<std::uint8_t> bytes(n);
    r.bytes(bytes.data(), n);
    m.start = game::decodeStart(bytes);
    if (m.player >= static_cast<int>(m.start.players.size())) throw SaveError("net: bad player index");
    const int nm = r.u8();
    if (nm > static_cast<int>(m.start.players.size())) throw SaveError("net: bad mesh table");
    for (int i = 0; i < nm; ++i) m.mesh.push_back(r.str());
    if (!r.atEnd()) throw SaveError("net: trailing data");
    return m;
}

std::vector<std::uint8_t> encodeAbort(int player, const std::string& reason) {
    SaveWriter w = header(MsgType::Abort);
    w.u8(static_cast<std::uint8_t>(player));
    w.str(reason);
    return std::move(w.data());
}

std::pair<int, std::string> decodeAbort(std::span<const std::uint8_t> d) {
    SaveReader r = body(d, MsgType::Abort);
    const int p = r.u8();
    return {p, r.str()};
}

}  // namespace d2k::net
