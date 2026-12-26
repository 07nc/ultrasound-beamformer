#pragma once

#include "common.hpp"
#include <vector>

namespace us {
std::vector<float> compute_apodization_weights();
void hilbert_envelope(BModeImage &image);
void log_compress(BModeImage &image, float dynamic_range_db = 60.0f);

} // namespace us
