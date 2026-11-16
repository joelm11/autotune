#include "processor.hh"

#include <algorithm>
#include <memory>

#include "editor.hh"
#include "fft/fft_impl.h"
#include "pitch_correct.hh"
#include "yin.hh"

Processor::Processor() : ProcessorBase() {}

Processor::~Processor() {}

void Processor::prepareToPlay(double sampleRate, int samplesPerBlock) {
  pd = std::make_unique<Yin>(sampleRate, samplesPerBlock);
  // Default to full correction onto the C-major scale; the note targets are
  // derived from the detected fundamental, so no block size is needed here.
  pc = std::make_unique<PitchCorrect>(pitch::Key::C, 1.f);

  fft.out = CFBuffer(samplesPerBlock);
  fft.mag = FBuffer(samplesPerBlock / 2);
  fft.impl = std::make_unique<FFTImpl>(samplesPerBlock);
}

void Processor::releaseResources() {}

void Processor::processBlock(juce::AudioBuffer<float>& buffer,
                             juce::MidiBuffer& midi) {
  pc->SetKey(state.key.load());

  const std::vector<float> src(
      buffer.getReadPointer(0),
      buffer.getReadPointer(0) + buffer.getNumSamples());

  // Pitch detect
  const PitchDetect::PitchType kPitch = pd->Process(src);
  state.f0.store(kPitch.f0);

  // Pitch correction
  const auto kCorrected = pc->Process(src, static_cast<float>(kPitch.f0));

  // Write corrected audio back to buffer
  if (!kCorrected.empty()) {
    buffer.copyFrom(0, 0, kCorrected.data(), kCorrected.size());
  }

  // Spectrum of the dry input.
  computeSpectrum(src, fft.mag);
  state.spectra.enqueue(fft.mag);

  // Spectrum of the pitch-shifted output. The corrector can return an empty
  // buffer (e.g. while no pitch is detected), so zero-pad/truncate.
  FBuffer corrected(src.size(), 0.0f);
  const size_t corrected_n = std::min(corrected.size(), kCorrected.size());
  std::copy_n(kCorrected.begin(), corrected_n, corrected.begin());
  computeSpectrum(corrected, fft.mag);
  state.spectra_shifted.enqueue(fft.mag);
}

void Processor::computeSpectrum(const FBuffer& src, FBuffer& mag) {
  fft.impl->Forward(src, fft.out);
  mag[0] = 0;
  for (int i = 1; i < static_cast<int>(mag.size()); ++i) {
    mag[i] = std::abs(fft.out[i]);
  }
}

juce::AudioProcessorEditor* Processor::createEditor() {
  return new Editor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
  return new Processor();
}