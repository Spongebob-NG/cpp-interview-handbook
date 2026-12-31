#include <cassert>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

class Decoder {
    std::string buffer;
    bool failed = false;
public:
    std::vector<std::string> feed(std::string_view chunk) {
        if (failed) throw std::logic_error("decoder failed");
        if (chunk.size() > 4096) throw std::length_error("read size");
        buffer.append(chunk);
        std::vector<std::string> frames;
        std::size_t pos = 0;
        while (buffer.size() - pos >= 2) {
            unsigned hi = static_cast<unsigned char>(buffer[pos]);
            unsigned lo = static_cast<unsigned char>(buffer[pos + 1]);
            std::size_t len = (hi << 8) | lo;
            if (len > 1024) {
                failed = true;
                throw std::length_error("bad frame");
            }
            if (buffer.size() - pos - 2 < len) break;
            frames.emplace_back(buffer, pos + 2, len);
            pos += 2 + len;
        }
        buffer.erase(0, pos);
        return frames;
    }
    bool complete() const { return !failed && buffer.empty(); }
};

int main() {
    using namespace std::literals;
    const auto wire = "\0\3a\0b\0\0\0\1Z"sv;
    std::vector<std::string> want{"a\0b"s,"","Z"};
    for (std::size_t split = 0; split <= wire.size(); ++split) {
        Decoder d;
        auto out = d.feed(wire.substr(0,split));
        auto rest = d.feed(wire.substr(split));
        out.insert(out.end(), rest.begin(), rest.end());
        assert(d.complete() && out == want);
    }
    Decoder partial;
    partial.feed("\0\3a"sv);
    assert(!partial.complete());
    Decoder big;
    bool rejected = false;
    try { big.feed("\x04\x01"sv); }
    catch (const std::length_error&) { rejected = true; }
    assert(rejected && !big.complete());
}
