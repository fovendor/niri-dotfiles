local speaker = "alsa_output.pci-0000_06_00.6.analog-stereo"
local internal_mic = "alsa_input.pci-0000_06_00.6.analog-stereo"
local u24_prefix = "alsa_input.usb-ZOOM_Corporation_U-24-00."

local defaults = Plugin.find("default-nodes-api")
local mixer = Plugin.find("mixer-api")
local last_bluetooth_serial

local function set_output(event, name)
  defaults:call("set-default-configured-node-name", "Audio/Sink", name)
  event:set_data("selected-node", name)
end

local function select_output(event, nodes)
  local bluetooth_name, bluetooth_serial, speaker_id
  for _, props in ipairs(nodes) do
    local name = props["node.name"]
    if name == speaker then
      speaker_id = tonumber(props["object.id"])
    elseif name:match("^bluez_output%.") then
      local serial = tonumber(props["object.serial"])
      if serial and (not bluetooth_serial or serial > bluetooth_serial) then
        bluetooth_name, bluetooth_serial = name, serial
      end
    end
  end

  -- Change the configured output on hotplug so manual selection still works between events.
  if bluetooth_serial == last_bluetooth_serial then
    return
  end

  if bluetooth_name then
    last_bluetooth_serial = bluetooth_serial
    set_output(event, bluetooth_name)
  elseif speaker_id then
    -- The mixer API uses linear gain. The desktop displays its cube root.
    if mixer:call("set-volume", speaker_id, 0.20 ^ 3) then
      last_bluetooth_serial = nil
    end
    set_output(event, speaker)
  end
end

local function select_input(event, nodes)
  local input
  for _, props in ipairs(nodes) do
    local name = props["node.name"]
    if name:sub(1, #u24_prefix) == u24_prefix then
      input = name
      break
    elseif name == internal_mic then
      input = name
    end
  end

  local selected = event:get_data("selected-node") or ""
  if input or selected:match("^bluez_") then
    event:set_data("selected-node", input)
  end
end

-- A newly added node may acquire its audio ports after its first default-node scan.
SimpleEventHook {
  name = "default-nodes/rescan-on-audio-port",
  interests = {
    EventInterest {
      Constraint { "event.type", "=", "port-added" },
      Constraint { "audio.channel", "+" },
    },
  },
  execute = function(event)
    event:get_source():call("schedule-rescan", "default-nodes")
  end,
}:register()

SimpleEventHook {
  name = "default-nodes/select-audio-routing",
  after = { "default-nodes/find-best-default-node" },
  before = { "default-nodes/apply-default-node" },
  interests = {
    EventInterest {
      Constraint { "event.type", "=", "select-default-node" },
      Constraint { "default-node.type", "c", "audio.sink", "audio.source" },
    },
  },
  execute = function(event)
    local nodes = event:get_data("available-nodes"):parse()
    if event:get_properties()["default-node.type"] == "audio.sink" then
      select_output(event, nodes)
    else
      select_input(event, nodes)
    end
  end,
}:register()
