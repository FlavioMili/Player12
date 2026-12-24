// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <optional>
#include <random>
#include <span>
#include <vector>

#include "model/world_rng.h"

/**
 * Statistics of the balance lab (fm_lab). Every estimate carries a 95%
 * confidence interval so a realism verdict can tell "off target" apart from
 * "not enough samples".
 */
namespace Lab
{
/** Point estimate with a 95% confidence interval over n sampling units. */
struct Estimate
{
  double value = std::numeric_limits<double>::quiet_NaN();
  double low = std::numeric_limits<double>::quiet_NaN();
  double high = std::numeric_limits<double>::quiet_NaN();
  std::size_t n = 0;

  bool valid() const;
  /** NaN compares equal to NaN, so reports survive a JSON round trip. */
  bool operator==(const Estimate& other) const;
};

/** Closed plausible range of a calibration target. */
struct Band
{
  double low = 0.0;
  double high = 0.0;
  bool operator==(const Band&) const = default;
};

enum class Verdict : std::uint8_t
{
  Pass,       /*!< Point estimate inside the band. */
  Warn,       /*!< Outside, but the 95% interval still overlaps the band. */
  Fail,       /*!< The whole 95% interval lies outside the band. */
  Info,       /*!< Reported without a band. */
  NotMeasured /*!< No extractor yet, or no data in this mode. */
};

/** Two-sided 97.5% quantile of Student's t (1.96 for large samples). */
double tQuantile975(std::size_t degrees_of_freedom);

/**
 * Mean of per-unit values; t interval mean +- t * sd / sqrt(n), lower bound
 * clamped at 0 when every value is non-negative.
 */
Estimate meanEstimate(std::span<const double> values);

/** Share of successes; Wilson score interval (z = 1.96). */
Estimate proportionEstimate(std::size_t successes, std::size_t trials);

/**
 * Ratio of sums sum(num) / sum(den) over sampling units (e.g. goals per
 * shot with matches as units). Delta-method interval:
 * var(R) = sum((num_i - R den_i)^2) / (n (n - 1) mean(den)^2).
 * Units with den = 0 still count (their numerator must then be 0). The
 * lower bound is clamped at 0 when all inputs are non-negative.
 */
Estimate ratioEstimate(std::span<const double> numerators,
                       std::span<const double> denominators);

/** Median with a distribution-free (binomial order-statistic) interval. */
Estimate medianEstimate(std::span<const double> values);

/**
 * Percentile bootstrap for statistics without a closed-form interval (e.g.
 * variance/mean, rate multipliers). Resamples unit indices with a fixed-seed
 * generator, so the interval is deterministic. `statistic` receives the
 * indices of one resample (the identity resample for the point estimate)
 * and returns NaN when undefined; such resamples are skipped.
 */
template <typename Statistic>
Estimate bootstrapEstimate(std::size_t units, const Statistic& statistic,
                           std::uint64_t seed, int resamples = 400)
{
  Estimate estimate;
  estimate.n = units;
  if (units == 0) return estimate;
  std::vector<std::size_t> indices(units);
  std::iota(indices.begin(), indices.end(), std::size_t{0});
  estimate.value = statistic(indices);
  if (!std::isfinite(estimate.value))
  {
    estimate.n = 0;
    return estimate;
  }
  std::mt19937_64 rng(seed);  // NOSONAR: seeded, reproducible
  std::vector<double> draws;
  draws.reserve(static_cast<std::size_t>(std::max(resamples, 0)));
  for (int r = 0; r < resamples; ++r)
  {
    for (std::size_t& index : indices)
      index = PortableRandom::below(rng, units);
    const double value = statistic(indices);
    if (std::isfinite(value)) draws.push_back(value);
  }
  if (draws.size() < 20)
  {
    estimate.low = estimate.value;
    estimate.high = estimate.value;
    return estimate;
  }
  std::ranges::sort(draws);
  const auto at = [&draws](double q)
  {
    const auto index = static_cast<std::size_t>(
        std::lround(q * static_cast<double>(draws.size() - 1)));
    return draws[index];
  };
  estimate.low = at(0.025);
  estimate.high = at(0.975);
  return estimate;
}

/**
 * PASS when the point estimate lies in the band, WARN when it does not but
 * the interval overlaps the band, FAIL when the whole interval is outside.
 * No band gives Info, an invalid estimate NotMeasured.
 */
Verdict classify(const Estimate& estimate, const std::optional<Band>& band);
}  // namespace Lab
