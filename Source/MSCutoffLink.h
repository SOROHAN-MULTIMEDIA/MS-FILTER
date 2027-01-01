#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

// UI-only logarithmic coupling. Host automation continues to address each
// cutoff parameter individually. A gesture uses a fixed pair of anchors.
namespace MSCutoffLink {
inline constexpr double minHz=20.0, maxHz=20000.0;
using Pair=std::array<double,2>;
inline Pair sweep(Pair anchor,int edited,double desired) noexcept {
 for(auto& hz:anchor)hz=std::clamp(std::isfinite(hz)?hz:minHz,minHz,maxHz);
 if(edited<0||edited>1||!std::isfinite(desired))return anchor;
 const auto low=std::min(anchor[0],anchor[1]);
 const auto high=std::max(anchor[0],anchor[1]);
 const auto scale=std::clamp(desired/anchor[(std::size_t)edited],minHz/low,maxHz/high);
 return {std::clamp(anchor[0]*scale,minHz,maxHz),std::clamp(anchor[1]*scale,minHz,maxHz)};
}
}
