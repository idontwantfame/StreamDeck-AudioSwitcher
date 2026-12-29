//==============================================================================
/**
@file       AudioSwitcherStreamDeckPlugin.h

@copyright  (c) 2018, Corsair Memory, Inc.
@copyright  (c) 2018-present, Fred Emmott.
      This source code is licensed under the MIT-style license found in the
LICENSE file.

**/
//==============================================================================

#pragma once

#include <AudioDevices/AudioDevices.h>
#include <StreamDeckSDK/ESDBasePlugin.h>

#include <asio.hpp>
#include <chrono>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>

#include "ButtonSettings.h"

using json = nlohmann::json;
using namespace FredEmmott::Audio;

/** Threading: every Stream Deck event arrives on the SDK's asio thread. OS
 * audio callbacks arrive on arbitrary COM threads, and the (sometimes slow)
 * call that sets the default device runs on its own thread; both post back to
 * the asio thread, so all members are only touched from there.
 */
class AudioSwitcherStreamDeckPlugin : public ESDBasePlugin {
 public:
  AudioSwitcherStreamDeckPlugin();
  ~AudioSwitcherStreamDeckPlugin() override;

  void KeyUpForAction(
    const std::string& inAction,
    const std::string& inContext,
    const json& inPayload,
    const std::string& inDeviceID) override;

  void WillAppearForAction(
    const std::string& inAction,
    const std::string& inContext,
    const json& inPayload,
    const std::string& inDeviceID) override;
  void WillDisappearForAction(
    const std::string& inAction,
    const std::string& inContext,
    const json& inPayload,
    const std::string& inDeviceID) override;

  void SendToPlugin(
    const std::string& inAction,
    const std::string& inContext,
    const json& inPayload,
    const std::string& inDeviceID) override;

  void DidReceiveSettings(
    const std::string& inAction,
    const std::string& inContext,
    const json& inPayload,
    const std::string& inDeviceID) override;

  void SystemDidWakeUp() override;
  void DialRotateForAction(const std::string&, const std::string&, const json&, const std::string&) override;
  void DialDownForAction(const std::string&, const std::string&, const json&, const std::string&) override;
  void TouchTapForAction(const std::string&, const std::string&, const json&, const std::string&) override;
  void DidReceiveGlobalSettings(const json&) override;

 private:
  using Clock = std::chrono::steady_clock;

  /** A key press that is switching devices. The key keeps showing its old
   * state, with a progress indicator in its title, until the switch is
   * confirmed: Windows reports the new default, and optionally audio has moved
   * (it plays on the new device, or the old device went quiet).
   */
  struct PendingSwitch {
    uint64_t id {};
    std::string target;
    std::string previous;
    std::string pairedInput;
    std::string targetName;
    Clock::time_point start;
    unsigned ticks {};
    // Set once the call to set the default device returned
    std::optional<Clock::duration> requestDuration;
    std::optional<Clock::duration> defaultConfirmedAfter;
    bool verifyAudio {};
    bool audioArrived {};
    unsigned previousQuietTicks {};
    float maxPreviousPeak {};
  };

  struct Button {
    std::string action;
    std::string context;
    // Everything the property inspector stored, including keys this plugin
    // does not parse (e.g. labels), so writing settings back keeps them.
    json rawSettings;
    ButtonSettings settings;
    // The endpoints currently representing the configured devices
    std::string primaryID;
    std::string secondaryID;
    std::vector<std::string> cycleIDs;
    std::optional<PendingSwitch> pending;
    std::string dialSelection;
    AudioDeviceList dialDevices;
    bool IsDial() const {
      return action == "com.fredemmott.audiooutputswitch.volume";
    }
  };

  std::map<std::string, Button> mButtons;
  uint64_t mNextSwitchID {};
  asio::thread_pool mSwitchWorkers {2};

  // Created on the first event, once the SDK's asio context is running
  std::shared_ptr<asio::io_context> mAsioContext;
  std::unique_ptr<asio::steady_timer> mRefreshTimer;
  DefaultChangeCallbackHandle mDefaultChangeCallback;
  AudioDevicePlugEventCallbackHandle mPlugEventCallback;

  json mIcons = json::object();
  std::unique_ptr<asio::steady_timer> mDialTimer;
  void ScheduleDialRefresh();
  void DisplayDial(const Button&, const std::string& active);
  void ActivateDial(const std::string& context, bool touch);
  std::string DeviceIcon(const std::string& id) const;
  void EnsureInitialized();
  void PostToPluginThread(std::function<void()> fun);

  void OnDefaultDeviceChanged(
    AudioDeviceDirection direction,
    AudioDeviceRole role,
    const std::string& activeAudioDeviceID);
  void ScheduleRefreshAllButtons();
  void RefreshAllButtons();

  void ApplySettings(Button& button, const json& settings);
  void ResolveDevices(Button& button, const AudioDeviceList& devices);
  void ResolveDevices(Button& button);
  void UpdateState(const Button& button, const std::string& activeDevice);
  void UpdateState(const Button& button);

  void StartSwitch(
    Button& button,
    const std::string& target,
    const std::string& previous,
    const std::string& targetName,
    const std::string& pairedInput = {});
  void ScheduleSwitchTick(const std::string& context, uint64_t switchID);
  void OnSwitchTick(const std::string& context, uint64_t switchID);
  void FinishSwitch(Button& button, bool timedOut);
  Button* FindSwitchingButton(const std::string& context, uint64_t switchID);
};
