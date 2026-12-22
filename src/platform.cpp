#include "peerlink/platform.hpp"

// TODO(step 1): add any other headers you need, per OS where they differ.

// The bodies below are placeholders so the project builds.
// Remove each [[maybe_unused]] once you use the parameter.

namespace peerlink::platform {

NetworkInit::NetworkInit() {
    // TODO(step 1): which OS needs a startup call? Check its result.
}

NetworkInit::~NetworkInit() {
    // TODO(step 1): undo what the constructor did.
}

void closeSocket([[maybe_unused]] SocketHandle socket) noexcept {
    // TODO(step 1)
}

int lastSocketError() noexcept {
    // TODO(step 1)
    return 0;
}

std::string socketErrorMessage([[maybe_unused]] int error) {
    // TODO(step 1): hint: look at <system_error>.
    return "TODO: socketErrorMessage";
}

bool isWouldBlock([[maybe_unused]] int error) noexcept {
    // TODO(step 1)
    return false;
}

bool setNonBlocking([[maybe_unused]] SocketHandle socket) noexcept {
    // TODO(step 1): on Linux, keep the flags that are already set.
    return false;
}

} // namespace peerlink::platform
