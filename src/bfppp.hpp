#ifndef BFPP_HPP
#define BFPP_HPP

// Standard headers
#include <string>

enum OpType {
    OP_INC,
    OP_DEC,
    OP_LEFT,
    OP_RIGHT,
    OP_LOOP_START,
    OP_LOOP_END,
    OP_CALL
};

struct Op {
    OpType type;
    int arg{};
    Op* next{};
    Op* match{};
};

struct Function {
    std::string name;
    std::string params;
    std::string body;
};

void bfppp(const char* input, char* output);

#endif // BFPP_HPP