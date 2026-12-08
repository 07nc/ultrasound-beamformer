#include "../include/phantom.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <random>
#include <stdexcept>
#include <vector>

namespace us {
namespace {
constexpr std::size_t NUM_SCATTERERS = 1000;
constexpr float X_MIN = -19.0e-3f;
constexpr float X_MAX = 19.0e-3f;

constexpr float Z_MIN = 5.0e-3f;
constexpr float Z_MAX = 45.0e-3f;

constexpr float CYST_CENTER_X = 0.0f;
constexpr float CYST_CENTER_Z = 25.0e-3f;
constexpr float CYST_RADIUS = 5.0e-3f;

constexpr float WIRE_AMPLITUDE = 50.0f;
constexpr float NOISE_STDDEV = 0.01f;
constexpr float PULSE_SIGMA = 1.5f;

void add_scatterer_pulses(const Scatterer &scatterer, RFData &rf) {
  for (std::size_t ch = 0; ch < NUM_CHANNELS; ch++) {
    const float channel_x = (static_cast<float>(ch) -
                             (static_cast<float>(NUM_CHANNELS) - 1.0f) / 2.0f) *
                            ELEMENT_PITCH;
    const float dx = scatterer.x - channel_x;
    const float receive_distance =
        std::sqrt(dx * dx + scatterer.z * scatterer.z);
    const float travel_time = (scatterer.z + receive_distance) / SPEED_OF_SOUND;
    const float sample_center = travel_time * SAMPLING_FREQ;
    const int first_sample = std::max(
        0, static_cast<int>(std::floor(sample_center - 6.0f * PULSE_SIGMA)));
    const int last_sample = std::min(
        static_cast<int>(NUM_SAMPLES) - 1,
        static_cast<int>(std::ceil(sample_center + 6.0f * PULSE_SIGMA)));
    for (int k = first_sample; k <= last_sample; ++k) {
      const float distance_from_center =
          (static_cast<float>(k) - sample_center) / PULSE_SIGMA;
      const float gaussian =
          std::exp(-0.5f * distance_from_center * distance_from_center);
      const float phase = 2.0f * static_cast<float>(M_PI) * CENTER_FREQ *
                          static_cast<float>(k) / SAMPLING_FREQ;
      const float pulse = scatterer.amplitude * gaussian * std::cos(phase);
      rf.at(ch, static_cast<std::size_t>(k)) += pulse;
    }
  }
}

} // anonymous namespace

void generate_phantom(RFData &rf) {
  if (rf.rows() != NUM_CHANNELS || rf.cols() != NUM_SAMPLES) {
    throw std::invalid_argument(
        "RFData must have 128 channels and 2048 samples per channel.");
  }
  std::mt19937 generator(std::random_device{}());
  std::uniform_real_distribution<float> x_distribution(X_MIN, X_MAX);
  std::uniform_real_distribution<float> z_distribution(Z_MIN, Z_MAX);
  std::normal_distribution<float> amplitude_distribution(0.0f, 1.0f);
  std::normal_distribution<float> noise_distribution(0.0f, NOISE_STDDEV);
  std::vector<Scatterer> scatterers;
  scatterers.reserve(NUM_SCATTERERS + 3);

  for (std::size_t i = 0; i < NUM_SCATTERERS; ++i) {
    Scatterer scatterer{x_distribution(generator), z_distribution(generator),
                        amplitude_distribution(generator)};

    const float dx = scatterer.x - CYST_CENTER_X;
    const float dz = scatterer.z - CYST_CENTER_Z;
    const bool inside_cyst = (dx * dx + dz * dz < CYST_RADIUS * CYST_RADIUS);
    if (!inside_cyst) {
      scatterers.push_back(scatterer);
    }
  }
  scatterers.push_back({0.0f, 15.0e-3f, WIRE_AMPLITUDE});
  scatterers.push_back({0.0f, 25.0e-3f, WIRE_AMPLITUDE});
  scatterers.push_back({0.0f, 35.0e-3f, WIRE_AMPLITUDE});

  for (const Scatterer &scatterer : scatterers) {
    add_scatterer_pulses(scatterer, rf);
  }

  for (std::size_t ch = 0; ch < NUM_CHANNELS; ++ch) {
    for (std::size_t sample = 0; sample < NUM_SAMPLES; sample++) {
      rf.at(ch, sample) += noise_distribution(generator);
    }
  }
}

} // namespace us
