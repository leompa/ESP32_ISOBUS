# object_pool.iop -> C++. El 0 final esta tambien en el firmware (board_build.embed_txtfiles)
file(READ "${IOP}" data HEX)
string(REGEX REPLACE "(..)" "0x\\1," data "${data}")
file(WRITE "${OUTPUT}" "#include \"object_pool_data.hpp\"\nextern const std::uint8_t object_pool_start[] = { ${data}0x00 };\nextern const std::uint8_t *const object_pool_end = object_pool_start + sizeof(object_pool_start);\n")
