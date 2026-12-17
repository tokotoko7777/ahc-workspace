#!/usr/bin/env python3
"""Extract protected geometry into a separate research namespace; never edits the source."""
import argparse
from hashlib import sha256
from pathlib import Path

SOURCE_SHA='dbff92fc6d54c3975f267f1e4d58db57158cffdaa38908ff3d99a383df96d88d'

def swap(x,a,b):
    if x.count(a)!=1: raise ValueError('unique splice missing: '+a)
    return x.replace(a,b)

def port(source,front):
    if sha256(source).hexdigest()!=SOURCE_SHA: raise ValueError('protected header SHA differs')
    s=source.decode('utf8').replace('AHC_MORTON_NEAREST_3D_HPP','AHC_MORTON_FEED_PROBE_HPP')
    s=swap(s,'namespace ahc {','namespace ahc_feed_probe {')
    s=swap(s,'}  // namespace ahc\n','}  // namespace ahc_feed_probe\n')
    s=swap(s,'// approximate coordinates or squared distances. Public candidate (not integrated).',
           '// approximate coordinates or squared distances. Research port only; not the generic API.')
    s=swap(s,'  invalid_warm_ordinal, allocation_failure\n',
           '  invalid_warm_ordinal, allocation_failure, empty_stream_not_supported,\n'
           '  invalid_presented_bounds, outside_presented_bounds, shadow_bounds_mismatch,\n'
           '  too_many_emitted, too_few_emitted, producer_failure\n')
    s=swap(s,'  query_start, warm, boxes, query_node, query_tile, points, query_done\n',
           '  query_start, warm, boxes, query_node, query_tile, points, query_done, generate, shadow\n')
    s=swap(s,'struct Morton3DOptions { Morton3DView<std::uint32_t> warm_ordinals{}; };',
           '''struct Morton3DOptions { Morton3DView<std::uint32_t> warm_ordinals{}; };
enum class MortonFeedMode { materialized_vector_shadow, separate_tmp_shadow, fused_tmp_shadow };
struct MortonFeedBounds { std::array<std::int32_t,3> lo,hi; };
enum class MortonFeedVisit : unsigned char { staged, counted, shadowed, scattered };
struct MortonFeedEvent {
  MortonFeedVisit visit;
  std::uint32_t ordinal;
  std::array<std::int32_t,3> p;
  std::uint32_t rank, bin, output_slot;
  bool operator==(const MortonFeedEvent&) const = default;
};
struct MortonFeedNoAudit {
  constexpr void operator()(MortonFeedEvent) const noexcept {}
};''')
    s=swap(s,'  struct Entry { Point p; std::uint32_t rank = 0; };',
           '''  struct Entry { Point p; std::uint32_t rank; };
  static_assert(std::is_trivially_default_constructible_v<Entry> &&
                std::is_trivially_copyable_v<Entry>, "overwrite source slots before reading");''')
    s=swap(s,'    return charge_bytes(n,sizeof(HotPoint),bytes) &&',
           '    return charge_bytes(n,sizeof(Entry),bytes) &&\n'
           '           charge_bytes(n,sizeof(HotPoint),bytes) &&')
    i=s.index('  template <class Stop=Morton3DNoStop>\n  Morton3DStatus rebuild')
    j=s.index('      m.boundary(Morton3DPhase::prefix);',i)
    s=s[:i]+front+s[j:]
    s=swap(s,'        next.points[f.next++]={input[i].p,i};',
           '''        const Id out=f.next++;
        next.points[out]={rows[i].p,i};
        record(Visit::scattered,i,rows[i],bins[i],out);''')
    s=swap(s,'''        next.warm[i]={input[r].p,r};
      }
      m.boundary(Morton3DPhase::tiles);''',
           '''        next.warm[i]={rows[r].p,r};
      }
      if constexpr (materialized) std::vector<Entry>{}.swap(vector_rows);
      else tmp_rows.reset();
      m.boundary(Morton3DPhase::tiles);''')
    return s.encode('utf8')

def main():
    a=argparse.ArgumentParser(description=__doc__)
    a.add_argument('protected_header',type=Path)
    a.add_argument('fragment',type=Path)
    a.add_argument('output',type=Path)
    b=a.parse_args()
    out=port(b.protected_header.read_bytes(),b.fragment.read_text(encoding='utf8'))
    if b.output.exists():
        if out!=b.output.read_bytes(): raise ValueError('generated header changed; refuse overwrite')
    else:
        with b.output.open('xb') as f:f.write(out)
if __name__=='__main__':main()
