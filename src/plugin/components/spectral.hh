#ifndef PLUGIN_COMPONENTS_SPECTRAL_H
#define PLUGIN_COMPONENTS_SPECTRAL_H
#pragma once
#include <JuceHeader.h>

#include <algorithm>
#include <cmath>

#include "../state.hh"
#include "fonts.hh"
#include "palette.hh"

class Spectral : public juce::Component, public juce::Timer {
 public:
  explicit Spectral(State& state) : state_(state) { startTimerHz(15); }

  void paint(juce::Graphics& g) override {
    g.fillAll(palette::kBase);
    if (data_.size() < 4) return;

    const int w = getWidth();
    // Only show the lower half of the spectrum (0 to Nyquist/2), then
    // average adjacent bin pairs so the bars are twice as wide.
    const size_t half = data_.size() / 2;
    const size_t bins = half / 2;
    const float step = (float)w / (float)bins;
    const float gap = 2.0f;  // horizontal spacing between bars
    const float bar_w = std::max(1.0f, step - gap);

    // Use a fixed full-scale reference (a full-amplitude sine sits at 0 dB)
    // so the displayed magnitude stays constant from frame to frame instead
    // of being rescaled to each frame's own peak. Only levels inside
    // [kMinDb, kMaxDb] are rendered.
    const float ref = (float)data_.size();

    // Background: the unmodified input spectrum, drawn at reduced opacity so
    // the pitch-shifted (foreground) spectrum stays readable on top.
    drawBars(g, data_, palette::kOverlay1.withAlpha(0.5f), ref, bins, step, gap,
             bar_w);

    // Foreground: the spectrum after pitch shifting.
    if (data_shifted_.size() >= 4) {
      drawBars(g, data_shifted_, palette::kGreen, ref, bins, step, gap, bar_w);
    }

    // Paint the calculated fundamental frequency in the top right.
    const unsigned f0 = state_.f0.load();
    g.setColour(palette::kText);
    g.setFont(fonts::mono(14.0f));
    const juce::String label =
        (f0 > 0) ? ("F0: " + juce::String(f0) + " Hz") : juce::String("--");
    g.drawText(label, w - 80, 4, 76, 20, juce::Justification::right, false);
  }

  void resized() override {}

  void timerCallback() override {
    update();
    repaint();
  }

 private:
  // Paints one spectrum as a row of dB-scaled bars.
  void drawBars(juce::Graphics& g, const FBuffer& data, juce::Colour colour,
                float ref, size_t bins, float step, float gap, float bar_w) {
    const float h = (float)getHeight();
    const float range = kMaxDb - kMinDb;
    g.setColour(colour);
    for (size_t i = 0; i < bins; ++i) {
      if (2 * i + 1 >= data.size()) break;
      const float mag = (data[2 * i] + data[2 * i + 1]) * 0.5f;
      if (mag <= 0.0f) continue;

      const float db = 20.0f * std::log10(mag / ref);
      const float level = (db - kMinDb) / range;
      if (level <= 0.0f) continue;

      const float x = (float)i * step + gap * 0.5f;
      const float bar_h = std::min(1.0f, level) * h;
      g.fillRect(x, h - bar_h, bar_w, bar_h);
    }
  }

  void update() {
    // Drain the queues and keep only the most recent frame so we never
    // display stale samples.
    FBuffer latest;
    while (state_.spectra.try_dequeue(latest)) {
    }
    if (!latest.empty()) data_ = std::move(latest);

    FBuffer latest_shifted;
    while (state_.spectra_shifted.try_dequeue(latest_shifted)) {
    }
    if (!latest_shifted.empty()) data_shifted_ = std::move(latest_shifted);
  }

  // Rendering window, in dB relative to a full-scale sine (0 dBFS). A
  // 60 dB range is a typical spectrum-analyzer scale for a compact display.
  static constexpr float kMinDb = -60.0f;
  static constexpr float kMaxDb = 0.0f;

  State& state_;
  FBuffer data_;
  FBuffer data_shifted_;
};

#endif  // PLUGIN_COMPONENTS_SPECTRAL_H