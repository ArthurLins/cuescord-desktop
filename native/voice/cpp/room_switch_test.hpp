#pragma once
#include <api/make_ref_counted.h>

#include "capture_hold.hpp"

// Between rooms the microphone may stay open, but nothing of it may reach the encoder,
// and what one room heard must not leak into the next one.
inline void checkClosedRoomIsSilent() {
  Controls controls;
  controls.muted = false;
  controls.activity = false;
  controls.ptt = true;
  controls.noiseMode = NoiseMode::Rnnoise;
  Gate gate(controls);
  gate.Initialize(48000, 1);
  webrtc::AudioBuffer audio(48000, 1, 48000, 1, 48000, 1);
  const auto loudest = [&](float sample) {
    std::fill_n(audio.channels()[0], audio.num_frames(), sample);
    gate.Process(&audio);
    float peak = 0;
    for (size_t i = 0; i < audio.num_frames(); ++i)
      peak = std::max(peak, std::abs(audio.channels()[0][i]));
    return peak;
  };
  controls.noiseMode = NoiseMode::Off;
  for (int i = 0; i < 5; ++i) loudest(4000);
  check(loudest(4000) > 3900 && controls.transmitting, "an open room must pass the voice");

  controls.inRoom = false;
  const auto frames = controls.frames.load();
  for (int i = 0; i < 5; ++i)
    check(loudest(4000) == 0, "PTT held between rooms must not transmit anything");
  check(!controls.transmitting && !controls.speaking && controls.level == 0,
        "indicators must not report voice without a room");
  check(controls.frames == frames + 5, "the capture clock must keep running between rooms");

  // Without a sending stream WebRTC processes the open capture at a lower rate.
  controls.noiseMode = NoiseMode::Rnnoise;
  gate.Initialize(16000, 1);
  webrtc::AudioBuffer narrow(16000, 1, 16000, 1, 16000, 1);
  std::fill_n(narrow.channels()[0], narrow.num_frames(), 4000.0f);
  gate.Process(&narrow);
  check(narrow.channels()[0][0] == 0, "another capture format must stay silent too");
  check(!controls.noiseFailed, "the format used between rooms must not disable RNNoise");
  gate.Initialize(48000, 1);

  controls.inRoom = true;
  check(loudest(0) == 0, "the next room must not receive audio buffered in the previous one");
  loudest(0);
  check(controls.noiseActive && !controls.noiseFailed, "RNNoise must resume in the next room");
  controls.noiseMode = NoiseMode::Off;
  controls.muted = true;
  check(loudest(4000) == 0, "entering a room must respect mute");
  controls.muted = false;
  controls.ptt = false;
  check(loudest(4000) == 0, "entering a room must respect a released PTT");
  controls.ptt = true;
  for (int i = 0; i < 5; ++i) loudest(4000);
  check(loudest(4000) > 3900, "the next room must transmit normally");
}

class FakeCaptureDevice : public CaptureHold {
  bool recording = false;

 public:
  FakeCaptureDevice() : CaptureHold(nullptr) {}
  int stops = 0;
  int32_t StartRecording() override {
    recording = true;
    return 0;
  }
  int32_t StopRecording() override {
    recording = false;
    ++stops;
    return 0;
  }
  bool Recording() const override { return recording; }
};

inline void checkCaptureHold() {
  auto device = webrtc::make_ref_counted<FakeCaptureDevice>();
  auto capture = webrtc::make_ref_counted<CaptureHold>(device);
  capture->StartRecording();
  capture->hold(true);
  check(capture->StopRecording() == 0 && capture->Recording() && device->stops == 0,
        "closing a room must keep the held microphone recording");
  capture->hold(false);
  check(capture->Recording(), "ending the hold must not itself stop the microphone");
  check(capture->StopRecording() == 0 && !capture->Recording() && device->stops == 1,
        "any other stop must reach the device");
}
