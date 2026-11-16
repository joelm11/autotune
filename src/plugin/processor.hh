#ifndef PLUGIN_PROCESSOR_H
#define PLUGIN_PROCESSOR_H
#include <memory>

#include "fft/fft_impl.h"
#include "pitch_correct.hh"
#include "pitch_detect.hh"
#include "processor_base.hh"
#include "state.hh"

class Processor : public ProcessorBase {
 public:
  Processor();
  ~Processor() override;

  // Audio processing
  virtual void prepareToPlay(double sampleRate, int samplesPerBlock) override;
  virtual void releaseResources() override;
  virtual void processBlock(juce::AudioBuffer<float>& buffer,
                            juce::MidiBuffer& midi) override;

  // Editor
  bool hasEditor() const override { return true; }
  juce::AudioProcessorEditor* createEditor() override;

  State state;

 private:
  struct FFTContext {
    CFBuffer out;
    FBuffer mag;
    std::unique_ptr<FFTImpl> impl;
  };

  void computeSpectrum(const FBuffer& src, FBuffer& mag);

  FFTContext fft;
  std::unique_ptr<PitchDetect> pd;
  std::unique_ptr<PitchCorrect> pc;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Processor)
};
#endif  // PLUGIN_PROCESSOR_H