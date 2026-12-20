#include "beamformer.hpp"
#include <cmath>

namespace us {

void beamform_v1(const RFData &rf, const GridConfig &grid, BModeImage &output) {

  if (rf.rows() != NUM_CHANNELS || rf.cols() < 2) {
    throw std::invalid_argument(
        "RFData must have NUM_CHANNELS rows and at least 2 samples.");
  }
  if (output.rows() != grid.num_z || output.cols() != grid.num_x) {
    throw std::invalid_argument("BModeImage dimensions must match GridConfig.");
  }

  for (size_t i = 0; i < grid.num_z; i++) {

    float z = grid.z_at(i);

    for (size_t j = 0; j < grid.num_x; j++) {

      float sum = 0.0f;
      float x = grid.x_at(j);

      for (size_t ch = 0; ch < NUM_CHANNELS; ch++) {

        float x_ch = -PROBE_WIDTH / 2.0f + ch * ELEMENT_PITCH;
        float d_tx = z;
        float dx = x - x_ch;
        float d_rx = std::sqrt(dx * dx + z * z);
        float t_tx = d_tx / SPEED_OF_SOUND;
        float t_rx = d_rx / SPEED_OF_SOUND;
        // total time taken by wave to get recorded
        float t_total = t_tx + t_rx;
        // multiply time (s) with sampling frequency (no.of samples /s) to get
        // sample index
        float sample_idx = t_total * SAMPLING_FREQ;

        if (sample_idx >= 0.0f) {
          size_t n = static_cast<size_t>(sample_idx);
          if (n < rf.cols() - 1) {
            float frac = sample_idx - static_cast<float>(n);
            float value =
                (1.0f - frac) * rf.at(ch, n) + frac * rf.at(ch, n + 1);
            sum += value;
          }
        }
      }
      output.at(i, j) = sum;
    }
  }
}

} // namespace us