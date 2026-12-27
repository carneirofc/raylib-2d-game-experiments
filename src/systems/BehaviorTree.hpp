#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

namespace sc {

enum class BtStatus : std::uint8_t { Success, Failure, Running };
enum class BtKind : std::uint8_t { Leaf, Sequence, Selector };

template <class Ctx>
struct BtNode {
    BtKind      kind      = BtKind::Leaf;
    std::size_t span      = 1;
    BtStatus (*leaf)(Ctx&) = nullptr;
};

template <class Ctx, std::size_t N>
using BtTree = std::array<BtNode<Ctx>, N>;

template <class Ctx>
constexpr BtTree<Ctx, 1> btLeaf(BtStatus (*fn)(Ctx&)) {
    return {BtNode<Ctx>{BtKind::Leaf, 1, fn}};
}

template <class Ctx, std::size_t... Ns>
constexpr auto btGroup(BtKind kind, const BtTree<Ctx, Ns>&... children) {
    BtTree<Ctx, 1 + (Ns + ...)> tree{};
    tree[0]        = {kind, tree.size(), nullptr};
    std::size_t at = 1;
    ((std::copy(children.begin(), children.end(), tree.begin() + at), at += Ns), ...);
    return tree;
}

template <class Ctx, std::size_t... Ns>
constexpr auto btSequence(const BtTree<Ctx, Ns>&... children) {
    return btGroup<Ctx>(BtKind::Sequence, children...);
}

template <class Ctx, std::size_t... Ns>
constexpr auto btSelector(const BtTree<Ctx, Ns>&... children) {
    return btGroup<Ctx>(BtKind::Selector, children...);
}

template <class Ctx, std::size_t N>
BtStatus btTick(const BtTree<Ctx, N>& tree, Ctx& ctx, std::size_t node = 0) {
    const BtNode<Ctx>& self = tree[node];
    if (self.kind == BtKind::Leaf) return self.leaf(ctx);

    const BtStatus keepGoing = self.kind == BtKind::Sequence ? BtStatus::Success : BtStatus::Failure;
    for (std::size_t child = node + 1; child < node + self.span; child += tree[child].span) {
        const BtStatus status = btTick(tree, ctx, child);
        if (status != keepGoing) return status;
    }
    return keepGoing;
}

} // namespace sc
