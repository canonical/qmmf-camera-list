/*
 * qmmf-camera-list - list the cameras exposed by the QMMF camera server.
 *
 * Copyright 2026 Canonical Ltd.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3, as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 * SPDX-License-Identifier: GPL-3.0-only
 */

#include <qmmf-sdk/qmmf_recorder.h>
#include <system/camera_metadata.h>

#include <sys/wait.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

using qmmf::CameraMetadata;
using qmmf::recorder::Recorder;
using qmmf::recorder::RecorderCb;

bool IsCameraServerRunning() {
  FILE* pipe = popen("systemctl is-active --quiet cam-server", "r");
  if (pipe == nullptr) return false;
  const int status = pclose(pipe);
  return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

std::string FormatFloat(float value) {
  std::ostringstream out;
  out << std::fixed << std::setprecision(2) << value;
  return out.str();
}

std::string Facing(const CameraMetadata& meta) {
  const camera_metadata_ro_entry_t facing = meta.find(ANDROID_LENS_FACING);
  if (facing.count < 1 || facing.data.u8 == nullptr) return "-";

  switch (facing.data.u8[0]) {
    case ANDROID_LENS_FACING_FRONT:
      return "front";
    case ANDROID_LENS_FACING_BACK:
      return "back";
    case ANDROID_LENS_FACING_EXTERNAL:
      return "external";
    default:
      return std::to_string(static_cast<unsigned>(facing.data.u8[0]));
  }
}

// Summarises the static characteristics that identify a sensor well enough to
// tell otherwise similar cameras apart. QMMF does not expose the sensor name.
std::string SensorHint(const CameraMetadata& meta) {
  std::vector<std::string> parts;

  const camera_metadata_ro_entry_t size = meta.find(ANDROID_SENSOR_INFO_PHYSICAL_SIZE);
  if (size.count >= 2 && size.data.f != nullptr) {
    parts.push_back(FormatFloat(size.data.f[0]) + "x" + FormatFloat(size.data.f[1]) + "mm");
  }

  const camera_metadata_ro_entry_t focal = meta.find(ANDROID_LENS_INFO_AVAILABLE_FOCAL_LENGTHS);
  if (focal.count >= 1 && focal.data.f != nullptr) {
    parts.push_back(FormatFloat(focal.data.f[0]) + "mm");
  }

  const camera_metadata_ro_entry_t active = meta.find(ANDROID_SENSOR_INFO_ACTIVE_ARRAY_SIZE);
  if (active.count >= 4 && active.data.i32 != nullptr) {
    parts.push_back("array " + std::to_string(active.data.i32[2]) + "x" +
                    std::to_string(active.data.i32[3]));
  }

  std::string out;
  for (size_t i = 0; i < parts.size(); ++i) {
    if (i != 0) out += " ";
    out += parts[i];
  }
  return out.empty() ? "-" : out;
}

struct CameraRow {
  std::string facing;
  std::string sensorHint;
};

void PrintTable(const std::vector<CameraRow>& rows) {
  size_t indexWidth = std::string("index").size();
  size_t facingWidth = std::string("facing").size();
  for (size_t i = 0; i < rows.size(); ++i) {
    indexWidth = std::max(indexWidth, std::to_string(i).size());
    facingWidth = std::max(facingWidth, rows[i].facing.size());
  }

  auto pad = [](const std::string& text, size_t w) {
    return text + std::string(w > text.size() ? w - text.size() : 0, ' ');
  };

  const std::string sensorHeader = "sensor-hints";
  std::cout << "  " << pad("index", indexWidth) << "  " << pad("facing", facingWidth)
            << "  " << sensorHeader << "\n";
  std::cout << "  " << std::string(indexWidth, '-') << "  " << std::string(facingWidth, '-')
            << "  " << std::string(sensorHeader.size(), '-') << "\n";

  for (size_t i = 0; i < rows.size(); ++i) {
    std::cout << "  " << pad(std::to_string(i), indexWidth) << "  "
              << pad(rows[i].facing, facingWidth) << "  " << rows[i].sensorHint << "\n";
  }
}

}  // namespace

int main() {
  if (!IsCameraServerRunning()) {
    std::cerr << "Camera server (cam-server) is not running.\n";
    return 1;
  }

  Recorder recorder;

  // The service only delivers error notifications through this callback and
  // tolerates a null handler; install one so a server death is visible.
  RecorderCb callbacks = {};
  callbacks.event_cb = [](qmmf::recorder::EventType event, void*, size_t) {
    std::cerr << "qmmf: server event " << static_cast<int>(event) << "\n";
  };

  if (recorder.Connect(callbacks) != 0) {
    std::cerr << "Failed to connect to the QMMF recorder service.\n";
    return 1;
  }

  std::vector<CameraMetadata> info;
  if (recorder.GetCamStaticInfo(info) != 0) {
    std::cerr << "GetCamStaticInfo() failed.\n";
    recorder.Disconnect();
    return 1;
  }

  std::vector<CameraRow> rows;
  rows.reserve(info.size());
  for (const CameraMetadata& meta : info) {
    rows.push_back({Facing(meta), SensorHint(meta)});
  }

  std::cout << "Detected cameras: " << rows.size() << "\n\n";

  if (rows.empty()) {
    std::cout << "No cameras found.\n";
  } else {
    PrintTable(rows);
  }

  recorder.Disconnect();
  return 0;
}
