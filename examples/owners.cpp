#include <cassert>
#include <functional>
#include <memory>
#include <string>

struct Node : std::enable_shared_from_this<Node> {
    std::function<void()> tick;
    int count = 0;
    void start() {
        tick = [w = weak_from_this()] {
            if (auto self = w.lock()) ++self->count;
        };
    }
};

int main() {
    struct Frame { int seq; std::string payload; };
    auto frame = std::make_shared<Frame>(Frame{7, "map"});
    std::shared_ptr<int> id(frame, &frame->seq);
    std::weak_ptr<Frame> observer = frame;
    frame.reset();
    assert(*id == 7 && observer.lock()->payload == "map");
    id.reset();
    assert(observer.expired());
    auto n = std::make_shared<Node>();
    n->start();
    auto callback = n->tick;
    std::weak_ptr<Node> w = n;
    callback();
    assert(n->count == 1);
    n.reset();
    assert(w.expired());
    callback();
}
