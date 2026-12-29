#include "AudioSwitcherStreamDeckPlugin.h"

#include <StreamDeckSDK/ESDConnectionManager.h>

#include <algorithm>
#include <cmath>
#include <utility>

void AudioSwitcherStreamDeckPlugin::DidReceiveGlobalSettings(const json& payload) {
  const auto settings = payload.value("settings", json::object());
  const auto icons = settings.value("deviceIcons", json::object());
  if (!icons.is_object() || mIcons == icons) return;
  mIcons = icons;
  for (const auto& [context, button]: mButtons) UpdateState(button);
}

std::string AudioSwitcherStreamDeckPlugin::DeviceIcon(const std::string& id) const {
  return mIcons.value(id, "");
}

void AudioSwitcherStreamDeckPlugin::ScheduleDialRefresh() {
  if (mDialTimer) return;
  mDialTimer = std::make_unique<asio::steady_timer>(*mAsioContext);
  mDialTimer->expires_after(std::chrono::milliseconds(500));
  mDialTimer->async_wait([this](const asio::error_code& ec) {
    if (ec) return;
    mDialTimer.reset();
    for (const auto& [context, button]: mButtons) {
      if (!button.IsDial()) continue;
      UpdateState(button);
      ScheduleDialRefresh();
    }
  });
}

void AudioSwitcherStreamDeckPlugin::DisplayDial(
  const Button& button, const std::string& active) {
  const bool picking = !button.dialSelection.empty();
  const auto& id = picking ? button.dialSelection : active;
  const auto it = button.dialDevices.find(id);
  const auto title = it == button.dialDevices.end() ? "Unavailable" : it->second.displayName;
  auto icon = DeviceIcon(id);
  if (icon.empty()) icon = "toggle-secondary.png";
  std::string label = picking ? "Select" : "N/A";
  int percent = 0;
  if (!picking && !id.empty()) {
    const auto level = GetDeviceVolume(id);
    if (level.has_value()) {
      percent = static_cast<int>(std::round(level->volumeScalar * 100));
      label = level->isMuted ? "Muted" : std::to_string(percent) + "%";
    }
  }
  mConnectionManager->SetFeedback(
    {{"title", title}, {"value", label}, {"indicator", percent}, {"icon", icon}},
    button.context);
}

void AudioSwitcherStreamDeckPlugin::DialRotateForAction(
  const std::string&, const std::string& context, const json& payload, const std::string&) {
  const auto it = mButtons.find(context);
  if (it == mButtons.end() || !it->second.IsDial() || it->second.pending) return;
  auto& button = it->second;
  const int ticks = std::clamp(payload.value("ticks", 0), -100, 100);
  if (!ticks) return;
  if (!button.dialSelection.empty()) {
    std::vector<std::string> ids;
    for (const auto& [id, device]: button.dialDevices) {
      if (device.state == AudioDeviceState::CONNECTED) ids.push_back(id);
    }
    if (ids.empty()) {
      button.dialSelection.clear();
      mConnectionManager->ShowAlertForContext(context);
    } else {
      const int count = static_cast<int>(ids.size());
      const auto pos = std::find(ids.begin(), ids.end(), button.dialSelection) - ids.begin();
      button.dialSelection = ids[(static_cast<int>(pos) + ticks % count + count) % count];
    }
  } else {
    const auto id = GetDefaultAudioDeviceID(button.settings.direction,
      AudioDeviceRoles(button.settings.role).front());
    const auto level = GetDeviceVolume(id);
    const int step = std::clamp(button.rawSettings.value("volumeStep", 5), 1, 10);
    if (!level.has_value() || !SetDeviceVolumeScalar(id,
        std::clamp(level->volumeScalar + ticks * step / 100.0f, 0.0f, 1.0f))) {
      mConnectionManager->ShowAlertForContext(context);
    }
  }
  UpdateState(button);
}

void AudioSwitcherStreamDeckPlugin::ActivateDial(const std::string& context, bool touch) {
  auto it = mButtons.find(context);
  if (it == mButtons.end() || !it->second.IsDial() || it->second.pending) return;
  auto& button = it->second;
  const auto active = GetDefaultAudioDeviceID(button.settings.direction,
    AudioDeviceRoles(button.settings.role).front());
  if (!button.dialSelection.empty()) {
    const auto target = std::exchange(button.dialSelection, {});
    if (button.dialDevices.contains(target)
        && GetAudioDeviceState(target) == AudioDeviceState::CONNECTED) {
      StartSwitch(button, target, active, button.dialDevices.at(target).displayName);
      return;
    }
    mConnectionManager->ShowAlertForContext(context);
  } else if (touch) {
    ResolveDevices(button);
    for (const auto& [id, device]: button.dialDevices) {
      if (device.state != AudioDeviceState::CONNECTED) continue;
      if (button.dialSelection.empty() || id == active) button.dialSelection = id;
    }
    if (button.dialSelection.empty()) mConnectionManager->ShowAlertForContext(context);
  } else {
    const auto muted = IsAudioDeviceMuted(active);
    if (!muted.has_value() || !(*muted ? UnmuteAudioDevice(active) : MuteAudioDevice(active))) {
      mConnectionManager->ShowAlertForContext(context);
    }
  }
  UpdateState(button);
}

void AudioSwitcherStreamDeckPlugin::DialDownForAction(
  const std::string&, const std::string& context, const json&, const std::string&) {
  ActivateDial(context, false);
}

void AudioSwitcherStreamDeckPlugin::TouchTapForAction(
  const std::string&, const std::string& context, const json&, const std::string&) {
  ActivateDial(context, true);
}
