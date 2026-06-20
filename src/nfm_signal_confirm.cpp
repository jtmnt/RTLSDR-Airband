/*
 * nfm_signal_confirm.cpp
 *
 * Copyright (C) 2026
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 */

#include "nfm_signal_confirm.h"

#include <algorithm>
#include <cmath>

NfmSignalConfirm::NfmSignalConfirm(void) : min_samples_(1), max_roughness_(1.2f) {
    samples_.resize(1, 0.0f);
    reset();
}

void NfmSignalConfirm::configure(size_t min_samples, float max_roughness) {
    min_samples_ = std::max((size_t)1, min_samples);
    max_roughness_ = max_roughness;
    samples_.assign(min_samples_, 0.0f);
    reset();
}

void NfmSignalConfirm::reset(void) {
    head_ = 0;
    filled_ = 0;
    abs_sum_ = 0.0f;
    abs_delta_sum_ = 0.0f;
    confirmed_ = false;
    // samples_ buffer left alone; head_/filled_ make stale entries unreachable.
}

bool NfmSignalConfirm::process_sample(const float& sample) {
    // Index of the most recent already-buffered sample (for the new delta).
    bool had_prev = (filled_ > 0);
    size_t prev_idx = (head_ + min_samples_ - 1) % min_samples_;

    // If the buffer is full, the sample at head_ is the OLDEST one we're about
    // to overwrite. Remove its contribution from the running sums.
    if (filled_ == min_samples_) {
        const float old_sample = samples_[head_];
        abs_sum_ -= std::fabs(old_sample);

        // The delta between old_sample and the NEXT-newer sample
        // (samples_[(head_+1) % min_samples_]) was part of abs_delta_sum_
        // and is no longer fully in window — subtract it.
        if (min_samples_ >= 2) {
            const float second = samples_[(head_ + 1) % min_samples_];
            abs_delta_sum_ -= std::fabs(second - old_sample);
        }
    }

    // Write the new sample.
    samples_[head_] = sample;
    abs_sum_ += std::fabs(sample);
    if (had_prev) {
        abs_delta_sum_ += std::fabs(sample - samples_[prev_idx]);
    }
    head_ = (head_ + 1) % min_samples_;
    if (filled_ < min_samples_) {
        filled_++;
    }

    // Re-evaluate confirmation state every sample once we have a full window.
    if (ready()) {
        confirmed_ = (roughness() <= max_roughness_);
    } else {
        confirmed_ = false;
    }

    return confirmed_;
}

bool NfmSignalConfirm::ready(void) const {
    return filled_ >= min_samples_;
}

bool NfmSignalConfirm::confirmed(void) const {
    return confirmed_;
}

// "rejected" means: we have enough data to judge, and the data says it's noise.
bool NfmSignalConfirm::rejected(void) const {
    return ready() && !confirmed_;
}

float NfmSignalConfirm::roughness(void) const {
    if (filled_ < 2 || abs_sum_ <= 1e-9f) {
        return 0.0f;
    }
    return abs_delta_sum_ / abs_sum_;
}
