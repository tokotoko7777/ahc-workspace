#include "connectivity_certificate.hpp"
#include <cassert>
int main(){
    ahc::connectivity_certificate cert;
    cert.record(1,true);              // a traversal reached all of set 1
    cert.record(2,true);
    const auto saved=cert;            // save at the same time as the board
    cert.commit(0,0);                 // every added vertex touches its old set
    assert(cert.known(1)&&cert.known(2));
    cert.commit(1ull<<1,1ull<<2);     // set 1 lost a vertex; set 2 gained a detached one
    assert(!cert.known(1)&&!cert.known(2));
    cert=saved;                       // restore board too, before the next query
    assert(cert.known(1)&&cert.known(2));
}
