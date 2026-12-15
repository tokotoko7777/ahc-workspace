from pathlib import Path
p=Path(__file__).parent
s=(p/"research.cpp").read_text()
look="int main() {"
s=s.replace(look,(p/"layercover.part").read_text()+"\n"+look,1)
beg=s.index("    for(int d=int(layers.size())-1;d>0;--d) {")
end=s.index("    std::vector<unsigned char> used(k),empty(t+1);",beg)
s=s[:beg]+'    exactLayerTree(adj,dist,layers,parent,children);\n'+s[end:]
(p/"layercover.cpp").write_text(s)
