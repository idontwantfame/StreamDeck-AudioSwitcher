{
  "$schema": "https://schemas.elgato.com/streamdeck/plugins/manifest.json",
  "UUID": "com.fredemmott.audiooutputswitch",
  "Actions": [
    {
      "States": [
        {
          "Image": "toggle-primary",
          "Name": "Primary"
        },
        {
          "Image": "toggle-secondary",
          "Name": "Secondary"
        }
      ],
      "SupportedInMultiActions": false,
      "DisableAutomaticStates": true,
      "Icon": "action-toggle",
      "Name": "Toggle Audio Device",
      "Tooltip": "Switch between two audio devices.",
      "UUID": "com.fredemmott.audiooutputswitch.toggle"
    },
    {
      "SupportedInMultiActions": true,
      "DisableAutomaticStates": true,
      "Icon": "action-set",
      "Name": "Set Audio Device",
      "Tooltip": "Set a specific audio device",
      "UUID": "com.fredemmott.audiooutputswitch.set",
      "States": [
        {
          "Image": "set-active",
          "Name": "Configured Device"
        },
        {
          "Image": "set-inactive",
          "Name": "Other Device"
        }
      ]
    },
    {
      "Name": "Cycle Audio Devices",
      "UUID": "com.fredemmott.audiooutputswitch.cycle",
      "Icon": "action-toggle",
      "Tooltip": "Cycle through connected devices in your chosen order.",
      "DisableAutomaticStates": true,
      "SupportedInMultiActions": false,
      "States": [
        {
          "Image": "toggle-primary",
          "Name": "Current Device"
        }
      ]
    },
    {
      "Name": "Audio Device Volume",
      "UUID": "com.fredemmott.audiooutputswitch.volume",
      "Controllers": [
        "Encoder"
      ],
      "Icon": "action-toggle",
      "SupportedInMultiActions": false,
      "Tooltip": "Turn for volume, press to mute, tap to choose a device.",
      "Encoder": {
        "layout": "$B1",
        "TriggerDescription": {
          "Rotate": "Volume or select device",
          "Push": "Mute or confirm",
          "Touch": "Pick or confirm a device"
        }
      },
      "States": [
        {
          "Image": "toggle-secondary",
          "Name": "Volume"
        }
      ]
    }
  ],
  "Author": "Fred Emmott",
  "CodePath": "@PLUGIN_EXECUTABLE@",
  "CodePathMac": "sdaudioswitch",
  "CodePathWin": "sdaudioswitch.exe",
  "Description": "Cycle, toggle or set the active audio devices.",
  "Name": "Audio Switcher",
  "PropertyInspectorPath": "propertyinspector/index.html",
  "Icon": "plugin",
  "Category": "Audio Switcher",
  "CategoryIcon": "category",
  "Version": "${CMAKE_PROJECT_VERSION}",
  "OS": [
    {
      "Platform": "windows",
      "MinimumVersion": "10"
    },
    {
      "Platform": "mac",
      "MinimumVersion": "${CMAKE_OSX_DEPLOYMENT_TARGET}"
    }
  ],
  "SDKVersion": 2,
  "Software": {
    "MinimumVersion": "6.4"
  }
}
