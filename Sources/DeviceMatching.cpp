/* Copyright (c) 2018-present, Fred Emmott
 *
 * This source code is licensed under the MIT-style license found in the
 * LICENSE file.
 */

#include "DeviceMatching.h"

#include <algorithm>
#include <regex>
#include <vector>

std::string FuzzifyInterfaceName(const std::string& name) {
  // Either the whole name ("2- Foo") or embedded ("Speakers (2- Foo)")
  static const std::regex pattern {"(^|\\()[0-9]+- "};
  return std::regex_replace(
    name, pattern, "$1", std::regex_constants::format_first_only);
}

namespace {

// Onboard audio and software devices all share the computer's own container,
// so it doesn't identify a physical device.
constexpr std::string_view COMPUTER_CONTAINER_ID
  = "{00000000-0000-0000-FFFF-FFFFFFFFFFFF}";

bool HaveSameInterface(const AudioDeviceInfo& a, const AudioDeviceInfo& b) {
  return FuzzifyInterfaceName(a.interfaceName)
    == FuzzifyInterfaceName(b.interfaceName);
}

}// namespace

ResolvedDevice ResolveDevice(
  const AudioDeviceInfo& saved,
  DeviceMatchStrategy strategy,
  const AudioDeviceList& devices) {
  if (saved.id.empty()) {
    return {};
  }
  const ResolvedDevice savedID {saved.id, DeviceMatch::SavedID};

  // Prefer what the OS currently knows about the saved ID: settings from older
  // versions have no container ID, and names may have been updated.
  const auto it = devices.find(saved.id);
  if (it != devices.end() && it->second.state != AudioDeviceState::DEVICE_NOT_PRESENT) {
    // Unplugged jacks and disabled endpoints are still known to Windows.
    return savedID;
  }
  const auto& known = (it != devices.end()) ? it->second : saved;
  const auto& container = known.containerID.empty() ? saved.containerID : known.containerID;
  if (known.interfaceName.empty() || (known.endpointName.empty() && known.displayName.empty())) {
    return savedID;
  }

  std::vector<std::string> physical, renamed, exact, fuzzy;
  for (const auto& [id, device]: devices) {
    if (device.state != AudioDeviceState::CONNECTED
        || device.direction != known.direction || !HaveSameInterface(device, known)) {
      continue;
    }
    const bool sameContainer = !container.empty() && device.containerID == container;
    if (sameContainer && device.endpointName == known.endpointName) {
      physical.push_back(id);
    } else if (sameContainer && container != COMPUTER_CONTAINER_ID) {
      renamed.push_back(id);
    }
    if (device.endpointName != known.endpointName) {
      continue;
    }
    if ((container.empty() || device.containerID.empty())
        && device.interfaceName == known.interfaceName
        && !known.displayName.empty() && device.displayName == known.displayName) {
      exact.push_back(id);
    }
    if (strategy == DeviceMatchStrategy::Fuzzy) {
      fuzzy.push_back(id);
    }
  }

  const auto unique = [](const auto& ids, DeviceMatch match) -> ResolvedDevice {
    if (ids.size() != 1) {
      return {"", DeviceMatch::Ambiguous};
    }
    return {ids.front(), match};
  };
  if (!physical.empty()) {
    return unique(physical, DeviceMatch::SamePhysicalDevice);
  }
  if (!renamed.empty()) {
    return unique(renamed, DeviceMatch::SameName);
  }
  if (!exact.empty()) {
    return unique(exact, DeviceMatch::ExactName);
  }
  return fuzzy.empty() ? savedID : unique(fuzzy, DeviceMatch::SameName);
}

std::string NextConnectedDevice(
  const std::vector<std::string>& order,
  const std::string& active,
  const AudioDeviceList& devices) {
  auto next = active.empty() ? order.end() : std::find(order.begin(), order.end(), active);
  for (size_t i = 0; i < order.size(); ++i) {
    if (next == order.end() || ++next == order.end()) {
      next = order.begin();
    }
    const auto it = devices.find(*next);
    if (it != devices.end() && it->second.state == AudioDeviceState::CONNECTED) {
      return *next;
    }
  }
  return {};
}
