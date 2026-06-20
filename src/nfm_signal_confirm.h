/*
 * nfm_signal_confirm.h
 *
 * Copyright (C) 2026
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 */

#ifndef _NFM_SIGNAL_CONFIRM_H
#define _NFM_SIGNAL_CONFIRM_H

#include <cstddef>
#include <vector>

// Rolling-window voice-vs-noise detector for NFM demodulated audio.
//
// On each sample, computes a "roughness" metric (sum of adjacent-sample absolute
// differences divided by sum of absolute amplitudes) over a sliding window of
// the last `min_samples_` samples. Static / white noise has high roughness
// (~1.4–2.0); speech has lower roughness (~0.1–0.5) due to lower zero-crossing
// rate and periodicity. The class re-evaluates every sample, so it can flip
// from confirmed -> not confirmed mid-transmission if static replaces speech.
class NfmSignalConfirm {
   public:
    NfmSignalConfirm(void);

    // min_samples is the rolling window size (e.g. 0.2 sec at 16 kHz = 3200).
    // max_roughness is the upper bound for "looks like voice" (e.g. 1.2).
    void configure(size_t min_samples, float max_roughness);
    void reset(void);
    bool process_sample(const float& sample);

    bool ready(void) const;
    bool confirmed(void) const;
    bool rejected(void) const;
    float roughness(void) const;

   private:
    size_t min_samples_;
    float max_roughness_;

    // Ring buffer of the last min_samples_ raw samples.
    std::vector<float> samples_;
    size_t head_;          // index where next sample will be written
    size_t filled_;        // number of valid samples in buffer (<= min_samples_)

    // Running sums over the current window.
    float abs_sum_;        // sum of |sample[i]| for samples in window
    float abs_delta_sum_;  // sum of |sample[i] - sample[i-1]| for adjacent
                           // pairs entirely within the window

    bool confirmed_;
};

#endif /* _NFM_SIGNAL_CONFIRM_H */
