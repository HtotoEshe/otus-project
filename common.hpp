#pragma once

#include <functional>
#include <stdint.h>

namespace rmtwork {

#define CLASS_NO_COPY_NO_MOVE(CLASS)         \
    CLASS(const CLASS&) = delete;            \
    CLASS(CLASS&&) = delete;                 \
    CLASS& operator=(const CLASS&) = delete; \
    CLASS& operator=(CLASS&&) = delete;

enum kFrameType : uint8_t {
    kFrameUndef = 0,
    kFrameReq = 1,
    kFrameResp = 2
};

enum kServerCommands : uint8_t {
    kCmdUndef = 0,
    kCmdPrintLog = 1,
    kCmdCalcCrc = 2
    // etc
};

using UserCallback = std::function<void(const std::vector<uint8_t>& recv,
                                        std::vector<uint8_t>& send)>;

#pragma pack(push, 1)

struct FrameHeader {
    kFrameType type;
    kServerCommands cmd;
    uint32_t data_len;
};

#pragma pack(pop)

}  // namespace rmtwork