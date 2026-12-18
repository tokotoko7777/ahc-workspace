#!/usr/bin/env python3
"""Abbreviate one shortest augmenting-path search, keep original library API."""
from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('base',type=Path);p.add_argument('out',type=Path)
p.add_argument('--goal',action='store_true');a=p.parse_args()
s=a.base.read_text()
def edit(x,y):
 global s
 assert s.count(x)==1,x
 s=s.replace(x,y)
if a.goal:
 s=s.replace('MinCostFlow','MinCostFlowGoal')
 edit('        if (distance[vertex] < current_distance) continue;',
      '        if (distance[vertex] < current_distance) continue;\n'
      '        if (vertex == sink) break;')
 edit('''      for (int vertex = 0; vertex < n; ++vertex) {
        if (distance[vertex] != infinity) potential[vertex] += distance[vertex];
      }''',
      '''      // Only vertices at reduced distance <= the settled sink can
      // improve this path. For every other vertex use the sink distance in
      // the potential update, not zero and not an unsettled tentative key.
      const Cost bound = distance[sink];
      for (int vertex = 0; vertex < n; ++vertex) {
        potential[vertex] += std::min(distance[vertex], bound);
      }''')
if a.goal:
  edit('      total_cost += static_cast<Cost>(pushed) * potential[sink];',
       '      total_cost += static_cast<Cost>(pushed) * potential[sink];\n'
       '#ifdef MCF_GOAL_DUAL_AUDIT\n'
       '      for (int a=0; a<n; ++a) for (const auto& e:graph[a])\n'
       '        if (e.capacity > Capacity{})\n'
       '          assert(e.cost + potential[a] - potential[e.to] >= Cost{});\n'
       '#endif')
edit('  bool already_run = false;',
     '  bool already_run = false;\n#ifdef MCF_GOAL_AUDIT\n'
     '  std::int64_t popped = 0, scanned = 0;\n#endif')
edit('#include <cassert>','#include <cassert>\n#include <cstdint>')
edit('        queue.pop();','        queue.pop();\n#ifdef MCF_GOAL_AUDIT\n        ++popped;\n#endif')
edit('          const Edge& edge = graph[vertex][index];',''
     '          const Edge& edge = graph[vertex][index];\n#ifdef MCF_GOAL_AUDIT\n          ++scanned;\n#endif')
a.out.write_text(s)
