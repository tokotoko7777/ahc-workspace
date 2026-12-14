"""Substitute a fixed-buffer decrease-key heap and flat edges, preserving order."""
from pathlib import Path
import sys

base,queue,dest=map(Path,sys.argv[1:])
s=base.read_text()
def edit(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b,1)
edit("struct PyramidProblem {",queue.read_text()+"\nstruct PyramidProblem {")
edit("  mutable RadixHeap<int> path_queue;","""  int raw_adj[CELL_COUNT][6]{};
  unsigned raw_deg[CELL_COUNT]{};
  mutable FixedQueue path_queue;""")
edit("          adjacent[vertex].push_back(id(next_row, next_column));","""          const int to=id(next_row,next_column);
          adjacent[vertex].push_back(to);
          raw_adj[vertex][raw_deg[vertex]++]=to;""")
edit("""    std::array<int, CELL_COUNT> distance;
    std::array<int, CELL_COUNT> previous;
    distance.fill(INF);
    previous.fill(-1);
    auto& queue = path_queue;""","""    int distance[CELL_COUNT],previous[CELL_COUNT];
    for(int i=0;i<CELL_COUNT;++i)distance[i]=INF,previous[i]=-1;
    const auto* fixed=state.fixed.data();
    const auto* value=state.value.data();
    const auto* frontier=state.frontier.data();
    const int* rr=row.data();
    const int* cc=column.data();
    auto& queue = path_queue;""")
edit("""      const auto [packed_distance, vertex] = queue.pop();
      const int current_distance = static_cast<int>(packed_distance / CELL_COUNT);
      if (distance[vertex] != current_distance) continue;""","""      const int vertex=queue.pop();
      const int current_distance=distance[vertex];""")
edit("""      if ((state.frontier[row[vertex]] >> column[vertex]) & 1U) {""","""      if ((frontier[rr[vertex]] >> cc[vertex]) & 1U) {""")
edit("""      for (int next : adjacent[vertex]) {
        if (state.fixed[next]) continue;
        const int next_distance =
            current_distance + edge_cost(state, vertex, next);""","""      for(unsigned k=0;k<raw_deg[vertex];++k) {
        const int next=raw_adj[vertex][k];
        if(fixed[next]) continue;
        const int next_distance=current_distance+(rr[next]<rr[vertex]?CELL_COUNT-value[next]:CELL_COUNT);""")
edit("queue.push(static_cast<std::uint64_t>(next_distance) * CELL_COUNT + next, next);",
     "queue.push(next_distance * CELL_COUNT + next, next);")
dest.write_text(s)
