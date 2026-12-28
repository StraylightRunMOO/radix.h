#include "numberwang/number_abi.h"
#include "radix.h"
#include <type_traits>

static_assert(std::is_same<sl_complex32,radix_complex32>::value,"binary32 complex ABI");
static_assert(std::is_same<sl_complex64,radix_complex64>::value,"binary64 complex ABI");
static_assert(std::is_same<sl_ratio64,radix_ratio>::value,"rational ABI");

int main() {
    sl_complex64 z;
    return radix_parse_c64("3+2i",4,&z)!=RADIX_OK || z.re!=3.0 || z.im!=2.0;
}
