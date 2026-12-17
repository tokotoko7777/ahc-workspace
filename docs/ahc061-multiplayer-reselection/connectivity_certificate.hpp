#pragma once
// https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/docs/ahc061-multiplayer-reselection/connectivity_certificate.hpp
#include <cassert>
#include <cstdint>
namespace ahc {
// Fixed undirected graph, at most 64 labelled subsets. Every 1 bit certifies a
// nonempty connected subset. A 0 bit means unknown (not necessarily split).
class connectivity_certificate {
    std::uint64_t mask_ = 0;
    static constexpr std::uint64_t bit(unsigned id) {
        assert(id < 64);
        return std::uint64_t{1} << id;
    }
public:
    constexpr bool known(unsigned id) const { return (mask_ & bit(id)) != 0; }
    // Call after a complete reachability test, never on a partial frontier.
    constexpr void record(unsigned id, bool nonempty_connected) {
        if (nonempty_connected) mask_ |= bit(id);
        else mask_ &= ~bit(id);
    }
    // Apply once after resolving ALL proposals. Both masks refer to players
    // in the same pre-move snapshot. Invalidate on any loss or an addition
    // not certified to attach to that player's old component.
    constexpr void commit(std::uint64_t lost, std::uint64_t unattached) {
        mask_ &= ~(lost | unattached);
    }
    // Copy this value together with the graph state on push/rollback.
    constexpr std::uint64_t mask() const { return mask_; }
};
} // namespace ahc
