// A face told in sentences: the tokens tools/cas_face_words.py writes into cas_heads_data.h and
// cas_words_data.h, composed by ComposeFace (nav/cas_words.cpp).
#pragma once

#include <cstdint>

#include "../util/strings.h"

namespace cas {
struct FaceToken {
    uint8_t kind;   // 0 a new sentence, 1 a clause (id its main template), 2 an attachment, 3 an adjective
    Str id;
    uint8_t level;  // an adjective's: 0 slightly, 1 plain, 2 very
};
}  // namespace cas
