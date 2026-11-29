// SPDX-License-Identifier: CC0-1.0
#ifndef _DCLLOG_H
#define _DCLLOG_H

#include <K/Log/KLog.h>

namespace DCL::Log {

inline constexpr std::string_view MNP = "DCL.MNP";
inline constexpr std::string_view Pipe = "DCL.Pipe";
inline constexpr std::string_view Dock = "DCL.Dock";
inline constexpr std::string_view Sync = "DCL.Sync";
inline constexpr std::string_view Inspector = "DCL.Inspector";
inline constexpr std::string_view Exception = "DCL.Exception";

} // namespace DCL::Log

#endif // _DCLLOG_H
