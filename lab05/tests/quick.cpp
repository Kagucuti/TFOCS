#include "bplus_tree/BPlusTree.h"
#include <cassert>
#include <iostream>

int main(){
    BPlusTree t(BPlusTree::manualConfig());
    // insert letters as ints
    const char* keys="FSQKCLHTVWMRNPABXYDZE";
    for(int i=0; keys[i]; ++i) t.insert(keys[i], i+1);
    std::cout<<t.toString();
    std::cout<<"size="<<t.size()<<" height="<<t.height()<<"\n";
    for(auto k: t.keysInOrder()) std::cout<<(char)k;
    std::cout<<"\n";
    return 0;
}
