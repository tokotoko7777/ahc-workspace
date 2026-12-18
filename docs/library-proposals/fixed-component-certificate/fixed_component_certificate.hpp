#pragma once
// Proposal from https://github.com/tokotoko7777/ahc-workspace
#include <optional>

namespace ahc {
// A copyable certificate for the *reachable component* of a selected set.
// Edges are fixed and undirected. Bits is an unsigned bit-set integer.
// Unlike an "entire subset connected" flag, it may certify one component
// while arbitrary disconnected vertices are added or removed elsewhere.
template<class Bits>
class fixed_component_certificate {
    Bits component_{};
    Bits boundary_{};

public:
    // Preconditions: component is nonempty and is the complete connected
    // component at the time of this record. neighbours contains all adjacent
    // graph vertices of component, with or without vertices in component.
    // Invalidate or re-record when graph edges or its universe change.
    static constexpr fixed_component_certificate record(
        Bits component, Bits neighbours, Bits universe) noexcept {
        fixed_component_certificate r;
        r.component_=component&universe;
        r.boundary_=neighbours&universe&~r.component_;
        return r;
    }

    constexpr bool applies(Bits allowed, Bits root) const noexcept {
        return root!=Bits{} && (root&(root-Bits{1}))==Bits{} &&
               (root&component_)!=Bits{} &&
               (component_&~allowed)==Bits{} &&
               (boundary_&allowed)==Bits{};
    }

    constexpr std::optional<Bits> reachable(Bits allowed, Bits root) const noexcept {
        if(!applies(allowed,root))return std::nullopt;
        return component_;
    }

    constexpr std::optional<Bits> adjacent_moves(
        Bits allowed, Bits root, Bits forbidden) const noexcept {
        if(!applies(allowed,root))return std::nullopt;
        return (component_|boundary_)&~forbidden;
    }
};
} // namespace ahc
