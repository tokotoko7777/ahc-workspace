#pragma GCC optimize("O3")
#include "library/morton-nearest-3d.hpp"

#include <array>
#include <cassert>
#include <iostream>
#include <string_view>

int main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);

  using Index=ahc::MortonNearest3D<5,32,ahc::Morton3DChecked64>;
  const std::array<Index::Entry,4> points{{
    {{2,0,0},9}, {{-2,0,0},1}, {{-2,0,0},1}, {{9,0,0},0},
  }};
  const std::array<std::string_view,4> payloads{
    "warm, worse tie", "preferred payload", "same coordinate, later", "far",
  };
  const std::array<std::uint32_t,1> warm{0};
  Index index;
  if (index.rebuild(points,{warm})!=ahc::Morton3DStatus::ok) return 1;
  const auto answer=index.nearest({0,0,0});
  if (answer.status!=ahc::Morton3DStatus::ok || !answer.hit) return 2;
  assert(answer.hit->d2==4 && answer.hit->ordinal==1);
  std::cout<<payloads[answer.hit->ordinal]<<'\n';

  auto cut=index.nearest({0,0,0},[](ahc::Morton3DProgress) noexcept {return true;});
  assert(cut.status==ahc::Morton3DStatus::stopped&&!cut.hit);
}

