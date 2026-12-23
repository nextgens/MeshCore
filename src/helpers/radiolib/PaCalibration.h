#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

// Each variant supplies {radio drive in dBm, measured connector output in 0.1 dBm}.
// List only safe drive settings. Steps can be sparse and gain need not be linear.
struct PaCalibrationPoint {
  int8_t driveDbm;
  int16_t outputTenthsDbm;
};

template <size_t N>
int8_t paDriveForOutput(int8_t dbm, const PaCalibrationPoint (&points)[N]) {
  static_assert(N > 0, "PA calibration requires at least one measurement");
  const int target = 10 * dbm;
  const PaCalibrationPoint* best = &points[0];
  int bestError = abs(target - best->outputTenthsDbm);
  for (size_t i = 1; i < N; ++i) {
    const auto& point = points[i];
    const int error = abs(target - point.outputTenthsDbm);
    if (error < bestError || (error == bestError && point.driveDbm < best->driveDbm)) {
      best = &point;
      bestError = error;
    }
  }
  return best->driveDbm;
}
