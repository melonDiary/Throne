#pragma once

namespace ThroneShell {

enum class PageId : int {
    Activity = 0,
    Overview,
    Processes,
    Devices,
    Policy,
    Rules,
    HttpCapture,
    HttpDecrypt,
    HttpRewrite,
    More,
    Panel,
    _Count,
};

} // namespace ThroneShell
