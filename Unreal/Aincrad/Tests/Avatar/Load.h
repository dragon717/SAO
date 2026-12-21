#include <fstream>
#include <iterator>
inline bool setup(){
 std::ifstream in("FieldSwordsman.bin",std::ios::binary);
 std::vector<char> b((std::istreambuf_iterator<char>(in)),{});
 return ain::play::avatar::load(b.data(),b.size());
}
